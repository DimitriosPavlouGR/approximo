// Benchmark: all knapsack algorithms on generated instances of growing size.
//
//   ./build/benchmarks/knapsack_benchmark [--sizes 1000,10000,100000,1000000] [--repetitions 5]
//                                         [--seed 42] [--csv results.csv]
//
// n is the number of items. The classic instance families (Pisinger 2005), with weights
// w_i uniform in [1, R], R = 1000, and capacity C = half the total weight:
//  - uncorrelated:         v_i uniform in [1, R];
//  - weakly-correlated:    v_i uniform in [w_i - R/10, w_i + R/10], at least 1;
//  - strongly-correlated:  v_i = w_i + R/10.
// Correlated instances are harder: densities are close, so greedy has less room to choose.

#include "harness.hpp"

#include <approximo/knapsack/knapsack.hpp>

#include <algorithm>
#include <random>
#include <string>
#include <vector>

using namespace approximo;
using namespace approximo::knapsack;

namespace {

    enum class Family { Uncorrelated, WeaklyCorrelated, StronglyCorrelated };

    Knapsack random_knapsack(std::size_t n, Family family, std::mt19937& rng) {
        constexpr int R = 1000;
        std::uniform_int_distribution<int> uniform(1, R), noise(-R / 10, R / 10);

        std::vector<Item> items(n);
        double total_weight = 0.0;
        for (Item& it : items) {
            it.weight = uniform(rng);
            switch (family) {
                case Family::Uncorrelated:       it.value = uniform(rng); break;
                case Family::WeaklyCorrelated:   it.value = std::max(1.0, it.weight + noise(rng)); break;
                case Family::StronglyCorrelated: it.value = it.weight + R / 10; break;
            }
            total_weight += it.weight;
        }
        return Knapsack(total_weight / 2.0, std::move(items));
    }

} // namespace

int main(int argc, char** argv) {
    const auto opt = bench::parse_options(argc, argv, {1000, 10000, 100000, 1000000});
    bench::warn_if_debug();

    std::printf("knapsack: %d repetitions per algorithm, seed %u\n\n", opt.repetitions, opt.seed);
    bench::print_header();

    std::vector<bench::Row> all;
    auto run = [&](const std::string& family, std::size_t n, const Knapsack& p) {
        auto rows = bench::compare(family, n, p, opt.repetitions, Greedy{});
        bench::print_rows(rows);
        all.insert(all.end(), rows.begin(), rows.end());
    };

    for (std::size_t n : opt.sizes) {
        std::mt19937 rng(opt.seed + static_cast<unsigned>(n));
        run("uncorrelated", n, random_knapsack(n, Family::Uncorrelated, rng));
        run("weakly-corr",  n, random_knapsack(n, Family::WeaklyCorrelated, rng));
        run("strongly-corr", n, random_knapsack(n, Family::StronglyCorrelated, rng));
    }

    if (!opt.csv.empty()) bench::write_csv(opt.csv, all);
}
