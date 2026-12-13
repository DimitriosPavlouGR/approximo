#pragma once

// Small benchmark harness shared by the benchmark programs.
//
// compare() runs every given algorithm on one instance several times and records the
// median runtime and the quality of the result. Quality is reported two ways:
//  - certified: the algorithm's own certified ratio (from its own bound);
//  - vs best:   the ratio against the best bound found by *any* of the algorithms, which
//               is the strongest proven statement about how far from OPT each result is.

#include <approximo/core/opt_problem.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace approximo::bench {

    /// One algorithm's result on one instance.
    struct Row {
        std::string           family;      ///< Instance family, e.g. "weighted".
        std::size_t           n = 0;       ///< Instance size parameter.
        std::string           algorithm;   ///< Algorithm name.
        double                time_ms = 0; ///< Median runtime over the repetitions.
        double                value = 0;   ///< Objective value of the solution.
        std::optional<double> bound;       ///< The algorithm's own bound on OPT.
        std::optional<double> certified;   ///< value vs its own bound (>= 1).
        std::optional<double> vs_best;     ///< value vs the best bound of all algorithms (>= 1).
        std::string           guarantee;   ///< The algorithm's guarantee, as text.
    };

    /// Command-line options shared by all benchmark programs.
    struct Options {
        std::vector<std::size_t> sizes;    ///< Values of n to run.
        int                      repetitions = 5;
        unsigned                 seed = 42;
        std::string              csv;      ///< If set, also write all rows to this CSV file.
    };

    /**
     * @brief Parses --sizes, --repetitions, --seed and --csv; prints usage on --help.
     * @param default_sizes Sizes used when --sizes is not given.
     */
    inline Options parse_options(int argc, char** argv, std::vector<std::size_t> default_sizes) {
        Options o;
        o.sizes = std::move(default_sizes);
        auto usage = [&] {
            std::printf("usage: %s [--sizes N1,N2,...] [--repetitions R] [--seed S] [--csv FILE]\n", argv[0]);
        };
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            auto next = [&]() -> std::string {
                if (i + 1 >= argc) { usage(); std::exit(2); }
                return argv[++i];
            };
            if (arg == "--help" || arg == "-h") { usage(); std::exit(0); }
            else if (arg == "--sizes") {
                o.sizes.clear();
                std::stringstream ss(next());
                for (std::string tok; std::getline(ss, tok, ',');) o.sizes.push_back(std::stoul(tok));
            }
            else if (arg == "--repetitions") o.repetitions = std::max(1, std::stoi(next()));
            else if (arg == "--seed")        o.seed = static_cast<unsigned>(std::stoul(next()));
            else if (arg == "--csv")         o.csv = next();
            else { usage(); std::exit(2); }
        }
        return o;
    }

    /// Warns when timings would not be representative.
    inline void warn_if_debug() {
#ifndef NDEBUG
        std::printf("warning: built without NDEBUG (debug build); timings are not representative.\n"
                    "         configure with -DCMAKE_BUILD_TYPE=Release\n\n");
#endif
    }

    namespace detail {
        template <class P, class A>
        Row run_one(const std::string& family, std::size_t n, const P& p, int reps, const A& algo) {
            std::vector<double> times;
            Row row;
            for (int r = 0; r < reps; ++r) {
                auto res = p.solve(algo);
                times.push_back(std::chrono::duration<double, std::milli>(res.runtime).count());
                if (r == 0) {
                    row = {family, n, std::string(res.algorithm), 0.0, res.value, res.bound,
                           res.certified_ratio(), std::nullopt, res.guarantee.describe()};
                }
            }
            std::nth_element(times.begin(), times.begin() + times.size() / 2, times.end());
            row.time_ms = times[times.size() / 2];
            return row;
        }
    } // namespace detail

    /**
     * @brief Runs every algorithm on instance p and compares them.
     * @param family Name of the instance family (for the output).
     * @param n      Size parameter of the instance (for the output).
     * @param p      The instance.
     * @param reps   Repetitions per algorithm; the median runtime is reported.
     * @param algos  The algorithms to compare.
     * @return One row per algorithm, in the order given.
     */
    template <class P, class... Algos>
    std::vector<Row> compare(const std::string& family, std::size_t n, const P& p, int reps,
                             const Algos&... algos) {
        std::vector<Row> rows;
        (rows.push_back(detail::run_one(family, n, p, reps, algos)), ...);

        // Best bound of all: the largest lower bound (min) or smallest upper bound (max).
        constexpr bool minimize = P::sense == Sense::Minimize;
        std::optional<double> best;
        for (const Row& r : rows)
            if (r.bound && (!best || (minimize ? *r.bound > *best : *r.bound < *best))) best = r.bound;

        if (best) {
            for (Row& r : rows) {
                const double num = minimize ? r.value : *best;
                const double den = minimize ? *best : r.value;
                if (num == den)     r.vs_best = 1.0;
                else if (den > 0.0) r.vs_best = num / den;
            }
        }
        return rows;
    }

    /// Prints the column header of the results table.
    inline void print_header() {
        std::printf("%-14s %8s  %-24s %11s %14s %14s %10s %9s  %s\n",
                    "family", "n", "algorithm", "time [ms]", "value", "bound", "certified", "vs best", "guarantee");
        std::printf("%s\n", std::string(132, '-').c_str());
    }

    /// Prints rows as table lines.
    inline void print_rows(const std::vector<Row>& rows) {
        auto opt = [](const std::optional<double>& x, const char* fmt) {
            char buf[32];
            if (!x) return std::string("-");
            std::snprintf(buf, sizeof buf, fmt, *x);
            return std::string(buf);
        };
        for (const Row& r : rows)
            std::printf("%-14s %8zu  %-24s %11.3f %14.2f %14s %10s %9s  %s\n",
                        r.family.c_str(), r.n, r.algorithm.c_str(), r.time_ms, r.value,
                        opt(r.bound, "%.2f").c_str(), opt(r.certified, "%.4f").c_str(),
                        opt(r.vs_best, "%.4f").c_str(), r.guarantee.c_str());
        std::fflush(stdout);
    }

    /// Writes all rows to a CSV file.
    inline void write_csv(const std::string& path, const std::vector<Row>& rows) {
        std::ofstream out(path);
        if (!out) throw std::runtime_error("cannot write " + path);
        auto opt = [](const std::optional<double>& x) { return x ? std::to_string(*x) : std::string(); };
        out << "family,n,algorithm,time_ms,value,bound,certified,vs_best,guarantee\n";
        for (const Row& r : rows)
            out << r.family << ',' << r.n << ',' << r.algorithm << ',' << r.time_ms << ','
                << r.value << ',' << opt(r.bound) << ',' << opt(r.certified) << ','
                << opt(r.vs_best) << ",\"" << r.guarantee << "\"\n";
        std::printf("\nwrote %zu rows to %s\n", rows.size(), path.c_str());
    }

} // namespace approximo::bench
