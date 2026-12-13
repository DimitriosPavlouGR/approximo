// Tests for approximo::vertex_cover::Matching.
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/vertex_cover/matching.hpp>

#include <bit>
#include <cstdint>
#include <random>
#include <set>
#include <vector>

using namespace approximo;
using namespace approximo::vertex_cover;
using doctest::Approx;

namespace {

    std::set<Vertex> as_set(const VertexCoverSolution& s) { return {s.begin(), s.end()}; }

    // Every Result should satisfy these, whatever the instance.
    void check_invariants(const VertexCover& p, const Result<VertexCoverSolution>& r) {
        CHECK(p.is_feasible(r.solution));
        CHECK(r.value == Approx(p.evaluate(r.solution)));
        CHECK(r.sense == Sense::Minimize);
        CHECK(r.algorithm == Matching::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.factor == 2.0);
        CHECK(as_set(r.solution).size() == r.solution.size());     // no vertex chosen twice
        CHECK(r.solution.size() % 2 == 0);                          // both endpoints of each matched edge

        REQUIRE(r.bound.has_value());
        CHECK(r.value == 2.0 * *r.bound);                           // |S| = 2|M|
    }

    // Minimum vertex cover size by brute force over all subsets (n <= ~16).
    std::size_t brute_force_opt(const VertexCover& p) {
        const std::size_t n = p.num_vertices();
        std::size_t best = n;
        for (std::uint32_t mask = 0; mask < (std::uint32_t{1} << n); ++mask) {
            const auto size = static_cast<std::size_t>(std::popcount(mask));
            if (size >= best) continue;
            bool ok = true;
            for (const auto& [u, v] : p.edges())
                if (!((mask >> u) & 1) && !((mask >> v) & 1)) { ok = false; break; }
            if (ok) best = size;
        }
        return best;
    }

} // namespace

// ---------------------------------------------------------------------------
// Matching (the algorithm)
// ---------------------------------------------------------------------------

TEST_SUITE("vertex_cover::Matching") {

    TEST_CASE("single edge: picks both endpoints, ratio 2 is tight") {
        VertexCover p(2, {{0, 1}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(as_set(r.solution) == std::set<Vertex>{0, 1});
        CHECK(r.value == 2.0);
        CHECK(*r.bound == 1.0);
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == Approx(2.0));
    }

    TEST_CASE("star: matching has one edge, cover has 2 vertices, OPT is the center") {
        VertexCover p(5, {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.value == 2.0);
        CHECK(*r.bound == 1.0);
        CHECK(as_set(r.solution).count(0) == 1);
    }

    TEST_CASE("perfect matching on a path of 4 vertices") {
        // Path 0 - 1 - 2 - 3: edges scanned (0,1), (1,2), (2,3) -> M = {(0,1), (2,3)}.
        VertexCover p(4, {{0, 1}, {1, 2}, {2, 3}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution == VertexCoverSolution{0, 1, 2, 3});
        CHECK(*r.bound == 2.0);                                     // OPT = 2 ({1, 2})
    }

    TEST_CASE("triangle") {
        VertexCover p(3, {{0, 1}, {1, 2}, {0, 2}});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.value == 2.0);                                      // optimal here
        CHECK(*r.bound == 1.0);
    }

    TEST_CASE("graph without edges: empty cover, proven optimal") {
        VertexCover p(4, {});
        auto r = p.solve();
        check_invariants(p, r);

        CHECK(r.solution.empty());
        CHECK(*r.bound == 0.0);
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == 1.0);
    }

    TEST_CASE("empty graph") {
        VertexCover p(0, {});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.solution.empty());
    }

    TEST_CASE("equal non-unit weights: still a 2-approximation") {
        VertexCover p(3, {{0, 1}, {1, 2}}, {4.0, 4.0, 4.0});
        auto r = p.solve();
        check_invariants(p, r);
        CHECK(r.value == 8.0);
        CHECK(*r.bound == 4.0);
    }

    TEST_CASE("unequal weights: heuristic, but the bound stays valid") {
        // Star with cheap center 0 and expensive leaves: matching takes (0, 1), cost 11;
        // OPT = {0} costs 1. Bound = min(1, 10) = 1.
        VertexCover p(4, {{0, 1}, {0, 2}, {0, 3}}, {1.0, 10.0, 10.0, 10.0});
        auto r = p.solve();
        CHECK(p.is_feasible(r.solution));
        CHECK(r.guarantee.kind == Guarantee::Kind::Heuristic);
        CHECK(r.value == Approx(11.0));
        REQUIRE(r.bound.has_value());
        CHECK(*r.bound == Approx(1.0));
    }

    TEST_CASE("explicit algorithm and result metadata") {
        VertexCover p(3, {{0, 1}, {1, 2}});
        auto r = p.solve(Matching{});
        check_invariants(p, r);
        CHECK(r.runtime.count() >= 0);
    }

    TEST_CASE("random small graphs: bound <= OPT <= value <= 2 * OPT") {
        std::mt19937 rng(12345);
        for (int t = 0; t < 1000; ++t) {
            CAPTURE(t);
            const std::size_t n = 2 + rng() % 13;
            const std::size_t m = rng() % (n * (n - 1) / 2 + 1);
            std::vector<Edge> edges;
            for (std::size_t k = 0; k < m; ++k) {
                const Vertex u = rng() % n;
                Vertex v = rng() % n;
                while (v == u) v = rng() % n;
                edges.emplace_back(u, v);
            }

            VertexCover p(n, edges);
            auto r = p.solve();
            check_invariants(p, r);

            const double opt = double(brute_force_opt(p));
            CHECK(*r.bound <= opt);
            CHECK(opt <= r.value);
            CHECK(r.value <= 2.0 * opt);
        }
    }

    TEST_CASE("random large graphs satisfy all invariants") {
        std::mt19937 rng(777);
        for (int t = 0; t < 50; ++t) {
            CAPTURE(t);
            const std::size_t n = 2 + rng() % 500;
            std::vector<Edge> edges;
            for (std::size_t k = rng() % (5 * n); k-- > 0;) {
                const Vertex u = rng() % n;
                Vertex v = rng() % n;
                while (v == u) v = rng() % n;
                edges.emplace_back(u, v);
            }
            VertexCover p(n, edges);
            check_invariants(p, p.solve());
        }
    }
}
