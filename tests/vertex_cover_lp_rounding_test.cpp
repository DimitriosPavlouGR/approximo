// Tests for approximo::vertex_cover::LPRounding.
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/vertex_cover/lp_rounding.hpp>

#include <cstdint>
#include <limits>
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
        CHECK(r.algorithm == LPRounding::name);
        CHECK(r.guarantee.kind == Guarantee::Kind::Ratio);
        CHECK(r.guarantee.factor == 2.0);
        CHECK(as_set(r.solution).size() == r.solution.size());     // no vertex chosen twice

        REQUIRE(r.bound.has_value());
        CHECK(*r.bound >= 0.0);
        CHECK(*r.bound <= r.value + 1e-9);                          // bound <= OPT <= value
        CHECK(r.value <= 2.0 * *r.bound + 1e-6);                    // value <= 2 LP
    }

    // Minimum-weight vertex cover by brute force over all subsets (n <= ~16).
    double brute_force_opt(const VertexCover& p) {
        const std::size_t n = p.num_vertices();
        double best = std::numeric_limits<double>::infinity();
        for (std::uint32_t mask = 0; mask < (std::uint32_t{1} << n); ++mask) {
            bool ok = true;
            for (const auto& [u, v] : p.edges())
                if (!((mask >> u) & 1) && !((mask >> v) & 1)) { ok = false; break; }
            if (!ok) continue;
            double w = 0.0;
            for (Vertex v = 0; v < n; ++v)
                if ((mask >> v) & 1) w += p.weight(v);
            best = std::min(best, w);
        }
        return best;
    }

} // namespace

// ---------------------------------------------------------------------------
// LPRounding (the algorithm)
// ---------------------------------------------------------------------------

TEST_SUITE("vertex_cover::LPRounding") {

    TEST_CASE("weighted star: picks the cheap center, where matching would not") {
        // Center 0 costs 1, leaves cost 10. OPT = {0}; LP is integral here.
        VertexCover p(5, {{0, 1}, {0, 2}, {0, 3}, {0, 4}}, {1.0, 10.0, 10.0, 10.0, 10.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.solution == VertexCoverSolution{0});
        CHECK(r.value == Approx(1.0));
        CHECK(*r.bound == Approx(1.0));
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == Approx(1.0));
    }

    TEST_CASE("weighted star: expensive center, picks the leaves") {
        VertexCover p(4, {{0, 1}, {0, 2}, {0, 3}}, {10.0, 1.0, 1.0, 1.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.solution == VertexCoverSolution{1, 2, 3});
        CHECK(r.value == Approx(3.0));
        CHECK(*r.bound == Approx(3.0));
    }

    TEST_CASE("unweighted triangle: LP is all 1/2, rounding takes every vertex") {
        // LP = 1.5 with x = (1/2, 1/2, 1/2); OPT = 2; rounding returns all 3 vertices.
        VertexCover p(3, {{0, 1}, {1, 2}, {0, 2}});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.value == Approx(3.0));
        CHECK(*r.bound == Approx(1.5));
        CHECK(*r.certified_ratio() == Approx(2.0));
    }

    TEST_CASE("unweighted bipartite graph: LP is integral") {
        // Path 0 - 1 - 2 - 3: OPT = 2 = LP.
        VertexCover p(4, {{0, 1}, {1, 2}, {2, 3}});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(*r.bound == Approx(2.0));
        CHECK(r.value <= 4.0);
    }

    TEST_CASE("zero-weight vertices give a free cover") {
        VertexCover p(4, {{0, 1}, {0, 2}, {3, 1}}, {0.0, 0.0, 5.0, 5.0});
        auto r = p.solve(LPRounding{});
        check_invariants(p, r);

        CHECK(r.value == 0.0);
        CHECK(*r.bound == 0.0);
        REQUIRE(r.certified_ratio().has_value());
        CHECK(*r.certified_ratio() == 1.0);
    }

    TEST_CASE("graph without edges: empty cover") {
        SUBCASE("isolated vertices") {
            VertexCover p(3, {}, {1.0, 2.0, 3.0});
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);
            CHECK(r.solution.empty());
            CHECK(*r.bound == 0.0);
        }
        SUBCASE("no vertices") {
            VertexCover p(0, {});
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);
            CHECK(r.solution.empty());
        }
    }

    TEST_CASE("random small weighted graphs: bound <= OPT <= value <= 2 * OPT") {
        std::mt19937 rng(2024);
        for (int t = 0; t < 500; ++t) {
            CAPTURE(t);
            const std::size_t n = 2 + rng() % 11;
            const std::size_t m = rng() % (n * (n - 1) / 2 + 1);
            std::vector<Edge> edges;
            for (std::size_t k = 0; k < m; ++k) {
                const Vertex u = rng() % n;
                Vertex v = rng() % n;
                while (v == u) v = rng() % n;
                edges.emplace_back(u, v);
            }
            std::vector<double> w(n);
            for (double& x : w) x = (rng() % 5 == 0) ? 0.0 : double(rng() % 100) / 7.0;

            VertexCover p(n, edges, w);
            auto r = p.solve(LPRounding{});
            check_invariants(p, r);

            const double opt = brute_force_opt(p);
            CHECK(*r.bound <= opt + 1e-9);
            CHECK(opt <= r.value + 1e-9);
            CHECK(r.value <= 2.0 * opt + 1e-6);
        }
    }

    TEST_CASE("random large graphs satisfy all invariants") {
        std::mt19937 rng(99);
        for (int t = 0; t < 20; ++t) {
            CAPTURE(t);
            const std::size_t n = 2 + rng() % 400;
            std::vector<Edge> edges;
            for (std::size_t k = rng() % (5 * n); k-- > 0;) {
                const Vertex u = rng() % n;
                Vertex v = rng() % n;
                while (v == u) v = rng() % n;
                edges.emplace_back(u, v);
            }
            std::vector<double> w(n);
            for (double& x : w) x = 1.0 + double(rng() % 100);
            VertexCover p(n, edges, w);
            check_invariants(p, p.solve(LPRounding{}));
        }
    }
}
