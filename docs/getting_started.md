# Getting started {#getting_started}

[TOC]

## Requirements

- A C++20 compiler: GCC >= 10 or Clang >= 10.
- CMake >= 3.25.
- Internet access the first time CMake configures: it downloads
  [HiGHS](https://highs.dev) (the LP solver used by the LP-based algorithms) and, for the
  tests, [doctest](https://github.com/doctest/doctest).

## Using approximo in your project

approximo is header-only, but it links HiGHS, so use it through CMake:

```cmake
include(FetchContent)
FetchContent_Declare(approximo
    GIT_REPOSITORY https://github.com/DimitriosPavlouGR/approximo.git
    GIT_TAG        main)
FetchContent_MakeAvailable(approximo)

target_link_libraries(my_app PRIVATE approximo::approximo)
```

When approximo is not the top-level project its tests, examples and docs are off, so only
the library and HiGHS are added to your build.

## Including headers

Each problem has a folder with one header per piece, plus a convenience header with all of
them:

| Header | Contents |
|---|---|
| `approximo/set_cover/set_cover.hpp` | everything for set cover |
| `approximo/set_cover/problem.hpp` | the approximo::set_cover::SetCover problem only |
| `approximo/set_cover/greedy.hpp` | approximo::set_cover::Greedy |
| `approximo/set_cover/lp_rounding.hpp` | approximo::set_cover::LPRounding |
| `approximo/knapsack/knapsack.hpp` | everything for knapsack |
| `approximo/knapsack/problem.hpp` | the approximo::knapsack::Knapsack problem only |
| `approximo/knapsack/greedy.hpp` | approximo::knapsack::Greedy |
| `approximo/vertex_cover/vertex_cover.hpp` | everything for vertex cover |
| `approximo/vertex_cover/problem.hpp` | the approximo::vertex_cover::VertexCover problem only |
| `approximo/vertex_cover/matching.hpp` | approximo::vertex_cover::Matching |
| `approximo/vertex_cover/lp_rounding.hpp` | approximo::vertex_cover::LPRounding |
| `approximo/independent_set/independent_set.hpp` | everything for independent set |
| `approximo/independent_set/problem.hpp` | the approximo::independent_set::IndependentSet problem only |
| `approximo/independent_set/greedy.hpp` | approximo::independent_set::Greedy |

Calling `solve()` without an algorithm runs the problem's default algorithm, so that
algorithm's header must be included too (the convenience header always is enough).

## Building the tests, examples and docs

From the repository root:

```sh
cmake -S . -B build                      # add CXX=g++-10 if your default compiler is older
cmake --build build -j
ctest --test-dir build                   # tests
./build/examples/set_cover_greedy        # examples
cmake --build build --target docs        # these docs -> build/docs/html/index.html
```

| CMake option | Default (top level) | What it does |
|---|---|---|
| `APPROXIMO_BUILD_TESTS` | `ON` | builds the doctest suites in `tests/` |
| `APPROXIMO_BUILD_EXAMPLES` | `ON` | builds the programs in `examples/` |
| `APPROXIMO_BUILD_DOCS` | `ON` | adds the `docs` target, if Doxygen is installed |
