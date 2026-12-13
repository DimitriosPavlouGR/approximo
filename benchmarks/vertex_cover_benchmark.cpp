// Benchmark: all vertex cover algorithms on generated graphs of growing size.
//
//   ./build/benchmarks/vertex_cover_benchmark [--sizes 1000,5000,20000] [--repetitions 5]
//                                             [--seed 42] [--csv results.csv]
//
// n is the number of vertices. Instance families:
//  - sparse:          2n random edges (average degree 4), unit weights;
//  - dense:           n^2 / 20 random edges, at most 200,000, unit weights;
//  - star:            n - 1 edges from vertex 0, unit weights (OPT = 1);
//  - sparse-weighted: like sparse, weights uniform in [1, 100].
// Matching is only a 2-approximation for unit weights; on the weighted family it is a heuristic.
// LPRounding solves an LP with HiGHS and is orders of magnitude slower than Matching.

#include "harness.hpp"

#include <approximo/vertex_cover/vertex_cover.hpp>

#include <algorithm>
#include <random>
#include <string>
#include <vector>

using namespace approximo;
using namespace approximo::vertex_cover;

namespace {

    VertexCover random_graph(std::size_t n, std::size_t m, bool weighted, std::mt19937& rng) {
        std::uniform_int_distribution<Vertex> vertex(0, n - 1);
        std::vector<Edge> edges;
        edges.reserve(m);
        for (std::size_t k = 0; k < m; ++k) {
            const Vertex u = vertex(rng);
            Vertex v = vertex(rng);
            while (v == u) v = vertex(rng);
            edges.emplace_back(u, v);
        }
        std::vector<double> w(n, 1.0);
        if (weighted) {
            std::uniform_int_distribution<int> weight(1, 100);
            for (double& x : w) x = weight(rng);
        }
        return VertexCover(n, std::move(edges), std::move(w));
    }

    VertexCover star(std::size_t n) {
        std::vector<Edge> edges;
        for (Vertex v = 1; v < n; ++v) edges.emplace_back(0, v);
        return VertexCover(n, std::move(edges));
    }

} // namespace

int main(int argc, char** argv) {
    const auto opt = bench::parse_options(argc, argv, {1000, 5000, 20000});
    bench::warn_if_debug();

    std::printf("vertex cover: %d repetitions per algorithm, seed %u\n\n", opt.repetitions, opt.seed);
    bench::print_header();

    std::vector<bench::Row> all;
    auto run = [&](const std::string& family, std::size_t n, const VertexCover& p) {
        auto rows = bench::compare(family, n, p, opt.repetitions, Matching{}, LPRounding{});
        bench::print_rows(rows);
        all.insert(all.end(), rows.begin(), rows.end());
    };

    for (std::size_t n : opt.sizes) {
        if (n < 2) continue;
        std::mt19937 rng(opt.seed + static_cast<unsigned>(n));
        run("sparse",          n, random_graph(n, 2 * n, false, rng));
        run("dense",           n, random_graph(n, std::min<std::size_t>(n * n / 20, 200'000), false, rng));
        run("star",            n, star(n));
        run("sparse-weighted", n, random_graph(n, 2 * n, true, rng));
    }

    if (!opt.csv.empty()) bench::write_csv(opt.csv, all);
}
