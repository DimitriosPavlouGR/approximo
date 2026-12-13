// Example: maximum independent set via min-degree greedy.
//
// A city wants to place as many new radio transmitters as possible on candidate sites,
// but two transmitters within range of each other interfere. Which sites should get one?
//
// Each site is a vertex and each pair of sites in range of each other is an edge; a set of
// sites with no edge between them is an independent set.

#include <approximo/independent_set/greedy.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace approximo::independent_set;

int main() {
    const std::vector<std::string> sites = {
        "Harbor", "Old Town", "Station", "Market", "University",
        "Hospital", "Stadium", "Airport", "Park", "Mall"};

    const std::vector<Edge> interference = {
        {0, 1}, {0, 2},                    // Harbor     - Old Town, Station
        {1, 2}, {1, 3}, {1, 4},            // Old Town   - Station, Market, University
        {2, 3}, {2, 5},                    // Station    - Market, Hospital
        {3, 4}, {3, 5}, {3, 8},            // Market     - University, Hospital, Park
        {4, 8}, {4, 9},                    // University - Park, Mall
        {5, 6},                            // Hospital   - Stadium
        {6, 7},                            // Stadium    - Airport
        {8, 9},                            // Park       - Mall
    };

    IndependentSet problem(sites.size(), interference);

    // Greedy is IndependentSet's default algorithm, so this is the same as problem.solve(Greedy{}).
    // It starts from the sites with the fewest conflicts (e.g. Airport, at the edge of town).
    // Its 4 transmitters are optimal here, but the upper bound (6) only proves it within 1.5x.
    auto result = problem.solve();

    std::printf("Build transmitters at:\n");
    for (Vertex v : result.solution)
        std::printf("  %-10s (%zu conflicting sites)\n", sites[v].c_str(), problem.degree(v));

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Transmitters:  %.0f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Upper bound:   %.0f  (no placement has more)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the most transmitters on this instance\n", *r);
    std::printf("Runtime:       %lld ns\n", static_cast<long long>(result.runtime.count()));
}
