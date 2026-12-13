// Benchmark: all set cover algorithms on generated instances of growing size.
//
//   ./build/benchmarks/set_cover_benchmark [--sizes 100,500,1000,2000] [--repetitions 5]
//                                          [--seed 42] [--csv results.csv]
//
// n is the number of elements. Instance families:
//  - unweighted:   m = n sets of 1..20 random elements, all weights 1;
//  - weighted:     the same, weights uniform in [1, 100];
//  - vertex-cover: a random graph with n edges on n/5 vertices; elements are edges, sets are
//                  vertices (the edges touching them), weights uniform in [1, 100], so f = 2.
// Every element is also put in one random set, so every instance has a cover.

#include "harness.hpp"

#include <approximo/set_cover/set_cover.hpp>

#include <random>
#include <string>
#include <vector>

using namespace approximo;
using namespace approximo::set_cover;

namespace {

    SetCover random_sets(std::size_t n, bool weighted, std::mt19937& rng) {
        const std::size_t m = n;
        std::uniform_int_distribution<std::size_t> element(0, n - 1), set(0, m - 1), size(1, 20);
        std::uniform_int_distribution<int> weight(1, 100);

        std::vector<std::vector<Element>> sets(m);
        for (auto& s : sets)
            for (std::size_t k = size(rng); k-- > 0;) s.push_back(element(rng));
        for (Element e = 0; e < n; ++e) sets[set(rng)].push_back(e);

        std::vector<double> w(m, 1.0);
        if (weighted)
            for (double& x : w) x = weight(rng);
        return SetCover(n, std::move(sets), std::move(w));
    }

    SetCover random_vertex_cover(std::size_t n, std::mt19937& rng) {
        const std::size_t v = std::max<std::size_t>(2, n / 5);
        std::uniform_int_distribution<std::size_t> vertex(0, v - 1);
        std::uniform_int_distribution<int> weight(1, 100);

        std::vector<std::vector<Element>> sets(v);
        for (Element e = 0; e < n; ++e) {
            const std::size_t a = vertex(rng);
            std::size_t b = vertex(rng);
            while (b == a) b = vertex(rng);
            sets[a].push_back(e);
            sets[b].push_back(e);
        }
        std::vector<double> w(v);
        for (double& x : w) x = weight(rng);
        return SetCover(n, std::move(sets), std::move(w));
    }

} // namespace

int main(int argc, char** argv) {
    const auto opt = bench::parse_options(argc, argv, {100, 500, 1000, 2000});
    bench::warn_if_debug();

    std::printf("set cover: %d repetitions per algorithm, seed %u\n\n", opt.repetitions, opt.seed);
    bench::print_header();

    std::vector<bench::Row> all;
    auto run = [&](const std::string& family, std::size_t n, const SetCover& p) {
        auto rows = bench::compare(family, n, p, opt.repetitions, Greedy{}, LPRounding{});
        bench::print_rows(rows);
        all.insert(all.end(), rows.begin(), rows.end());
    };

    for (std::size_t n : opt.sizes) {
        std::mt19937 rng(opt.seed + static_cast<unsigned>(n));
        run("unweighted",   n, random_sets(n, false, rng));
        run("weighted",     n, random_sets(n, true, rng));
        run("vertex-cover", n, random_vertex_cover(n, rng));
    }

    if (!opt.csv.empty()) bench::write_csv(opt.csv, all);
}
