#pragma once

#include <approximo/core/opt_problem.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace approximo {

    namespace vertex_cover {

        /// A vertex of the graph, identified by its index in [0, num_vertices).
        using Vertex = std::size_t;

        /// An undirected edge {u, v}.
        using Edge = std::pair<Vertex, Vertex>;

        /// A solution: the chosen vertices.
        using VertexCoverSolution = std::vector<Vertex>;

        // Defined in matching.hpp; it must be included to call VertexCover::solve() without arguments.
        struct Matching;

        /**
         * @brief The (weighted) vertex cover problem.
         *
         * Given an undirected graph G = (V, E) with V = {0, ..., n-1} and a weight
         * w_v >= 0 per vertex, choose a set of vertices S such that every edge has at
         * least one endpoint in S, minimizing the total weight of S. Cardinality vertex
         * cover is the case w_v = 1.
         *
         * Algorithms: Matching (matching.hpp, the default; a 2-approximation only for
         * equal weights) and LPRounding (lp_rounding.hpp, a 2-approximation for any weights).
         * Include <approximo/vertex_cover/vertex_cover.hpp> to get the problem and all of them.
         */
        class VertexCover : public MinProblem<VertexCover, VertexCoverSolution> {
            private:
                std::size_t n_;
                std::vector<Edge> edges_;
                std::vector<double> weights_;

            public:
                /// Algorithm used by solve() without arguments (needs matching.hpp included).
                using default_algorithm = Matching;

                /**
                 * @brief Unweighted instance: every vertex has weight 1.
                 * @param num_vertices Number of vertices n; vertices are 0, ..., n-1.
                 * @param edges        The edges, in any order, duplicates allowed.
                 * @throws std::invalid_argument if an edge has an endpoint >= num_vertices,
                 *         or is a self-loop (u, u).
                 */
                VertexCover(std::size_t num_vertices, std::vector<Edge> edges)
                    : VertexCover(num_vertices, std::move(edges), {}) {}

                /**
                 * @brief Weighted instance.
                 *
                 * Each edge is stored as (min, max) and the edge list is sorted with
                 * duplicates removed, so edge(i) may differ from the input: (2, 1) and
                 * (1, 2) are the same edge.
                 *
                 * @param num_vertices Number of vertices n; vertices are 0, ..., n-1.
                 * @param edges        The edges, in any order, duplicates allowed.
                 * @param weights      One weight >= 0 per vertex, or empty for all weights 1.
                 * @throws std::invalid_argument if the number of weights differs from the
                 *         number of vertices, a weight is negative or NaN, or an edge has an
                 *         endpoint >= num_vertices or is a self-loop (u, u).
                 */
                VertexCover(std::size_t num_vertices,
                            std::vector<Edge> edges,
                            std::vector<double> weights)
                    : n_(num_vertices), edges_(std::move(edges)), weights_(std::move(weights))
                {
                    if (weights_.empty()) weights_.assign(n_, 1.0);
                    if (weights_.size() != n_)
                        throw std::invalid_argument("vertex_cover: one weight per vertex required");
                    for (double w : weights_)
                        if (!(w >= 0.0)) // also rejects NaN
                            throw std::invalid_argument("vertex_cover: weights must be non-negative");

                    for (auto& [u, v] : edges_) {
                        if (u >= n_ || v >= n_)
                            throw std::invalid_argument("vertex_cover: edge endpoint outside the graph");
                        if (u == v)
                            throw std::invalid_argument("vertex_cover: self-loops are not allowed");
                        if (u > v) std::swap(u, v);
                    }
                    std::sort(edges_.begin(), edges_.end());
                    edges_.erase(std::unique(edges_.begin(), edges_.end()), edges_.end());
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
                 * @brief The weight of vertex v.
                 * @param v Vertex, < num_vertices() (not checked).
                 * @return The weight w_v >= 0.
                 */
                double weight(Vertex v) const { return weights_[v]; }

                /// @return true if all vertices have the same weight (cardinality vertex cover, scaled).
                bool has_uniform_weights() const {
                    return std::adjacent_find(weights_.begin(), weights_.end(),
                                              std::not_equal_to<>{}) == weights_.end();
                }

                /**
                 * @brief Objective value: total weight of the chosen vertices.
                 *
                 * A vertex listed twice is counted twice.
                 *
                 * @param sol The chosen vertices, each < num_vertices() (not checked).
                 * @return The sum of their weights.
                 */
                double evaluate(const VertexCoverSolution& sol) const {
                    double total = 0.0;
                    for (Vertex v : sol) total += weights_[v];
                    return total;
                }

                /**
                 * @brief Checks that every edge has an endpoint among the chosen vertices.
                 * @param sol The chosen vertices.
                 * @return true if every edge is covered; false otherwise, or if a vertex
                 *         is >= num_vertices().
                 */
                bool is_feasible(const VertexCoverSolution& sol) const {
                    std::vector<bool> in(n_, false);
                    for (Vertex v : sol) {
                        if (v >= n_) return false;
                        in[v] = true;
                    }
                    for (const auto& [u, v] : edges_)
                        if (!in[u] && !in[v]) return false;
                    return true;
                }
        };

    } // namespace vertex_cover
} // namespace approximo
