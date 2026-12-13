// Tests for approximo::knapsack::Greedy (modified greedy, 2-approximation).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/knapsack/greedy.hpp>

#include <algorithm>
#include <random>
#include <set>
#include <vector>

using namespace approximo;
using namespace approximo::knapsack;
using doctest::Approx;

namespace {

    std::set<std::size_t> as_set(const KnapsackSolution& s) { return {s.begin(), s.end()}; }

    // Exact optimum by enumerating all subsets (small n only).
    double brute_force_opt(const Knapsack& p) {
        const std::size_t n = p.num_items();
        double best = 0.0;
        for (std::size_t mask = 0; mask < (std::size_t{1} << n); ++mask) {
            KnapsackSolution s;
            for (std::size_t i = 0; i < n; ++i)
                if (mask >> i & 1) s.push_back(i);
            if (p.is_feasible(s)) best = std::max(best, p.evaluate(s));
        }
        return best;
    }

    // Every Result should satisfy these, whatever the instance.
    void check_invariants(const Knapsack& p, const Result<KnapsackSolution>& r) {
        CHECK(p.is_feasible(r.solution));
        CHECK(r.value == Approx(p.evaluate(r.solution)));
        CHECK(r.sense == Sense::Maximize);
        CHECK(r.algorithm == Greedy::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.factor == 2.0);

        REQUIRE(r.bound.has_value());
        CHECK(*r.bound >= r.value - 1e-9);                          // value <= OPT <= bound
        CHECK(2.0 * r.value >= *r.bound - 1e-9);                    // value >= bound / 2 >= OPT / 2
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() >= 1.0);
        CHECK(*r.certified_ratio() <= 2.0 + 1e-9);
    }

} // namespace

TEST_SUITE("knapsack::Greedy") {

    TEST_CASE("density order is optimal: proven by the bound") {
        // Densities 3, 2, 1. Items 0 and 1 fill the capacity exactly.
        Knapsack p(5.0, {{6.0, 2.0}, {6.0, 3.0}, {4.0, 4.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(as_set(r.solution) == std::set<std::size_t>{0, 1});
        CHECK(r.value == Approx(12.0));
        CHECK(*r.bound == Approx(12.0));                // critical item 2 adds 0 * 4/4
        CHECK(*r.certified_ratio() == Approx(1.0));
    }

    TEST_CASE("everything fits: optimal, bound equals value") {
        Knapsack p(100.0, {{3.0, 1.0}, {5.0, 7.0}, {2.0, 9.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(as_set(r.solution) == std::set<std::size_t>{0, 1, 2});
        CHECK(r.value == Approx(10.0));
        CHECK(*r.bound == Approx(10.0));
    }

    TEST_CASE("bad case for plain density greedy: best single item wins") {
        // Item 0 is denser (2 vs 1) but item 1 alone is worth 50x more.
        Knapsack p(100.0, {{2.0, 1.0}, {100.0, 100.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == KnapsackSolution{1});
        CHECK(r.value == Approx(100.0));
        CHECK(*r.bound == Approx(2.0 + 99.0));          // item 0 + 99/100 of item 1
    }

    TEST_CASE("keeps packing smaller items after the critical one") {
        // Density order 0 (5), 1 (4), 2 (3). Item 1 does not fit after item 0, item 2 does.
        Knapsack p(10.0, {{30.0, 6.0}, {28.0, 7.0}, {9.0, 3.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == KnapsackSolution{0, 2});
        CHECK(r.value == Approx(39.0));
        CHECK(*r.bound == Approx(30.0 + 4.0 / 7.0 * 28.0));   // = 46
    }

    TEST_CASE("weighted classic: greedy is suboptimal but within the bound") {
        // OPT = items 1 + 2 = 220 (weight 50). Greedy by density takes 0 and 1 = 160.
        Knapsack p(50.0, {{60.0, 10.0}, {100.0, 20.0}, {120.0, 30.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.value == Approx(160.0));
        CHECK(*r.bound == Approx(160.0 + 20.0 / 30.0 * 120.0));  // = 240 >= OPT = 220
    }

    TEST_CASE("zero-weight items are always packed") {
        Knapsack p(0.0, {{5.0, 0.0}, {3.0, 1.0}, {2.0, 0.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(as_set(r.solution) == std::set<std::size_t>{0, 2});
        CHECK(r.value == Approx(7.0));
        CHECK(*r.bound == Approx(7.0));
    }

    TEST_CASE("zero-value items are never packed") {
        Knapsack p(10.0, {{0.0, 1.0}, {4.0, 2.0}, {0.0, 0.0}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == KnapsackSolution{1});
    }

    TEST_CASE("nothing to pack") {
        SUBCASE("no items") {
            Knapsack p(10.0, {});
            auto r = p.solve();
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(r.value == 0.0);
            CHECK(*r.bound == 0.0);
        }
        SUBCASE("every item is too heavy") {
            Knapsack p(1.0, {{5.0, 2.0}, {7.0, 3.0}});
            auto r = p.solve();
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(*r.bound == 0.0);
        }
        SUBCASE("zero capacity") {
            Knapsack p(0.0, {{5.0, 2.0}});
            auto r = p.solve();
            check_invariants(p, r);
            CHECK(r.solution.empty());
        }
    }

    TEST_CASE("explicit algorithm and result metadata") {
        Knapsack p(3.0, {{1.0, 1.0}, {2.0, 2.0}});
        auto r = p.solve(Greedy{});
        check_invariants(p, r);
        CHECK(r.runtime.count() >= 0);
    }

    TEST_CASE("small random instances: OPT / 2 <= value <= OPT <= bound") {
        std::mt19937 rng(99);
        for (int t = 0; t < 1000; ++t) {
            CAPTURE(t);
            const std::size_t n = rng() % 13;
            std::vector<Item> items(n);
            for (auto& it : items) {
                it.value  = (rng() % 6 == 0) ? 0.0 : double(rng() % 50);
                it.weight = (rng() % 8 == 0) ? 0.0 : double(1 + rng() % 30);
            }
            Knapsack p(double(rng() % 60), items);
            auto r = p.solve();
            check_invariants(p, r);

            const double opt = brute_force_opt(p);
            CHECK(r.value <= opt + 1e-9);
            CHECK(2.0 * r.value >= opt - 1e-9);
            CHECK(*r.bound >= opt - 1e-9);
        }
    }

    TEST_CASE("larger random instances with fractional data") {
        std::mt19937 rng(5);
        std::uniform_real_distribution<double> u(0.0, 1.0);
        for (int t = 0; t < 300; ++t) {
            CAPTURE(t);
            std::vector<Item> items(1 + rng() % 200);
            for (auto& it : items) it = {u(rng) * 100.0, u(rng) * 20.0};
            Knapsack p(u(rng) * 500.0, items);
            check_invariants(p, p.solve());
        }
    }
}
