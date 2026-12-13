// Example: weighted vertex cover via LP rounding.
//
// The same office network as in vertex_cover_matching.cpp, but now running a monitoring
// agent costs a license fee that depends on the server (bigger machines need pricier
// licenses). Every link must still have an agent on at least one end. Which servers
// should run one, at the lowest total license cost?
//
// Each server is a vertex weighted by its fee, and each link is an edge.

#include <approximo/vertex_cover/vertex_cover.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace approximo::vertex_cover;

int main() {
    const std::vector<std::string> servers = {
        "gateway", "web-1", "web-2", "db", "cache", "backup", "auth"};
    const std::vector<double> fees = {
        8.0,       3.0,     3.0,     9.0,  2.0,     1.0,      2.0};

    const std::vector<Edge> links = {
        {0, 1}, {0, 2}, {0, 6},     // gateway - web-1, web-2, auth
        {1, 3}, {2, 3},             // web-1, web-2 - db
        {1, 4}, {2, 4},             // web-1, web-2 - cache
        {3, 5},                     // db - backup
        {6, 3},                     // auth - db
    };

    VertexCover problem(servers.size(), links, fees);

    // The default algorithm, Matching, ignores the fees and has no guarantee when they
    // differ: here it pays 23. LPRounding is a 2-approximation for any weights, and here
    // its LP lower bound even proves its placement (cost 9) optimal.
    auto result = problem.solve(LPRounding{});

    std::printf("Run agents on:\n");
    for (Vertex v : result.solution)
        std::printf("  %-8s (fee %.1f)\n", servers[v].c_str(), problem.weight(v));

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Total fees:    %.1f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Lower bound:   %.1f  (the LP optimum: no placement costs less)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the cheapest placement on this instance\n", *r);

    auto matching = problem.solve(Matching{});
    std::printf("\nFor comparison, %s costs %.1f (%s).\n",
                std::string(matching.algorithm).c_str(), matching.value,
                matching.guarantee.describe().c_str());
}
