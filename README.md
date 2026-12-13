# approximo

[![CI](https://github.com/DimitriosPavlouGR/approximo/actions/workflows/ci.yml/badge.svg)](https://github.com/DimitriosPavlouGR/approximo/actions/workflows/ci.yml)
[![Docs](https://github.com/DimitriosPavlouGR/approximo/actions/workflows/docs.yml/badge.svg)](https://dimitriospavlougr.github.io/approximo/)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

A header-only C++20 library of **approximation algorithms** for NP-hard combinatorial
optimization problems.

Every algorithm returns, along with its solution:

- a **guarantee**: what it promises on *every* instance, e.g. "within a factor 2 of optimal";
- a **bound** on the optimum of *this* instance, which gives a proven **certified ratio**
  that is often much better than the worst case.

```cpp
#include <approximo/set_cover/set_cover.hpp>
#include <cstdio>

using namespace approximo::set_cover;

int main() {
    // Universe {0, ..., 5}; four sets with weights.
    SetCover problem(6, {{0, 1, 2}, {3, 4, 5}, {0, 1, 3, 4}, {2, 5}},
                        {3.0, 3.0, 2.0, 2.0});

    auto result = problem.solve();                       // Greedy, the default
    // auto result = problem.solve(LPRounding{});        // or pick an algorithm

    std::printf("cost %.1f, %s, proven within %.2fx of optimal\n",
                result.value, result.guarantee.describe().c_str(),
                *result.certified_ratio());
}
```

## Problems and algorithms

| Problem | Algorithm | Guarantee | Bound on OPT |
|---|---|---|---|
| Set cover (weighted) | `set_cover::Greedy` | H(d) ≤ 1 + ln d | lower, dual fitting |
| | `set_cover::LPRounding` | f (max element frequency) | lower, LP optimum |
| 0-1 knapsack | `knapsack::Greedy` | 2 | upper, fractional optimum |
| Vertex cover (weighted) | `vertex_cover::Matching` | 2 (equal weights) | lower, matching |
| | `vertex_cover::LPRounding` | 2 | lower, LP optimum |
| Independent set | `independent_set::Greedy` | (Δ+2)/3 | upper, n − \|M\| |

The LP-based algorithms use the [HiGHS](https://highs.dev) solver, which CMake downloads
for you.

## Using it

Requires a C++20 compiler (GCC ≥ 10, Clang ≥ 10) and CMake ≥ 3.25.

```cmake
include(FetchContent)
FetchContent_Declare(approximo
    GIT_REPOSITORY https://github.com/DimitriosPavlouGR/approximo.git
    GIT_TAG        main)
FetchContent_MakeAvailable(approximo)

target_link_libraries(my_app PRIVATE approximo::approximo)
```

Include `<approximo/<problem>/<problem>.hpp>` for a problem and all its algorithms.

## Building tests, examples, benchmarks and docs

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build                          # tests (doctest)
./build/examples/vertex_cover_lp_rounding       # examples
./build/benchmarks/set_cover_benchmark          # benchmarks
cmake --build build --target docs               # docs -> build/docs/html (needs Doxygen)
```

## Layout

```
include/approximo/   the library: core/ plus one folder per problem
tests/               doctest suites, including brute-force checks of every guarantee
examples/            one small program per algorithm
benchmarks/          compare the algorithms of a problem on generated instances
docs/                guides for the Doxygen site
```

## Documentation

The [documentation](https://dimitriospavlougr.github.io/approximo/) has a page per problem
with the algorithms and their proofs, an explanation of how the bounds are certified, and a
guide to adding new problems and algorithms.

## License

[MIT](LICENSE)
