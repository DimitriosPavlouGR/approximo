#pragma once

#include <approximo/set_cover/problem.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace approximo {

    namespace set_cover {

        /**
         * @brief Greedy set cover (Chvatal 1979). H(d)-approximation.
         *
         * Repeatedly picks the set with the lowest cost per newly covered element,
         * w_S / |S \ covered|, until everything is covered. The result costs at most
         * H(d) * OPT, where d is the size of the largest set and
         * H(d) = 1 + 1/2 + ... + 1/d <= 1 + ln d.
         *
         * Lower bound via dual fitting: each element e is charged price(e), the cost per
         * element of the set that covered it, so the prices sum to the total cost. Scaling
         * the prices down by alpha = max_S (sum_{e in S} price(e)) / w_S makes them a
         * feasible solution of the dual LP, so OPT >= cost / alpha. alpha <= H(d), and is
         * usually much smaller, so the bound certifies a better ratio than H(d).
         *
         * Runs in O(N log m) time, where N is the total size of all sets.
         */
        struct Greedy {
            /// Name reported in Result::algorithm.
            static constexpr std::string_view name = "set_cover::greedy";

            /**
             * @brief Runs greedy on an instance.
             * @param p The instance.
             * @return The chosen sets in the order they were picked, the guarantee
             *         ratio(H(d), "H(d)"), and the dual-fitting lower bound on OPT.
             * @throws std::invalid_argument if some element is in no set (no cover exists).
             */
            Output<SetCoverSolution> run(const SetCover& p) const {
                const std::size_t n = p.universe_size();
                const std::size_t m = p.num_sets();

                std::vector<bool>   covered(n, false);
                std::vector<double> price(n, 0.0);
                std::size_t remaining = n;

                auto uncovered_in = [&](std::size_t i) {
                    std::size_t c = 0;
                    for (Element e : p.set(i)) c += !covered[e];
                    return c;
                };

                // Lazy min-heap on cost per new element. A set's key can only grow
                // as elements get covered, so a stale key is a lower bound: when the
                // popped key is still current, that set is the true minimum.
                using Entry = std::pair<double, std::size_t>;
                std::priority_queue<Entry, std::vector<Entry>, std::greater<>> heap;
                std::size_t d = 0;
                for (std::size_t i = 0; i < m; ++i) {
                    const std::size_t sz = p.set(i).size();
                    d = std::max(d, sz);
                    if (sz > 0) heap.emplace(p.weight(i) / double(sz), i);
                }

                SetCoverSolution chosen;
                double cost = 0.0;
                while (remaining > 0) {
                    if (heap.empty())
                        throw std::invalid_argument("set_cover: some element is in no set, no cover exists");

                    auto [key, i] = heap.top();
                    heap.pop();

                    const std::size_t fresh = uncovered_in(i);
                    if (fresh == 0) continue;
                    const double cur = p.weight(i) / double(fresh);
                    if (cur > key) { heap.emplace(cur, i); continue; }

                    chosen.push_back(i);
                    cost += p.weight(i);
                    for (Element e : p.set(i))
                        if (!covered[e]) { covered[e] = true; price[e] = cur; --remaining; }
                }

                double alpha = 0.0;
                for (std::size_t i = 0; i < m; ++i) {
                    double sum = 0.0;
                    for (Element e : p.set(i)) sum += price[e];
                    // Zero-weight sets are taken first at price 0, so their sum is 0.
                    if (p.weight(i) > 0.0) alpha = std::max(alpha, sum / p.weight(i));
                }
                const double bound = alpha > 0.0 ? cost / alpha : cost; // alpha == 0 means cost == 0

                double h = 0.0;
                for (std::size_t k = 1; k <= d; ++k) h += 1.0 / double(k);

                return {std::move(chosen),
                        Guarantee::ratio(std::max(h, 1.0), "H(" + std::to_string(d) + ")"),
                        bound};
            }
        };

    } // namespace set_cover
} // namespace approximo
