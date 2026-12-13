// Example: greedy 0-1 knapsack (2-approximation).
//
// Packing for a hike: the backpack holds at most 10 kg. Each item has a weight and a
// usefulness score. Which items should go in to make the pack as useful as possible?
//
// Each item is a knapsack item (value = usefulness, weight = kg) and the backpack's
// limit is the capacity.

#include <approximo/knapsack/greedy.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace approximo::knapsack;

int main() {
    struct Gear { std::string name; double usefulness; double kg; };
    const std::vector<Gear> gear = {
        {"Water (3 L)",       90.0, 3.0},
        {"Tent",              80.0, 4.5},
        {"Sleeping bag",      70.0, 2.0},
        {"Stove + fuel",      40.0, 1.5},
        {"Food",              85.0, 2.5},
        {"First-aid kit",     50.0, 0.5},
        {"Rain jacket",       45.0, 0.8},
        {"Camera",            20.0, 1.2},
        {"Book",              10.0, 0.6},
    };
    const double capacity_kg = 10.0;

    std::vector<Item> items;
    for (const auto& g : gear) items.push_back({g.usefulness, g.kg});

    Knapsack problem(capacity_kg, items);

    // Greedy is Knapsack's default algorithm, so this is the same as problem.solve(Greedy{}).
    auto result = problem.solve();

    double kg = 0.0;
    std::printf("Pack (most useful per kg first):\n");
    for (std::size_t i : result.solution) {
        std::printf("  %-14s %5.1f kg   usefulness %4.0f\n",
                    gear[i].name.c_str(), gear[i].kg, gear[i].usefulness);
        kg += gear[i].kg;
    }

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Weight:        %.1f / %.1f kg\n", kg, capacity_kg);
    std::printf("Usefulness:    %.1f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Upper bound:   %.1f  (no packing can be more useful)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the best packing on this instance\n", *r);
    std::printf("Runtime:       %lld ns\n", static_cast<long long>(result.runtime.count()));
}
