#pragma once

#include <approximo/vertex_cover/problem.hpp>

#include <Highs.h>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace vertex_cover {

        /**
         * @brief LP rounding (Hochbaum 1982). 2-approximation for any weights.
         *
         * Solves the LP relaxation
         * @code
         *     min  sum_v w_v x_v
         *     s.t. x_u + x_v >= 1    for every edge (u, v)
         *          x_v >= 0
         * @endcode
         * with HiGHS, and takes every vertex with x_v >= 1/2.
         *
         * Feasible: for every edge x_u + x_v >= 1, so x_u >= 1/2 or x_v >= 1/2.
         * Cost: every chosen vertex has 2 x_v >= 1, so the cost is
         * <= sum_v w_v (2 x_v) = 2 * LP <= 2 * OPT.
         *
         * Lower bound: the LP row duals y_e give OPT >= LP = sum_e y_e when y is dual
         * feasible (y >= 0 and sum_{e ∋ v} y_e <= w_v for every vertex). The solver's
         * output is only feasible up to a tolerance, so y is first scaled down until it is
         * exactly feasible, which keeps the bound rigorous.
         *
         * This is set_cover::LPRounding on vertex cover seen as set cover, where f = 2.
         *
         * Requires HiGHS (linked through the approximo CMake target).
         */
        struct LPRounding {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "vertex_cover::lp_rounding";

            /**
             * @brief Runs LP rounding on an instance.
             * @param p The instance.
             * @return The chosen vertices in increasing order, the guarantee ratio(2), and
             *         the LP lower bound on OPT.
             * @throws std::runtime_error if HiGHS fails to solve the LP to optimality.
             */
            Output<VertexCoverSolution> run(const VertexCover& p) const {
                const Guarantee guarantee = Guarantee::ratio(2.0);
                if (p.num_edges() == 0) return {{}, guarantee, 0.0};

                const auto [x, y] = solve_lp(p);

                // Round: take every vertex with x_v >= 1/2 (small slack for solver tolerance).
                std::vector<bool> chosen(p.num_vertices(), false);
                for (Vertex v = 0; v < p.num_vertices(); ++v)
                    chosen[v] = x[v] >= 0.5 - 1e-9;

                // Safety net against numerical error: cover any edge still uncovered with
                // its higher-x endpoint. With an exact LP solution this never triggers.
                for (const auto& [u, v] : p.edges())
                    if (!chosen[u] && !chosen[v]) chosen[x[u] >= x[v] ? u : v] = true;

                VertexCoverSolution cover;
                for (Vertex v = 0; v < p.num_vertices(); ++v)
                    if (chosen[v]) cover.push_back(v);

                return {std::move(cover), guarantee, dual_bound(p, y)};
            }

        private:
            /// Optimal primal and dual solutions of the LP relaxation.
            struct LPSolution {
                std::vector<double> x;  ///< Primal: one value per vertex.
                std::vector<double> y;  ///< Dual:   one value per edge.
            };

            /**
             * @brief Builds the LP relaxation of an instance and solves it with HiGHS.
             *
             * Columns are vertices (cost w_v, bounds [0, inf)), rows are edges (bounds
             * [1, inf)), and the matrix is stored column-wise: column v holds the edges at v.
             *
             * @param p The instance; it must have at least one edge.
             * @return The optimal primal values x (size num_vertices()) and row duals y
             *         (size num_edges()).
             * @throws std::runtime_error if HiGHS rejects the model or does not reach optimality.
             */
            static LPSolution solve_lp(const VertexCover& p) {
                const std::size_t n = p.num_vertices();
                const std::size_t m = p.num_edges();
                const double inf = kHighsInf;

                HighsLp lp;
                lp.num_col_ = static_cast<HighsInt>(n);
                lp.num_row_ = static_cast<HighsInt>(m);
                lp.sense_   = ObjSense::kMinimize;
                lp.col_cost_.resize(n);
                for (Vertex v = 0; v < n; ++v) lp.col_cost_[v] = p.weight(v);
                lp.col_lower_.assign(n, 0.0);
                lp.col_upper_.assign(n, inf);
                lp.row_lower_.assign(m, 1.0);
                lp.row_upper_.assign(m, inf);

                // Column-wise matrix: column v holds the edges incident to v (counting sort).
                auto& a = lp.a_matrix_;
                a.format_  = MatrixFormat::kColwise;
                a.num_col_ = lp.num_col_;
                a.num_row_ = lp.num_row_;
                a.start_.assign(n + 1, 0);
                for (const auto& [u, v] : p.edges()) { ++a.start_[u + 1]; ++a.start_[v + 1]; }
                for (std::size_t v = 0; v < n; ++v) a.start_[v + 1] += a.start_[v];
                a.index_.resize(2 * m);
                a.value_.assign(2 * m, 1.0);
                std::vector<HighsInt> next(a.start_.begin(), a.start_.end() - 1);
                for (std::size_t e = 0; e < m; ++e) {
                    const auto [u, v] = p.edge(e);
                    a.index_[next[u]++] = static_cast<HighsInt>(e);
                    a.index_[next[v]++] = static_cast<HighsInt>(e);
                }

                Highs highs;
                highs.setOptionValue("output_flag", false);
                if (highs.passModel(std::move(lp)) == HighsStatus::kError)
                    throw std::runtime_error("vertex_cover::lp_rounding: HiGHS rejected the LP");
                if (highs.run() == HighsStatus::kError ||
                    highs.getModelStatus() != HighsModelStatus::kOptimal)
                    throw std::runtime_error("vertex_cover::lp_rounding: HiGHS did not solve the LP to optimality, status: " +
                                             highs.modelStatusToString(highs.getModelStatus()));

                const HighsSolution& sol = highs.getSolution();
                LPSolution out{sol.col_value, sol.row_dual};
                out.x.resize(n, 0.0);
                out.y.resize(m, 0.0);
                return out;
            }

            /**
             * @brief Turns approximate LP duals into a rigorous lower bound on OPT.
             *
             * Clamps y to >= 0, zeroes the edges of zero-weight vertices (whose constraint
             * forces y_e = 0), then divides by alpha >= 1, the smallest factor making every
             * constraint sum_{e ∋ v} y_e <= w_v hold exactly. The result is a feasible dual
             * solution, so by weak duality its value is <= LP <= OPT.
             *
             * @param p The instance.
             * @param y Approximate dual values, one per edge (taken by value and modified).
             * @return sum_e y_e / alpha, a lower bound on OPT.
             */
            static double dual_bound(const VertexCover& p, std::vector<double> y) {
                const std::size_t m = p.num_edges();
                for (std::size_t e = 0; e < m; ++e) {
                    const auto [u, v] = p.edge(e);
                    y[e] = (p.weight(u) == 0.0 || p.weight(v) == 0.0) ? 0.0 : std::max(y[e], 0.0);
                }

                std::vector<double> load(p.num_vertices(), 0.0);
                for (std::size_t e = 0; e < m; ++e) {
                    load[p.edge(e).first]  += y[e];
                    load[p.edge(e).second] += y[e];
                }
                double alpha = 1.0;
                for (Vertex v = 0; v < p.num_vertices(); ++v)
                    if (p.weight(v) > 0.0) alpha = std::max(alpha, load[v] / p.weight(v));

                double total = 0.0;
                for (double ye : y) total += ye;
                return total / alpha;
            }
        };

    } // namespace vertex_cover
} // namespace approximo
