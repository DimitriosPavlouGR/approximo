// Tests for approximo::vertex_cover::VertexCover (the problem).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/vertex_cover/problem.hpp>

#include <cmath>
#include <stdexcept>
#include <vector>

using namespace approximo::vertex_cover;
using doctest::Approx;

// ---------------------------------------------------------------------------
// VertexCover (the problem)
// ---------------------------------------------------------------------------

TEST_SUITE("vertex_cover::VertexCover") {

    TEST_CASE("accessors and edge normalization") {
        VertexCover p(5, {{3, 1}, {1, 3}, {0, 4}, {2, 1}});
        CHECK(p.num_vertices() == 5);
        CHECK(p.num_edges() == 3);                                   // (3,1) == (1,3)
        CHECK(p.edges() == std::vector<Edge>{{0, 4}, {1, 2}, {1, 3}}); // u < v, sorted, deduplicated
        CHECK(p.edge(2) == Edge{1, 3});
        CHECK(p.weight(0) == 1.0);                                   // unit default weights
        CHECK(p.has_uniform_weights());
    }

    TEST_CASE("weighted: evaluate sums the weights") {
        VertexCover p(3, {{0, 1}, {1, 2}}, {2.0, 5.0, 0.5});
        CHECK(p.weight(1) == 5.0);
        CHECK_FALSE(p.has_uniform_weights());
        CHECK(p.evaluate({0, 2}) == Approx(2.5));
        CHECK(p.evaluate({1}) == Approx(5.0));
        CHECK(VertexCover(2, {{0, 1}}, {3.0, 3.0}).has_uniform_weights());
    }

    TEST_CASE("evaluate and is_feasible") {
        // Path 0 - 1 - 2 - 3.
        VertexCover p(4, {{0, 1}, {1, 2}, {2, 3}});

        CHECK(p.is_feasible({1, 2}));
        CHECK(p.is_feasible({0, 1, 2, 3}));
        CHECK_FALSE(p.is_feasible({1}));                             // misses (2, 3)
        CHECK_FALSE(p.is_feasible({}));
        CHECK_FALSE(p.is_feasible({1, 2, 9}));                       // vertex out of range

        CHECK(p.evaluate({1, 2}) == Approx(2.0));
        CHECK(p.evaluate({}) == Approx(0.0));
    }

    TEST_CASE("graph without edges: empty cover is feasible") {
        VertexCover p(3, {});
        CHECK(p.is_feasible({}));
    }

    TEST_CASE("rejects invalid input") {
        CHECK_THROWS_AS(VertexCover(3, {{0, 3}}), std::invalid_argument);  // endpoint >= n
        CHECK_THROWS_AS(VertexCover(3, {{1, 1}}), std::invalid_argument);  // self-loop
        CHECK_THROWS_AS(VertexCover(2, {{0, 1}}, {1.0}), std::invalid_argument);               // weight count
        CHECK_THROWS_AS(VertexCover(2, {{0, 1}}, {1.0, -1.0}), std::invalid_argument);         // negative
        CHECK_THROWS_AS(VertexCover(2, {{0, 1}}, {1.0, std::nan("")}), std::invalid_argument); // NaN
    }
}
