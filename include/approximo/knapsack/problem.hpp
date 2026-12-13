#pragma once

#include <approximo/core/opt_problem.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace approximo {

    namespace knapsack {

        /// An item that can be packed.
        struct Item {
            double value  = 0.0;   ///< What the item is worth, >= 0.
            double weight = 0.0;   ///< How much capacity it uses, >= 0.
        };

        /// A solution: the indices of the packed items.
        using KnapsackSolution = std::vector<std::size_t>;

        // Defined in greedy.hpp; it must be included to call Knapsack::solve() without arguments.
        struct Greedy;

        /**
         * @brief The 0-1 knapsack problem.
         *
         * Given items with values v_i >= 0 and weights w_i >= 0 and a capacity C >= 0,
         * choose a subset of the items, each at most once, whose total weight is at most C,
         * maximizing their total value.
         *
         * Algorithms: Greedy (greedy.hpp, the default).
         * Include <approximo/knapsack/knapsack.hpp> to get the problem and all of them.
         */
        class Knapsack : public MaxProblem<Knapsack, KnapsackSolution> {
            private:
                double capacity_;
                std::vector<Item> items_;

            public:
                /// Algorithm used by solve() without arguments (needs greedy.hpp included).
                using default_algorithm = Greedy;

                /**
                 * @brief Builds an instance.
                 * @param capacity The capacity C, finite and >= 0.
                 * @param items    The items; values and weights finite and >= 0.
                 * @throws std::invalid_argument if the capacity, a value or a weight is
                 *         negative, infinite or NaN.
                 */
                Knapsack(double capacity, std::vector<Item> items)
                    : capacity_(capacity), items_(std::move(items))
                {
                    auto valid = [](double x) { return std::isfinite(x) && x >= 0.0; };
                    if (!valid(capacity_))
                        throw std::invalid_argument("knapsack: capacity must be finite and non-negative");
                    for (const Item& it : items_)
                        if (!valid(it.value) || !valid(it.weight))
                            throw std::invalid_argument("knapsack: values and weights must be finite and non-negative");
                }

                /// @return The capacity C.
                double capacity() const { return capacity_; }

                /// @return The number of items.
                std::size_t num_items() const { return items_.size(); }

                /**
                 * @brief Item i.
                 * @param i Item index, < num_items() (not checked).
                 * @return The item's value and weight.
                 */
                const Item& item(std::size_t i) const { return items_[i]; }

                /**
                 * @brief The value of item i.
                 * @param i Item index, < num_items() (not checked).
                 * @return v_i.
                 */
                double value(std::size_t i) const { return items_[i].value; }

                /**
                 * @brief The weight of item i.
                 * @param i Item index, < num_items() (not checked).
                 * @return w_i.
                 */
                double weight(std::size_t i) const { return items_[i].weight; }

                /**
                 * @brief Objective value: total value of the packed items.
                 * @param sol Indices of the packed items, each < num_items() (not checked).
                 * @return The sum of their values.
                 */
                double evaluate(const KnapsackSolution& sol) const {
                    double total = 0.0;
                    for (std::size_t i : sol)
                        total += items_[i].value;
                    return total;
                }

                /**
                 * @brief Checks that the packed items fit and none is packed twice.
                 *
                 * Weights are added in the order the items are listed.
                 *
                 * @param sol Indices of the packed items.
                 * @return true if every index is valid, no item appears twice and the total
                 *         weight is at most the capacity; false otherwise.
                 */
                bool is_feasible(const KnapsackSolution& sol) const {
                    std::vector<bool> used(items_.size(), false);
                    double total = 0.0;
                    for (std::size_t i : sol) {
                        if (i >= items_.size() || used[i]) return false;
                        used[i] = true;
                        total += items_[i].weight;
                    }
                    return total <= capacity_;
                }
        };

    } // namespace knapsack
} // namespace approximo
