// Example: LP-rounding set cover (Hochbaum's f-approximation).
//
// A city wants security cameras at street intersections so that every street is watched.
// A camera at an intersection watches every street that ends there, and installing one
// costs a different amount at each intersection. Where should cameras go?
//
// Each street is an element, each intersection is a set (the streets that meet there),
// and the installation cost is the set's weight. Every street has two ends, so every
// element is in exactly 2 sets: f = 2, and LP rounding is a 2-approximation.
// (This is weighted vertex cover, written as set cover.)

#include <approximo/set_cover/lp_rounding.hpp>

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

using namespace approximo::set_cover;

int main() {
    const std::vector<std::string> intersections = {
        "Main & 1st", "Main & 2nd", "Main & 3rd", "Oak & 1st", "Oak & 2nd", "Oak & 3rd"};
    const std::vector<double> cost = {4.0, 2.0, 4.0, 3.0, 5.0, 3.0};

    // Streets as pairs of intersections: a 2 x 3 grid.
    const std::vector<std::pair<std::size_t, std::size_t>> streets = {
        {0, 1}, {1, 2},             // Main St
        {3, 4}, {4, 5},             // Oak St
        {0, 3}, {1, 4}, {2, 5},     // 1st, 2nd and 3rd Ave
    };

    // Set i = the streets that end at intersection i.
    std::vector<std::vector<Element>> sets(intersections.size());
    for (Element s = 0; s < streets.size(); ++s) {
        sets[streets[s].first].push_back(s);
        sets[streets[s].second].push_back(s);
    }

    SetCover problem(streets.size(), sets, cost);
    auto result = problem.solve(LPRounding{});

    std::printf("Put cameras at:\n");
    for (std::size_t i : result.solution)
        std::printf("  %-11s (cost %.1f)\n", intersections[i].c_str(), cost[i]);

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Total cost:    %.1f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Lower bound:   %.1f  (the LP optimum: no placement can cost less)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the cheapest placement on this instance\n", *r);
    std::printf("Runtime:       %lld ns\n", static_cast<long long>(result.runtime.count()));
}
