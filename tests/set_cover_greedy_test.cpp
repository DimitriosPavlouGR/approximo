// Tests for approximo::set_cover::Greedy.
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/set_cover/greedy.hpp>

#include <random>
#include <set>
#include <stdexcept>
#include <vector>

using namespace approximo;
using namespace approximo::set_cover;
using doctest::Approx;

namespace {

    std::set<std::size_t> as_set(const SetCoverSolution& s) { return {s.begin(), s.end()}; }

    // Every Result should satisfy these, whatever the instance.
    void check_invariants(const SetCover& p, const Result<SetCoverSolution>& r) {
        CHECK(p.is_feasible(r.solution));
        CHECK(r.value == Approx(p.evaluate(r.solution)));
        CHECK(r.sense == Sense::Minimize);
        CHECK(r.algorithm == Greedy::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.factor >= 1.0);
        CHECK(as_set(r.solution).size() == r.solution.size());     // no set chosen twice

        REQUIRE(r.bound.has_value());
        CHECK(*r.bound <= r.value + 1e-9);                          // bound <= OPT <= value
        CHECK(r.value <= r.guarantee.factor * *r.bound + 1e-9);     // value <= H(d) * OPT
    }

} // namespace

// ---------------------------------------------------------------------------
// Greedy (the algorithm)
// ---------------------------------------------------------------------------

TEST_SUITE("set_cover::Greedy") {

    TEST_CASE("unweighted: one set covers everything") {
        SetCover p(4, {{0, 1}, {0, 1, 2, 3}, {2, 3}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{1});
        CHECK(r.value == Approx(1.0));
        CHECK(*r.bound == Approx(1.0));
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == Approx(1.0));
    }

    TEST_CASE("unweighted: classic case where greedy is suboptimal") {
        // OPT = {0, 1} with cost 2; greedy first grabs the 4-element set 2, ends with 3 sets.
        SetCover p(6, {{0, 1, 2}, {3, 4, 5}, {0, 1, 3, 4}, {2}, {5}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution.front() == 2);
        CHECK(r.value == Approx(3.0));
        CHECK(*r.bound <= 2.0 + 1e-9);                              // must not exceed OPT
        CHECK(r.guarantee.formula == "H(4)");
        CHECK(r.guarantee.factor == Approx(1.0 + 1.0 / 2 + 1.0 / 3 + 1.0 / 4));
    }

    TEST_CASE("weighted: two cheap small sets beat one expensive big set") {
        SetCover p(4, {{0, 1, 2, 3}, {0, 1}, {2, 3}}, {5.0, 1.0, 1.0});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.value == Approx(2.0));
        CHECK(as_set(r.solution) == std::set<std::size_t>{1, 2});
    }

    TEST_CASE("weighted: big set is cheaper per element") {
        SetCover p(4, {{0, 1, 2, 3}, {0, 1}, {2, 3}}, {3.0, 2.0, 2.0});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{0});
        CHECK(r.value == Approx(3.0));
    }

    TEST_CASE("weighted: zero-weight sets give a free cover") {
        SetCover p(3, {{0}, {1, 2}, {0, 1, 2}}, {0.0, 0.0, 1.0});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.value == 0.0);
        CHECK(*r.bound == 0.0);
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == 1.0);
    }

    TEST_CASE("single element: picks the cheaper of two sets") {
        SetCover p(1, {{0}, {0}}, {3.0, 2.0});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == SetCoverSolution{1});
        CHECK(r.value == Approx(2.0));
    }

    TEST_CASE("empty universe") {
        SUBCASE("no sets") {
            SetCover p(0, {});
            auto r = p.solve();
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(r.value == 0.0);
        }
        SUBCASE("only empty sets: none is picked") {
            SetCover p(0, {{}, {}}, {1.0, 2.0});
            auto r = p.solve();
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(r.value == 0.0);
        }
    }

    TEST_CASE("infeasible instance throws") {
        CHECK_THROWS_AS(SetCover(3, {{0}, {1}}).solve(), std::invalid_argument);   // element 2 uncovered
        CHECK_THROWS_AS(SetCover(2, {}).solve(), std::invalid_argument);           // no sets at all
    }

    TEST_CASE("explicit algorithm and result metadata") {
        SetCover p(3, {{0, 1}, {1, 2}});
        auto r = p.solve(Greedy{});
        check_invariants(p, r);
        CHECK(r.runtime.count() >= 0);
    }

    TEST_CASE("random instances satisfy all invariants") {
        std::mt19937 rng(12345);
        for (int t = 0; t < 2000; ++t) {
            CAPTURE(t);
            const std::size_t n = rng() % 40;
            const std::size_t m = 1 + rng() % 25;
            std::vector<std::vector<Element>> sets(m);
            std::vector<double> w(m);
            if (n > 0) {
                for (auto& s : sets)
                    for (std::size_t k = rng() % 10; k-- > 0;) s.push_back(rng() % n);
                for (std::size_t e = 0; e < n; ++e) sets[rng() % m].push_back(e);  // ensure coverable
            }
            for (auto& x : w) x = (rng() % 4 == 0) ? 0.0 : double(rng() % 100) / 7.0;

            SetCover p(n, sets, w);
            check_invariants(p, p.solve());
        }
    }
}
