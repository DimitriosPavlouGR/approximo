# approximo {#mainpage}

**approximo** is a header-only C++20 library of approximation algorithms for NP-hard
combinatorial optimization problems.

Every algorithm reports two things besides its solution:

- a **guarantee**: what it promises on *every* instance, e.g. "within a factor 2 of optimal";
- a **bound** on the optimum for *this* instance, so the result comes with a proven
  **certified ratio**, which is often much better than the worst-case guarantee.

```cpp
#include <approximo/set_cover/set_cover.hpp>
#include <cstdio>

using namespace approximo::set_cover;

int main() {
    // Universe {0, ..., 5}; four sets with weights.
    SetCover problem(6, {{0, 1, 2}, {3, 4, 5}, {0, 1, 3, 4}, {2, 5}},
                        {3.0, 3.0, 2.0, 2.0});

    auto result = problem.solve();          // Greedy, the default algorithm

    std::printf("cost %.1f, %s, proven within %.2fx of optimal\n",
                result.value, result.guarantee.describe().c_str(),
                *result.certified_ratio());
}
```

## Problems and algorithms

| Problem | Algorithm | Guarantee | Bound on OPT | Needs |
|---|---|---|---|---|
| @ref problem_set_cover "Set cover" | approximo::set_cover::Greedy | \f$H(d)\f$ | lower, dual fitting | — |
| @ref problem_set_cover "Set cover" | approximo::set_cover::LPRounding | \f$f\f$ | lower, LP optimum | HiGHS |
| @ref problem_knapsack "0-1 knapsack" | approximo::knapsack::Greedy | \f$2\f$ | upper, fractional optimum | — |
| @ref problem_vertex_cover "Vertex cover" | approximo::vertex_cover::Matching | \f$2\f$ (equal weights) | lower, matching size | — |
| @ref problem_vertex_cover "Vertex cover" | approximo::vertex_cover::LPRounding | \f$2\f$ | lower, LP optimum | HiGHS |
| @ref problem_independent_set "Independent set" | approximo::independent_set::Greedy | \f$(\Delta+2)/3\f$ | upper, \f$n - \lvert M\rvert\f$ | — |

## Where to go next

- @subpage getting_started — add approximo to a project and build the tests and examples.
- @subpage concepts — problems, algorithms, results, guarantees and bounds.
- @subpage certificates — how the bounds are derived and why they are valid.
- @subpage problem_set_cover
- @subpage problem_knapsack
- @subpage problem_vertex_cover
- @subpage problem_independent_set
- @subpage extending — add a new problem or algorithm.
