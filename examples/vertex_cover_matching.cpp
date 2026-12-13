// Example: vertex cover via a maximal matching.
//
// A small office network has servers connected by links. To monitor all traffic, a
// monitoring agent must run on at least one end of every link. Which servers should run
// an agent, using as few agents as possible?
//
// Each server is a vertex and each link is an edge; a set of servers that touches every
// link is a vertex cover.

#include <approximo/vertex_cover/matching.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace approximo::vertex_cover;

int main() {
    const std::vector<std::string> servers = {
        "gateway", "web-1", "web-2", "db", "cache", "backup", "auth"};

    const std::vector<Edge> links = {
        {0, 1}, {0, 2}, {0, 6},     // gateway - web-1, web-2, auth
        {1, 3}, {2, 3},             // web-1, web-2 - db
        {1, 4}, {2, 4},             // web-1, web-2 - cache
        {3, 5},                     // db - backup
        {6, 3},                     // auth - db
    };

    VertexCover problem(servers.size(), links);

    // Matching is VertexCover's default algorithm, so this is the same as problem.solve(Matching{}).
    // It is not optimal here: {gateway, db, cache} (3 agents) covers every link.
    // The lower bound is the size of the matching it found: those links share no server,
    // so every cover needs a separate agent for each of them.
    auto result = problem.solve();

    std::printf("Run agents on:\n");
    for (Vertex v : result.solution) std::printf("  %s\n", servers[v].c_str());

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Agents:        %.0f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Lower bound:   %.0f  (no placement uses fewer agents)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the fewest agents on this instance\n", *r);
    std::printf("Runtime:       %lld ns\n", static_cast<long long>(result.runtime.count()));
}
