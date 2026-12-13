#pragma once

#include <approximo/vertex_cover/problem.hpp>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace vertex_cover {

        /**
         * @brief Maximal matching vertex cover (Gavril, Yannakakis). 2-approximation for
         *        equal weights.
         *
         * Computes a maximal matching M greedily: scan the edges and keep every edge
         * whose endpoints are both still unmatched. Then output both endpoints of every
         * edge of M.
         *
         * Feasible: an edge with neither endpoint chosen would have both endpoints
         * unmatched, so it could be added to M, contradicting maximality.
         *
         * Lower bound: the edges of M share no vertex, so any cover needs a distinct
         * vertex for each of them, hence OPT >= sum_{(u,v) in M} min(w_u, w_v). (This is
         * a feasible dual LP solution: y_e = min(w_u, w_v) on matched edges, 0 elsewhere.)
         *
         * With equal weights c the output costs 2c|M| and the bound is c|M|, so it is a
         * 2-approximation. With unequal weights it has no guarantee (a star whose center
         * is cheap and whose leaves are expensive is arbitrarily bad), so the guarantee
         * is reported as heuristic(); the bound stays valid. Use LPRounding instead.
         *
         * Runs in O(n + m) time.
         */
        struct Matching {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "vertex_cover::matching";

            /**
             * @brief Runs the algorithm on an instance.
             * @param p The instance.
             * @return The endpoints of the matched edges, in matching order (u then v of
             *         each edge), the guarantee (ratio(2) if all weights are equal,
             *         heuristic() otherwise), and the matching lower bound on OPT.
             */
            Output<VertexCoverSolution> run(const VertexCover& p) const {
                std::vector<bool> matched(p.num_vertices(), false);
                VertexCoverSolution cover;
                double bound = 0.0;

                for (const auto& [u, v] : p.edges()) {
                    if (matched[u] || matched[v]) continue;
                    matched[u] = matched[v] = true;
                    cover.push_back(u);
                    cover.push_back(v);
                    bound += std::min(p.weight(u), p.weight(v));
                }

                return {std::move(cover),
                        p.has_uniform_weights() ? Guarantee::ratio(2.0) : Guarantee::heuristic(),
                        bound};
            }
        };

    } // namespace vertex_cover
} // namespace approximo
