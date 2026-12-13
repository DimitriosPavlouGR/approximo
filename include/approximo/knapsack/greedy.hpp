#pragma once

#include <approximo/knapsack/problem.hpp>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace knapsack {

        /**
         * @brief Modified greedy for 0-1 knapsack. 2-approximation.
         *
         * Sorts the items by density v_i / w_i (most valuable per unit of weight first)
         * and packs each one that still fits. Returns the better of that packing and the
         * single most valuable item that fits on its own.
         *
         * Why the best single item is needed: density greedy alone can be arbitrarily bad.
         * With capacity C, item A (value 2, weight 1) and item B (value C, weight C), it packs
         * A first and then B no longer fits, giving 2 against OPT = C.
         *
         * Why the result is at least OPT / 2: let k be the first item, in density order,
         * that does not fit after the items before it (the critical item). The items
         * before k, plus k itself, are worth at least the fractional optimum, so at least
         * OPT. Greedy is worth at least the items before k, and the best single item is
         * worth at least k, so the better of the two is at least OPT / 2.
         *
         * Upper bound (Dantzig 1957): the fractional knapsack optimum, i.e. the items before
         * k plus the fraction of k that fills the remaining capacity. It is the LP
         * relaxation's optimum, so OPT <= bound. If every item fits, there is no critical
         * item and the bound equals the solution's value: it is proven optimal.
         *
         * Items with value 0 are never packed; items heavier than the capacity never fit.
         * Runs in O(n log n) time.
         */
        struct Greedy {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "knapsack::greedy";

            /**
             * @brief Runs modified greedy on an instance.
             * @param p The instance.
             * @return The packed items (in the order they were packed), the guarantee
             *         ratio(2), and Dantzig's upper bound on OPT.
             */
            Output<KnapsackSolution> run(const Knapsack& p) const {
                const double cap = p.capacity();

                // Candidates: items worth something that fit on their own.
                std::vector<std::size_t> order;
                for (std::size_t i = 0; i < p.num_items(); ++i)
                    if (p.value(i) > 0.0 && p.weight(i) <= cap) order.push_back(i);

                // Density order without dividing: a before b iff v_a / w_a > v_b / w_b.
                // Weight-0 items come first. Stable, so ties keep index order.
                std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                    return p.value(a) * p.weight(b) > p.value(b) * p.weight(a);
                });

                KnapsackSolution packed;
                double used = 0.0, packed_value = 0.0;
                double bound = 0.0;
                bool critical_found = false;
                for (std::size_t i : order) {
                    if (used + p.weight(i) <= cap) {
                        packed.push_back(i);
                        used += p.weight(i);
                        packed_value += p.value(i);
                    } else if (!critical_found) {
                        // Critical item: the fractional optimum takes the prefix so far
                        // plus the fraction of i that fills the rest (w_i > 0 here).
                        critical_found = true;
                        bound = packed_value + (cap - used) / p.weight(i) * p.value(i);
                    }
                    // After the critical item, keep packing smaller items that still fit:
                    // this can only improve the solution.
                }
                if (!critical_found) bound = packed_value;   // everything fit: optimal

                // Best single item that fits.
                std::size_t best = order.size();
                for (std::size_t k = 0; k < order.size(); ++k)
                    if (best == order.size() || p.value(order[k]) > p.value(order[best])) best = k;

                if (best < order.size() && p.value(order[best]) > packed_value)
                    packed = {order[best]};

                return {std::move(packed), Guarantee::ratio(2.0), bound};
            }
        };

    } // namespace knapsack
} // namespace approximo
