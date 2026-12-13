#pragma once

#include <approximo/core/opt_problem.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace approximo {

    namespace set_cover {

        /// An element of the universe, identified by its index in [0, universe_size).
        using Element = std::size_t;

        /// A solution: the indices of the chosen sets.
        using SetCoverSolution = std::vector<std::size_t>;

        // Defined in greedy.hpp; it must be included to call SetCover::solve() without arguments.
        struct Greedy;

        /**
         * @brief The (weighted) set cover problem.
         *
         * Given a universe U = {0, ..., n-1} and a family of subsets S_0, ..., S_{m-1} of U,
         * each with a weight w_i >= 0, choose sets whose union is U, minimizing the total
         * weight of the chosen sets. Unweighted set cover is the case w_i = 1.
         *
         * Algorithms: Greedy (greedy.hpp, the default) and LPRounding (lp_rounding.hpp).
         * Include <approximo/set_cover/set_cover.hpp> to get the problem and all of them.
         */
        class SetCover : public MinProblem<SetCover, SetCoverSolution> {
            private:
                std::size_t n_;
                std::vector<std::vector<Element>> sets_;
                std::vector<double> weights_;
            
            public:
                /// Algorithm used by solve() without arguments (needs greedy.hpp included).
                using default_algorithm = Greedy;

                /**
                 * @brief Unweighted instance: every set has weight 1.
                 * @param universe_size Number of elements n; elements are 0, ..., n-1.
                 * @param sets          The sets, each a list of elements (any order, duplicates allowed).
                 * @throws std::invalid_argument if a set contains an element >= universe_size.
                 */
                SetCover(std::size_t universe_size, std::vector<std::vector<Element>> sets)
                    : SetCover(universe_size, std::move(sets), {}) {}

                /**
                 * @brief Weighted instance.
                 *
                 * Each set is sorted and its duplicates are removed, so set(i) may differ
                 * from the input. An instance is accepted even if some element is in no set;
                 * the algorithms then throw when solving it.
                 *
                 * @param universe_size Number of elements n; elements are 0, ..., n-1.
                 * @param sets          The sets, each a list of elements (any order, duplicates allowed).
                 * @param weights       One weight >= 0 per set, or empty for all weights 1.
                 * @throws std::invalid_argument if the number of weights differs from the number
                 *         of sets, a weight is negative or NaN, or a set contains an element
                 *         >= universe_size.
                 */
                SetCover(std::size_t universe_size, 
                         std::vector<std::vector<Element>> sets,
                         std::vector<double> weights)
                    : n_(universe_size), sets_(std::move(sets)), weights_(std::move(weights)) 
                {
                    if (weights_.empty()) weights_.assign(sets_.size(), 1.0);
                    if (weights_.size() != sets_.size())
                        throw std::invalid_argument("set_cover: one weight per set required");

                    for (std::size_t i = 0; i < sets_.size(); ++i) {
                        if (!(weights_[i] >= 0.0)) // also rejects NaN
                            throw std::invalid_argument("set_cover: weights must be non-negative");
                    
                        auto& s = sets_[i];
                        std::sort(s.begin(), s.end());
                        s.erase(std::unique(s.begin(), s.end()), s.end());
                        if (!s.empty() && s.back() >= n_)
                            throw std::invalid_argument("set_cover: element outside the universe");
                    }
                }

                /// @return The number of elements n in the universe.
                std::size_t universe_size() const {return n_; }

                /// @return The number of sets m.
                std::size_t num_sets() const {return sets_.size(); }

                /**
                 * @brief The elements of set i, sorted and without duplicates.
                 * @param i Set index, < num_sets() (not checked).
                 * @return The elements of set i.
                 */
                const std::vector<Element>& set(std::size_t i) const { return sets_[i]; }

                /**
                 * @brief The weight of set i.
                 * @param i Set index, < num_sets() (not checked).
                 * @return The weight w_i >= 0.
                 */
                double weight(std::size_t i) const { return weights_[i]; }

                /**
                 * @brief Objective value: total weight of the chosen sets.
                 *
                 * A set listed twice is counted twice.
                 *
                 * @param sol Indices of the chosen sets, each < num_sets() (not checked).
                 * @return The sum of their weights.
                 */
                double evaluate(const SetCoverSolution& sol) const {
                    double total = 0.0;
                    for (std::size_t i : sol)
                        total += weights_[i];
                    return total;
                }

                /**
                 * @brief Checks that the chosen sets cover every element.
                 * @param sol Indices of the chosen sets.
                 * @return true if every element of the universe is in some chosen set;
                 *         false otherwise, or if an index is >= num_sets().
                 */
                bool is_feasible(const SetCoverSolution& sol) const {
                    std::vector<bool> covered(n_, false);
                    std::size_t count = 0;
                    for (std::size_t i : sol) {
                        if (i >= sets_.size()) return false;
                        for (Element e : sets_[i])
                            if (!covered[e]) { covered[e] = true; ++count; }
                    }
                    return count == n_;
                }
            };

    } // namespace set_cover
} // namespace approximo
