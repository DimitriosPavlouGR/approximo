#pragma once

/**
 * @file
 * @brief Vertex cover: the problem and all its algorithms.
 *
 * Convenience header. Include a single file instead for less:
 *  - problem.hpp      the VertexCover problem;
 *  - matching.hpp     Matching, 2-approximation for equal weights (the default algorithm);
 *  - lp_rounding.hpp  LPRounding, 2-approximation for any weights (needs HiGHS).
 */

#include <approximo/vertex_cover/problem.hpp>
#include <approximo/vertex_cover/matching.hpp>
#include <approximo/vertex_cover/lp_rounding.hpp>
