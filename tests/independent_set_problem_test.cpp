// Tests for approximo::independent_set::IndependentSet (the problem).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/independent_set/problem.hpp>

#include <stdexcept>
#include <vector>

using namespace approximo::independent_set;
using doctest::Approx;

namespace {
    std::vector<Vertex> as_vector(std::span<const Vertex> s) { return {s.begin(), s.end()}; }
}

// ---------------------------------------------------------------------------
// IndependentSet (the problem)
// ---------------------------------------------------------------------------

TEST_SUITE("independent_set::IndependentSet") {

    TEST_CASE("accessors, edge normalization and adjacency") {
        IndependentSet p(5, {{3, 1}, {1, 3}, {0, 4}, {2, 1}});
        CHECK(p.num_vertices() == 5);
        CHECK(p.num_edges() == 3);                                   // (3,1) == (1,3)
        CHECK(p.edges() == std::vector<Edge>{{0, 4}, {1, 2}, {1, 3}}); // u < v, sorted, deduplicated
        CHECK(p.edge(0) == Edge{0, 4});

        CHECK(as_vector(p.neighbors(1)) == std::vector<Vertex>{2, 3});
        CHECK(as_vector(p.neighbors(4)) == std::vector<Vertex>{0});
        CHECK(p.degree(1) == 2);
        CHECK(p.degree(3) == 1);
        CHECK(p.max_degree() == 2);
        CHECK(IndependentSet(3, {}).max_degree() == 0);
    }

    TEST_CASE("evaluate and is_feasible") {
        // Path 0 - 1 - 2 - 3.
        IndependentSet p(4, {{0, 1}, {1, 2}, {2, 3}});

        CHECK(p.is_feasible({0, 2}));
        CHECK(p.is_feasible({0, 3}));
        CHECK(p.is_feasible({}));
        CHECK_FALSE(p.is_feasible({1, 2}));                          // adjacent
        CHECK_FALSE(p.is_feasible({0, 0}));                          // duplicate
        CHECK_FALSE(p.is_feasible({0, 9}));                          // vertex out of range

        CHECK(p.evaluate({0, 2}) == Approx(2.0));
        CHECK(p.evaluate({}) == Approx(0.0));
    }

    TEST_CASE("rejects invalid input") {
        CHECK_THROWS_AS(IndependentSet(3, {{0, 3}}), std::invalid_argument);  // endpoint >= n
        CHECK_THROWS_AS(IndependentSet(3, {{1, 1}}), std::invalid_argument);  // self-loop
    }
}
