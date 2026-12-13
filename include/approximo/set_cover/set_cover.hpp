#pragma once

/**
 * @file
 * @brief Set cover: the problem and all its algorithms.
 *
 * Convenience header. Include a single file instead for less:
 *  - problem.hpp      the SetCover problem;
 *  - greedy.hpp       Greedy, H(d)-approximation (the default algorithm);
 *  - lp_rounding.hpp  LPRounding, f-approximation (needs HiGHS).
 */

#include <approximo/set_cover/problem.hpp>
#include <approximo/set_cover/greedy.hpp>
#include <approximo/set_cover/lp_rounding.hpp>
