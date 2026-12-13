// Tests for approximo::set_cover::LPRounding (Hochbaum's deterministic LP rounding).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/set_cover/lp_rounding.hpp>
#include <approximo/set_cover/greedy.hpp>     // cross-checked against Greedy

#include <algorithm>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>
#include <vector>

using namespace approximo;
using namespace approximo::set_cover;
using doctest::Approx;

namespace {

    std::set<std::size_t> as_set(const SetCoverSolution& s) { return {s.begin(), s.end()}; }

    std::size_t max_frequency(const SetCover& p) {
        std::vector<std::size_t> freq(p.universe_size(), 0);
        for (std::size_t i = 0; i < p.num_sets(); ++i)
            for (Element e : p.set(i)) ++freq[e];
        return freq.empty() ? 0 : *std::max_element(freq.begin(), freq.end());
    }

    // Exact optimum by enumerating all subsets (small m only).
    double brute_force_opt(const SetCover& p) {
        const std::size_t m = p.num_sets();
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t mask = 0; mask < (std::size_t{1} << m); ++mask) {
            SetCoverSolution s;
            for (std::size_t i = 0; i < m; ++i)
                if (mask >> i & 1) s.push_back(i);
            if (p.is_feasible(s)) best = std::min(best, p.evaluate(s));
        }
        return best;
    }

    // Every Result should satisfy these, whatever the instance.
    void check_invariants(const SetCover& p, const Result<SetCoverSolution>& r) {
        CHECK(p.is_feasible(r.solution));
        CHECK(r.value == Approx(p.evaluate(r.solution)));
        CHECK(r.sense == Sense::Minimize);
        CHECK(r.algorithm == LPRounding::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.formula == "f");
        CHECK(r.guarantee.factor == Approx(double(std::max<std::size_t>(max_frequency(p), 1))));
        CHECK(as_set(r.solution).size() == r.solution.size());     // no set chosen twice

        REQUIRE(r.bound.has_value());
        CHECK(*r.bound >= 0.0);
        CHECK(*r.bound <= r.value + 1e-9);                          // bound <= OPT <= value
        CHECK(r.value <= r.guarantee.factor * *r.bound + 1e-6);     // value <= f * LP
    }

} // namespace

TEST_SUITE("set_cover::LPRounding") {

    TEST_CASE("unweighted: one set covers everything, LP is integral") {
        SetCover p(4, {{0, 1}, {0, 1, 2, 3}, {2, 3}});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{1});
        CHECK(r.value == Approx(1.0));
        CHECK(*r.bound == Approx(1.0));
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == Approx(1.0));
    }

    TEST_CASE("unweighted: triangle vertex cover hits the factor f = 2 exactly") {
        // Elements = edges {01, 12, 02}, sets = vertices. LP puts 1/2 on every vertex
        // (LP = 1.5), rounding takes all three (cost 3 = 2 * 1.5); OPT is 2.
        SetCover p(3, {{0, 2}, {0, 1}, {1, 2}});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.guarantee.factor == Approx(2.0));
        CHECK(as_set(r.solution) == std::set<std::size_t>{0, 1, 2});
        CHECK(r.value == Approx(3.0));
        CHECK(*r.bound == Approx(1.5));
        CHECK(*r.certified_ratio() == Approx(2.0));
    }

    TEST_CASE("f = 1: disjoint sets are all required and the result is exact") {
        SetCover p(5, {{0, 1}, {2}, {3, 4}}, {2.0, 1.0, 4.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.guarantee.factor == Approx(1.0));
        CHECK(as_set(r.solution) == std::set<std::size_t>{0, 1, 2});
        CHECK(r.value == Approx(7.0));
        CHECK(*r.bound == Approx(7.0));
    }

    TEST_CASE("weighted: two cheap small sets beat one expensive big set") {
        SetCover p(4, {{0, 1, 2, 3}, {0, 1}, {2, 3}}, {5.0, 1.0, 1.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(as_set(r.solution) == std::set<std::size_t>{1, 2});
        CHECK(r.value == Approx(2.0));
        CHECK(*r.bound == Approx(2.0));
    }

    TEST_CASE("weighted: big set is cheaper than the small ones together") {
        SetCover p(4, {{0, 1, 2, 3}, {0, 1}, {2, 3}}, {3.0, 2.0, 2.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{0});
        CHECK(r.value == Approx(3.0));
        CHECK(*r.bound == Approx(3.0));
    }

    TEST_CASE("weighted: zero-weight sets give a free cover") {
        SetCover p(3, {{0}, {1, 2}, {0, 1, 2}}, {0.0, 0.0, 1.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.value == 0.0);
        CHECK(*r.bound == 0.0);
    }

    TEST_CASE("single element: picks the cheaper of two sets") {
        SetCover p(1, {{0}, {0}}, {3.0, 2.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{1});
        CHECK(r.value == Approx(2.0));
    }

    TEST_CASE("empty universe") {
        SUBCASE("no sets") {
            SetCover p(0, {});
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(r.value == 0.0);
        }
        SUBCASE("only empty sets: none is picked") {
            SetCover p(0, {{}, {}}, {1.0, 2.0});
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(r.value == 0.0);
        }
    }

    TEST_CASE("infeasible instance throws") {
        CHECK_THROWS_AS(SetCover(3, {{0}, {1}}).solve(LPRounding{}), std::invalid_argument);
        CHECK_THROWS_AS(SetCover(2, {}).solve(LPRounding{}), std::invalid_argument);
    }

    TEST_CASE("small random instances: bound <= OPT <= value <= f * OPT") {
        std::mt19937 rng(2024);
        for (int t = 0; t < 300; ++t) {
            CAPTURE(t);
            const std::size_t n = 1 + rng() % 12;
            const std::size_t m = 1 + rng() % 10;
            std::vector<std::vector<Element>> sets(m);
            std::vector<double> w(m);
            for (auto& s : sets)
                for (std::size_t k = rng() % 5; k-- > 0;) s.push_back(rng() % n);
            for (std::size_t e = 0; e < n; ++e) sets[rng() % m].push_back(e);  // ensure coverable
            for (auto& x : w) x = (rng() % 5 == 0) ? 0.0 : double(1 + rng() % 20);

            SetCover p(n, sets, w);
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);

            const double opt = brute_force_opt(p);
            CHECK(*r.bound <= opt + 1e-6);
            CHECK(r.value >= opt - 1e-6);
            CHECK(r.value <= r.guarantee.factor * opt + 1e-6);
        }
    }

    TEST_CASE("larger random instances: consistent with Greedy") {
        std::mt19937 rng(7);
        for (int t = 0; t < 200; ++t) {
            CAPTURE(t);
            const std::size_t n = 1 + rng() % 80;
            const std::size_t m = 1 + rng() % 60;
            std::vector<std::vector<Element>> sets(m);
            std::vector<double> w(m);
            for (auto& s : sets)
                for (std::size_t k = rng() % 15; k-- > 0;) s.push_back(rng() % n);
            for (std::size_t e = 0; e < n; ++e) sets[rng() % m].push_back(e);
            for (auto& x : w) x = double(rng() % 100) / 3.0;

            SetCover p(n, sets, w);
            auto lp     = p.solve(LPRounding{});
            auto greedy = p.solve(Greedy{});
            check_invariants(p, lp);

            // Both lower bounds are <= OPT <= both values.
            CHECK(*lp.bound <= greedy.value + 1e-6);
            CHECK(*greedy.bound <= lp.value + 1e-6);
            // The LP bound is the LP optimum: at least as strong as greedy's dual-fitting bound.
            CHECK(*lp.bound >= *greedy.bound - 1e-6);
        }
    }
}
