#pragma once

#include <approximo/core/opt_problem.hpp>

#include <algorithm>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace approximo {

    namespace independent_set {

        /// A vertex of the graph, identified by its index in [0, num_vertices).
        using Vertex = std::size_t;

        /// An undirected edge {u, v}.
        using Edge = std::pair<Vertex, Vertex>;

        /// A solution: the chosen vertices.
        using IndependentSetSolution = std::vector<Vertex>;

        // Defined in greedy.hpp; it must be included to call IndependentSet::solve() without arguments.
        struct Greedy;

        /**
         * @brief The maximum independent set problem.
         *
         * Given an undirected graph G = (V, E) with V = {0, ..., n-1}, choose a set of
         * vertices S with no edge between any two of them, maximizing |S|.
         *
         * Algorithms: Greedy (greedy.hpp, the default).
         * Include <approximo/independent_set/independent_set.hpp> to get the problem and all of them.
         */
        class IndependentSet : public MaxProblem<IndependentSet, IndependentSetSolution> {
            private:
                std::size_t n_;
                std::vector<Edge> edges_;
                std::vector<std::size_t> start_;   // adjacency in CSR form: neighbors of v are
                std::vector<Vertex> adj_;          // adj_[start_[v] .. start_[v+1]), sorted

            public:
                /// Algorithm used by solve() without arguments (needs greedy.hpp included).
                using default_algorithm = Greedy;

                /**
                 * @brief Builds an instance.
                 *
                 * Each edge is stored as (min, max) and the edge list is sorted with
                 * duplicates removed, so edge(i) may differ from the input: (2, 1) and
                 * (1, 2) are the same edge.
                 *
                 * @param num_vertices Number of vertices n; vertices are 0, ..., n-1.
                 * @param edges        The edges, in any order, duplicates allowed.
                 * @throws std::invalid_argument if an edge has an endpoint >= num_vertices,
                 *         or is a self-loop (u, u).
                 */
                IndependentSet(std::size_t num_vertices, std::vector<Edge> edges)
                    : n_(num_vertices), edges_(std::move(edges))
                {
                    for (auto& [u, v] : edges_) {
                        if (u >= n_ || v >= n_)
                            throw std::invalid_argument("independent_set: edge endpoint outside the graph");
                        if (u == v)
                            throw std::invalid_argument("independent_set: self-loops are not allowed");
                        if (u > v) std::swap(u, v);
                    }
                    std::sort(edges_.begin(), edges_.end());
                    edges_.erase(std::unique(edges_.begin(), edges_.end()), edges_.end());

                    // Build sorted adjacency lists (counting sort over the sorted edges).
                    start_.assign(n_ + 1, 0);
                    for (const auto& [u, v] : edges_) { ++start_[u + 1]; ++start_[v + 1]; }
                    for (std::size_t v = 0; v < n_; ++v) start_[v + 1] += start_[v];
                    adj_.resize(2 * edges_.size());
                    std::vector<std::size_t> next(start_.begin(), start_.end() - 1);
                    for (const auto& [u, v] : edges_) { adj_[next[u]++] = v; adj_[next[v]++] = u; }
                    for (std::size_t v = 0; v < n_; ++v)
                        std::sort(adj_.begin() + start_[v], adj_.begin() + start_[v + 1]);
                }

                /// @return The number of vertices n.
                std::size_t num_vertices() const { return n_; }

                /// @return The number of distinct edges m.
                std::size_t num_edges() const { return edges_.size(); }

                /**
                 * @brief Edge i, as (u, v) with u < v.
                 * @param i Edge index, < num_edges() (not checked).
                 * @return The endpoints of edge i.
                 */
                const Edge& edge(std::size_t i) const { return edges_[i]; }

                /// @return All edges, each as (u, v) with u < v, sorted and without duplicates.
                const std::vector<Edge>& edges() const { return edges_; }

                /**
                 * @brief The neighbors of vertex v, sorted.
                 * @param v Vertex, < num_vertices() (not checked).
                 * @return The vertices adjacent to v.
                 */
                std::span<const Vertex> neighbors(Vertex v) const {
                    return {adj_.data() + start_[v], start_[v + 1] - start_[v]};
                }

                /**
                 * @brief The degree of vertex v.
                 * @param v Vertex, < num_vertices() (not checked).
                 * @return The number of neighbors of v.
                 */
                std::size_t degree(Vertex v) const { return start_[v + 1] - start_[v]; }

                /// @return The maximum degree Δ (0 for a graph without edges).
                std::size_t max_degree() const {
                    std::size_t d = 0;
                    for (Vertex v = 0; v < n_; ++v) d = std::max(d, degree(v));
                    return d;
                }

                /**
                 * @brief Objective value: the number of chosen vertices.
                 * @param sol The chosen vertices.
                 * @return sol.size().
                 */
                double evaluate(const IndependentSetSolution& sol) const {
                    return static_cast<double>(sol.size());
                }

                /**
                 * @brief Checks that no two chosen vertices are adjacent.
                 * @param sol The chosen vertices.
                 * @return true if the vertices are distinct, in range and pairwise
                 *         non-adjacent; false otherwise. (A vertex listed twice is rejected,
                 *         since evaluate() would count it twice.)
                 */
                bool is_feasible(const IndependentSetSolution& sol) const {
                    std::vector<bool> in(n_, false);
                    for (Vertex v : sol) {
                        if (v >= n_ || in[v]) return false;
                        in[v] = true;
                    }
                    for (const auto& [u, v] : edges_)
                        if (in[u] && in[v]) return false;
                    return true;
                }
        };

    } // namespace independent_set
} // namespace approximo
