// Benchmark: all independent set algorithms on generated graphs of growing size.
//
//   ./build/benchmarks/independent_set_benchmark [--sizes 1000,10000,100000,1000000]
//                                                [--repetitions 5] [--seed 42] [--csv results.csv]
//
// n is the number of vertices. Instance families:
//  - sparse: 2n random edges (average degree 4);
//  - dense:  20n random edges (average degree 40);
//  - grid:   a sqrt(n) x sqrt(n) grid graph (bipartite, OPT = ceil(n/2)).

#include "harness.hpp"

#include <approximo/independent_set/independent_set.hpp>

#include <cmath>
#include <random>
#include <string>
#include <vector>

using namespace approximo;
using namespace approximo::independent_set;

namespace {

    IndependentSet random_graph(std::size_t n, std::size_t m, std::mt19937& rng) {
        std::uniform_int_distribution<Vertex> vertex(0, n - 1);
        std::vector<Edge> edges;
        edges.reserve(m);
        for (std::size_t k = 0; k < m; ++k) {
            const Vertex u = vertex(rng);
            Vertex v = vertex(rng);
            while (v == u) v = vertex(rng);
            edges.emplace_back(u, v);
        }
        return IndependentSet(n, std::move(edges));
    }

    IndependentSet grid(std::size_t side) {
        std::vector<Edge> edges;
        for (std::size_t r = 0; r < side; ++r)
            for (std::size_t c = 0; c < side; ++c) {
                const Vertex v = r * side + c;
                if (c + 1 < side) edges.emplace_back(v, v + 1);
                if (r + 1 < side) edges.emplace_back(v, v + side);
            }
        return IndependentSet(side * side, std::move(edges));
    }

} // namespace

int main(int argc, char** argv) {
    const auto opt = bench::parse_options(argc, argv, {1000, 10000, 100000, 1000000});
    bench::warn_if_debug();

    std::printf("independent set: %d repetitions per algorithm, seed %u\n\n", opt.repetitions, opt.seed);
    bench::print_header();

    std::vector<bench::Row> all;
    auto run = [&](const std::string& family, std::size_t n, const IndependentSet& p) {
        auto rows = bench::compare(family, n, p, opt.repetitions, Greedy{});
        bench::print_rows(rows);
        all.insert(all.end(), rows.begin(), rows.end());
    };

    for (std::size_t n : opt.sizes) {
        if (n < 2) continue;
        std::mt19937 rng(opt.seed + static_cast<unsigned>(n));
        run("sparse", n, random_graph(n, 2 * n, rng));
        run("dense",  n, random_graph(n, 20 * n, rng));
        const auto side = static_cast<std::size_t>(std::sqrt(double(n)));
        run("grid",   side * side, grid(side));
    }

    if (!opt.csv.empty()) bench::write_csv(opt.csv, all);
}
