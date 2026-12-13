// Tests for approximo::knapsack::Knapsack (the problem).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/knapsack/problem.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace approximo;
using namespace approximo::knapsack;
using doctest::Approx;

TEST_SUITE("knapsack::Knapsack") {

    TEST_CASE("accessors") {
        Knapsack p(10.0, {{6.0, 4.0}, {5.0, 3.0}});
        CHECK(p.capacity() == 10.0);
        CHECK(p.num_items() == 2);
        CHECK(p.value(0) == 6.0);
        CHECK(p.weight(0) == 4.0);
        CHECK(p.item(1).value == 5.0);
        CHECK(p.item(1).weight == 3.0);
        CHECK(Knapsack::sense == Sense::Maximize);
    }

    TEST_CASE("evaluate and is_feasible") {
        Knapsack p(7.0, {{6.0, 4.0}, {5.0, 3.0}, {4.0, 2.0}});

        CHECK(p.is_feasible({}));
        CHECK(p.is_feasible({0, 1}));                   // weight 7 = capacity
        CHECK_FALSE(p.is_feasible({0, 1, 2}));          // weight 9 > 7
        CHECK_FALSE(p.is_feasible({2, 2}));             // item packed twice
        CHECK_FALSE(p.is_feasible({0, 5}));             // index out of range

        CHECK(p.evaluate({0, 1}) == Approx(11.0));
        CHECK(p.evaluate({}) == 0.0);
    }

    TEST_CASE("rejects invalid input") {
        const double inf = std::numeric_limits<double>::infinity();
        CHECK_THROWS_AS(Knapsack(-1.0, {}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(inf, {}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(std::nan(""), {}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(5.0, {{-1.0, 1.0}}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(5.0, {{1.0, -1.0}}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(5.0, {{std::nan(""), 1.0}}), std::invalid_argument);
        CHECK_THROWS_AS(Knapsack(5.0, {{1.0, inf}}), std::invalid_argument);
    }

    TEST_CASE("zero capacity and no items are valid") {
        CHECK_NOTHROW(Knapsack(0.0, {{1.0, 1.0}}));
        CHECK_NOTHROW(Knapsack(5.0, {}));
    }
}
