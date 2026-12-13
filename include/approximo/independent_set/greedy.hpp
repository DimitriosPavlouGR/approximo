#pragma once

#include <approximo/independent_set/problem.hpp>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace independent_set {

        /**
         * @brief Minimum-degree greedy (Halldórsson & Radhakrishnan 1997).
         *        (Δ+2)/3-approximation.
         *
         * While the graph is not empty: pick a vertex v of minimum degree in the
         * remaining graph, add it to S, and remove v and its neighbors.
         *
         * Guarantees, with Δ the maximum degree and d(v) the degree of v:
         *  - |S| >= OPT / ((Δ+2)/3)   (Halldórsson & Radhakrishnan 1997);
         *  - |S| >= sum_v 1/(d(v)+1) >= n / (d_avg + 1)   (Caro-Wei / Turán bound).
         *
         * Upper bound: for any matching M, an independent set contains at most one
         * endpoint of each matched edge, so OPT <= n - |M|. A maximal matching is
         * computed greedily for this. (When the greedy set and the bound meet, the
         * solution is proven optimal.)
         *
         * Runs in O(n + m) time with a bucket queue on degrees.
         */
        struct Greedy {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "independent_set::greedy";

            /**
             * @brief Runs min-degree greedy on an instance.
             * @param p The instance.
             * @return The chosen vertices in the order they were picked, the guarantee
             *         ratio((Δ+2)/3, "(Δ+2)/3"), and the matching upper bound on OPT.
             */
            Output<IndependentSetSolution> run(const IndependentSet& p) const {
                const std::size_t n = p.num_vertices();

                std::vector<std::size_t> deg(n);
                std::vector<bool> removed(n, false);
                std::size_t max_deg = 0;
                for (Vertex v = 0; v < n; ++v) {
                    deg[v] = p.degree(v);
                    max_deg = std::max(max_deg, deg[v]);
                }

                // Lazy bucket queue: bucket[d] holds vertices that had degree d when pushed.
                // An entry is stale if the vertex was removed or its degree changed since.
                // `low` is a lower bound on the minimum degree of the remaining graph: a
                // degree only drops by one at a time from a value >= low, so after a
                // decrement low = min(low, new degree) keeps it a lower bound.
                std::vector<std::vector<Vertex>> bucket(max_deg + 1);
                for (Vertex v = 0; v < n; ++v) bucket[deg[v]].push_back(v);
                std::size_t low = 0;

                IndependentSetSolution chosen;
                auto remove = [&](Vertex x) {
                    removed[x] = true;
                    for (Vertex y : p.neighbors(x)) {
                        if (removed[y]) continue;
                        --deg[y];
                        bucket[deg[y]].push_back(y);
                        low = std::min(low, deg[y]);
                    }
                };

                for (std::size_t left = n; left > 0;) {
                    // Find a live vertex of minimum degree.
                    Vertex v = n;
                    while (v == n) {
                        auto& b = bucket[low];
                        while (!b.empty() && (removed[b.back()] || deg[b.back()] != low)) b.pop_back();
                        if (b.empty()) { ++low; continue; }
                        v = b.back();
                        b.pop_back();
                    }

                    chosen.push_back(v);
                    // Remove v's live neighbors first, then v (v's own removal updates nobody
                    // live except those neighbors, which are already gone).
                    for (Vertex u : p.neighbors(v))
                        if (!removed[u]) { remove(u); --left; }
                    remove(v);
                    --left;
                }

                const double factor = std::max(1.0, (double(max_deg) + 2.0) / 3.0);
                return {std::move(chosen),
                        Guarantee::ratio(factor, "(" + std::to_string(max_deg) + "+2)/3"),
                        double(n - maximal_matching_size(p))};
            }

        private:
            /// @return The size of a maximal matching, found greedily over the edge list.
            static std::size_t maximal_matching_size(const IndependentSet& p) {
                std::vector<bool> matched(p.num_vertices(), false);
                std::size_t size = 0;
                for (const auto& [u, v] : p.edges())
                    if (!matched[u] && !matched[v]) { matched[u] = matched[v] = true; ++size; }
                return size;
            }
        };

    } // namespace independent_set
} // namespace approximo
