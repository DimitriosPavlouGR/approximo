#pragma once

#include <approximo/set_cover/problem.hpp>

#include <Highs.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace set_cover {

        /**
         * @brief Deterministic LP rounding (Hochbaum 1982). f-approximation.
         *
         * f is the frequency of the instance: the largest number of sets any single
         * element belongs to. (For vertex cover, seen as set cover, f = 2.)
         *
         * Solves the LP relaxation
         * @code
         *     min  sum_S w_S x_S
         *     s.t. sum_{S ∋ e} x_S >= 1    for every element e
         *          x_S >= 0
         * @endcode
         * with HiGHS, and takes every set with x_S >= 1/f. Each element lies in at most f
         * sets whose x sum to >= 1, so one of them has x_S >= 1/f: the result is a cover,
         * and its cost is <= sum_S w_S (f x_S) = f * LP <= f * OPT.
         *
         * Lower bound: the LP row duals y_e give OPT >= LP = sum_e y_e when y is dual
         * feasible (y >= 0 and sum_{e in S} y_e <= w_S for every set). The solver's output
         * is only feasible up to a tolerance, so y is first scaled down until it is exactly
         * feasible, which keeps the bound rigorous.
         *
         * Requires HiGHS (linked through the approximo CMake target).
         */
        struct LPRounding {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "set_cover::lp_rounding";

            /**
             * @brief Runs LP rounding on an instance.
             * @param p The instance.
             * @return The chosen sets in increasing index order, the guarantee ratio(f, "f"),
             *         and the LP lower bound on OPT.
             * @throws std::invalid_argument if some element is in no set (no cover exists).
             * @throws std::runtime_error if HiGHS fails to solve the LP to optimality.
             */
            Output<SetCoverSolution> run(const SetCover& p) const {
                const std::size_t n = p.universe_size();
                const std::size_t m = p.num_sets();

                // f = maximum element frequency; also detect uncoverable elements.
                std::vector<std::size_t> freq(n, 0);
                for (std::size_t i = 0; i < m; ++i)
                    for (Element e : p.set(i)) ++freq[e];
                std::size_t f = 0;
                for (std::size_t c : freq) {
                    if (c == 0)
                        throw std::invalid_argument("set_cover: some element is in no set, no cover exists");
                    f = std::max(f, c);
                }

                const Guarantee guarantee = Guarantee::ratio(double(std::max<std::size_t>(f, 1)), "f");
                if (n == 0) return {{}, guarantee, 0.0};

                const auto [x, y] = solve_lp(p);

                // Round: take every set with x_S >= 1/f (small slack for solver tolerance).
                const double threshold = 1.0 / double(f) - 1e-9;
                SetCoverSolution chosen;
                std::vector<bool> covered(n, false);
                for (std::size_t i = 0; i < m; ++i) {
                    if (x[i] >= threshold) {
                        chosen.push_back(i);
                        for (Element e : p.set(i)) covered[e] = true;
                    }
                }

                // Safety net against numerical error: cover anything still uncovered with
                // its highest-x set. With an exact LP solution this never triggers.
                for (Element e = 0; e < n; ++e) {
                    if (covered[e]) continue;
                    std::size_t best = m;
                    for (std::size_t i = 0; i < m; ++i)
                        if (std::binary_search(p.set(i).begin(), p.set(i).end(), e) &&
                            (best == m || x[i] > x[best]))
                            best = i;
                    chosen.push_back(best);
                    for (Element u : p.set(best)) covered[u] = true;
                }

                return {std::move(chosen), guarantee, dual_bound(p, y)};
            }

        private:
            /// Optimal primal and dual solutions of the LP relaxation.
            struct LPSolution {
                std::vector<double> x;  ///< Primal: one value per set.
                std::vector<double> y;  ///< Dual:   one value per element.
            };

            /**
             * @brief Builds the LP relaxation of an instance and solves it with HiGHS.
             *
             * Columns are sets (cost w_S, bounds [0, inf)), rows are elements (bounds
             * [1, inf)), and the matrix is stored column-wise: column S holds the elements
             * of S.
             *
             * @param p The instance; it must have at least one element.
             * @return The optimal primal values x (size num_sets()) and row duals y
             *         (size universe_size()).
             * @throws std::runtime_error if HiGHS rejects the model or does not reach optimality.
             */
            static LPSolution solve_lp(const SetCover& p) {
                const std::size_t n = p.universe_size();
                const std::size_t m = p.num_sets();
                const double inf = kHighsInf;

                HighsLp lp;
                lp.num_col_ = static_cast<HighsInt>(m);
                lp.num_row_ = static_cast<HighsInt>(n);
                lp.sense_   = ObjSense::kMinimize;
                lp.col_cost_.resize(m);
                lp.col_lower_.assign(m, 0.0);
                lp.col_upper_.assign(m, inf);
                lp.row_lower_.assign(n, 1.0);
                lp.row_upper_.assign(n, inf);

                // Column-wise matrix: column i holds the elements of set i (already sorted).
                auto& a = lp.a_matrix_;
                a.format_ = MatrixFormat::kColwise;
                a.num_col_ = lp.num_col_;
                a.num_row_ = lp.num_row_;
                a.start_.assign(1, 0);
                for (std::size_t i = 0; i < m; ++i) {
                    lp.col_cost_[i] = p.weight(i);
                    for (Element e : p.set(i)) {
                        a.index_.push_back(static_cast<HighsInt>(e));
                        a.value_.push_back(1.0);
                    }
                    a.start_.push_back(static_cast<HighsInt>(a.index_.size()));
                }

                Highs highs;
                highs.setOptionValue("output_flag", false);
                if (highs.passModel(std::move(lp)) == HighsStatus::kError)
                    throw std::runtime_error("set_cover::lp_rounding: HiGHS rejected the LP");
                if (highs.run() == HighsStatus::kError ||
                    highs.getModelStatus() != HighsModelStatus::kOptimal)
                    throw std::runtime_error("set_cover::lp_rounding: HiGHS did not solve the LP to optimality, status: " +
                                             highs.modelStatusToString(highs.getModelStatus()));

                const HighsSolution& sol = highs.getSolution();
                LPSolution out{sol.col_value, sol.row_dual};
                out.x.resize(m, 0.0);
                out.y.resize(n, 0.0);
                return out;
            }

            /**
             * @brief Turns approximate LP duals into a rigorous lower bound on OPT.
             *
             * Clamps y to >= 0, zeroes the elements of zero-weight sets (whose constraint
             * forces y_e = 0), then divides by alpha >= 1, the smallest factor making every
             * constraint sum_{e in S} y_e <= w_S hold exactly. The result is a feasible dual
             * solution, so by weak duality its value is <= LP <= OPT.
             *
             * @param p The instance.
             * @param y Approximate dual values, one per element (taken by value and modified).
             * @return sum_e y_e / alpha, a lower bound on OPT.
             */
            static double dual_bound(const SetCover& p, std::vector<double> y) {
                for (double& v : y) v = std::max(v, 0.0);

                // Zero-weight sets force y_e = 0 for their elements.
                for (std::size_t i = 0; i < p.num_sets(); ++i)
                    if (p.weight(i) == 0.0)
                        for (Element e : p.set(i)) y[e] = 0.0;

                double alpha = 1.0;
                for (std::size_t i = 0; i < p.num_sets(); ++i) {
                    if (p.weight(i) == 0.0) continue;
                    double load = 0.0;
                    for (Element e : p.set(i)) load += y[e];
                    alpha = std::max(alpha, load / p.weight(i));
                }

                double total = 0.0;
                for (double v : y) total += v;
                return total / alpha;
            }
        };

    } // namespace set_cover
} // namespace approximo
