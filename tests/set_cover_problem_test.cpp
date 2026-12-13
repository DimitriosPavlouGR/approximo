// Tests for approximo::set_cover::SetCover (the problem).
//
// Build & run (from the repo root):
//   cmake -S . -B build && cmake --build build && ctest --test-dir build

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <approximo/set_cover/problem.hpp>

#include <cmath>
#include <stdexcept>
#include <vector>

using namespace approximo::set_cover;
using doctest::Approx;

// ---------------------------------------------------------------------------
// SetCover (the problem)
// ---------------------------------------------------------------------------

TEST_SUITE("set_cover::SetCover") {

    TEST_CASE("accessors, normalization and unit default weights") {
        SetCover p(5, {{3, 1, 1, 0}, {4, 2}});
        CHECK(p.universe_size() == 5);
        CHECK(p.num_sets() == 2);
        CHECK(p.set(0) == std::vector<Element>{0, 1, 3});          // sorted, deduplicated
        CHECK(p.set(1) == std::vector<Element>{2, 4});
        CHECK(p.weight(0) == 1.0);
        CHECK(p.weight(1) == 1.0);
    }

    TEST_CASE("evaluate and is_feasible") {
        SetCover p(4, {{0, 1}, {2, 3}, {1, 2}}, {2.0, 3.0, 0.5});

        CHECK(p.is_feasible({0, 1}));
        CHECK_FALSE(p.is_feasible({0, 2}));                         // misses element 3
        CHECK_FALSE(p.is_feasible({}));
        CHECK_FALSE(p.is_feasible({0, 7}));                         // set index out of range

        CHECK(p.evaluate({0, 1}) == Approx(5.0));
        CHECK(p.evaluate({}) == Approx(0.0));
    }

    TEST_CASE("rejects invalid input") {
        CHECK_THROWS_AS(SetCover(3, {{0, 3}}), std::invalid_argument);                       // element >= n
        CHECK_THROWS_AS(SetCover(2, {{0}, {1}}, {1.0}), std::invalid_argument);              // weight count
        CHECK_THROWS_AS(SetCover(2, {{0}, {1}}, {1.0, -1.0}), std::invalid_argument);        // negative
        CHECK_THROWS_AS(SetCover(2, {{0}, {1}}, {1.0, std::nan("")}), std::invalid_argument); // NaN
    }
}
