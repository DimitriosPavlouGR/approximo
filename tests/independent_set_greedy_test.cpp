// Tests for approximo::independent_set::Greedy.
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/independent_set/greedy.hpp>

#include <bit>
#include <cstdint>
#include <random>
#include <vector>

using namespace approximo;
using namespace approximo::independent_set;
using doctest::Approx;

namespace {

    // Every Result should satisfy these, whatever the instance.
    void check_invariants(const IndependentSet& p, const Result<IndependentSetSolution>& r) {
        CHECK(p.is_feasible(r.solution));                           // also: no duplicates
        CHECK(r.value == Approx(p.evaluate(r.solution)));
        CHECK(r.sense == Sense::Maximize);
        CHECK(r.algorithm == Greedy::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.factor >= 1.0);

        REQUIRE(r.bound.has_value());
        CHECK(*r.bound >= r.value);                                 // value <= OPT <= bound
        CHECK(*r.bound <= double(p.num_vertices()));
    }

    // Replays the run: each picked vertex must have minimum degree in the graph that
    // remained when it was picked, and the picks must exhaust the graph (maximality).
    void check_min_degree_order(const IndependentSet& p, const IndependentSetSolution& sol) {
        const std::size_t n = p.num_vertices();
        std::vector<bool> removed(n, false);
        auto live_degree = [&](Vertex v) {
            std::size_t d = 0;
            for (Vertex u : p.neighbors(v)) d += !removed[u];
            return d;
        };
        for (Vertex v : sol) {
            REQUIRE_FALSE(removed[v]);
            const std::size_t dv = live_degree(v);
            for (Vertex u = 0; u < n; ++u)
                if (!removed[u]) CHECK(dv <= live_degree(u));
            removed[v] = true;
            for (Vertex u : p.neighbors(v)) removed[u] = true;
        }
        for (Vertex u = 0; u < n; ++u) CHECK(removed[u]);
    }

    // Maximum independent set size by brute force over all subsets (n <= ~16).
    std::size_t brute_force_opt(const IndependentSet& p) {
        const std::size_t n = p.num_vertices();
        std::size_t best = 0;
        for (std::uint32_t mask = 0; mask < (std::uint32_t{1} << n); ++mask) {
            const auto size = static_cast<std::size_t>(std::popcount(mask));
            if (size <= best) continue;
            bool ok = true;
            for (const auto& [u, v] : p.edges())
                if (((mask >> u) & 1) && ((mask >> v) & 1)) { ok = false; break; }
            if (ok) best = size;
        }
        return best;
    }

    std::vector<Edge> random_edges(std::size_t n, std::size_t m, std::mt19937& rng) {
        std::vector<Edge> edges;
        for (std::size_t k = 0; k < m; ++k) {
            const Vertex u = rng() % n;
            Vertex v = rng() % n;
            while (v == u) v = rng() % n;
            edges.emplace_back(u, v);
        }
        return edges;
    }

} // namespace

// ---------------------------------------------------------------------------
// Greedy (the algorithm)
// ---------------------------------------------------------------------------

TEST_SUITE("independent_set::Greedy") {

    TEST_CASE("star: picks the leaves, not the center") {
        IndependentSet p(5, {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
        auto r = p.solve();
        check_invariants(p, r);
        check_min_degree_order(p, r.solution);

        CHECK(r.value == 4.0);
        CHECK(*r.bound == 4.0);                                     // n - |M| = 5 - 1
        CHECK(*r.certified_ratio() == Approx(1.0));
        CHECK(r.guarantee.formula == "(4+2)/3");
        CHECK(r.guarantee.factor == Approx(2.0));
    }

    TEST_CASE("path of 5 vertices: picks both ends first, finds OPT = 3") {
        IndependentSet p(5, {{0, 1}, {1, 2}, {2, 3}, {3, 4}});
        auto r = p.solve();
        check_invariants(p, r);
        check_min_degree_order(p, r.solution);
        CHECK(r.value == 3.0);
        CHECK(*r.bound == 3.0);                                     // 5 - 2
    }

    TEST_CASE("complete graph: one vertex") {
        IndependentSet p(4, {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.value == 1.0);
        CHECK(*r.bound == 2.0);                                     // matching bound is loose here
    }

    TEST_CASE("perfect matching: one endpoint per edge, ratio 1") {
        IndependentSet p(6, {{0, 1}, {2, 3}, {4, 5}});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.value == 3.0);
        CHECK(*r.bound == 3.0);
        CHECK(r.guarantee.factor == 1.0);                           // (1+2)/3
    }

    TEST_CASE("graph without edges: takes every vertex") {
        IndependentSet p(4, {});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.value == 4.0);
        CHECK(*r.bound == 4.0);
        CHECK(r.guarantee.factor == 1.0);                           // max(1, 2/3)
    }

    TEST_CASE("empty graph") {
        IndependentSet p(0, {});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.solution.empty());
        CHECK(*r.bound == 0.0);
    }

    TEST_CASE("explicit algorithm and result metadata") {
        IndependentSet p(3, {{0, 1}, {1, 2}});
        auto r = p.solve(Greedy{});
        check_invariants(p, r);
        CHECK(r.runtime.count() >= 0);
    }

    TEST_CASE("random small graphs: value <= OPT <= bound, OPT <= (Δ+2)/3 * value") {
        std::mt19937 rng(4242);
        for (int t = 0; t < 1000; ++t) {
            CAPTURE(t);
            const std::size_t n = 1 + rng() % 14;
            const std::size_t m = rng() % (n * (n - 1) / 2 + 1);
            IndependentSet p(n, random_edges(n, m, rng));
            auto r = p.solve();
            check_invariants(p, r);
            check_min_degree_order(p, r.solution);

            const double opt = double(brute_force_opt(p));
            CHECK(r.value <= opt);
            CHECK(opt <= *r.bound);
            CHECK(opt <= r.guarantee.factor * r.value + 1e-9);

            // Caro-Wei: greedy finds at least sum_v 1/(d(v)+1).
            double caro_wei = 0.0;
            for (Vertex v = 0; v < n; ++v) caro_wei += 1.0 / double(p.degree(v) + 1);
            CHECK(r.value >= caro_wei - 1e-9);
        }
    }

    TEST_CASE("random large graphs satisfy all invariants") {
        std::mt19937 rng(31337);
        for (int t = 0; t < 30; ++t) {
            CAPTURE(t);
            const std::size_t n = 1 + rng() % 300;
            IndependentSet p(n, random_edges(n, rng() % (4 * n + 1), rng));
            auto r = p.solve();
            check_invariants(p, r);
            check_min_degree_order(p, r.solution);
        }
    }
}
