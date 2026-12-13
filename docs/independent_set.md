# Independent set {#problem_independent_set}

[TOC]

## Problem

Given an undirected graph \f$G = (V, E)\f$ with \f$V = \{0, \dots, n-1\}\f$, choose a set
of vertices \f$S \subseteq V\f$ with no edge between any two of them, maximizing \f$|S|\f$.

\f$\Delta\f$ denotes the maximum degree.

Class: approximo::independent_set::IndependentSet. A solution is the list of chosen
vertices; a vertex listed twice makes it infeasible.

```cpp
#include <approximo/independent_set/independent_set.hpp>
using namespace approximo::independent_set;

IndependentSet path(4, {{0, 1}, {1, 2}, {2, 3}});
```

Each edge is stored as \f$(u, v)\f$ with \f$u < v\f$, and duplicate edges are removed. The
constructor throws `std::invalid_argument` for an endpoint outside the graph or a
self-loop \f$(u, u)\f$.

Independent sets are the complements of vertex covers: \f$S\f$ is independent exactly
when \f$V \setminus S\f$ is a @ref problem_vertex_cover "vertex cover". Approximation
ratios do not carry over, though: a 2-approximate cover can leave an empty independent set.

## Algorithms

| Algorithm | Guarantee | Bound on OPT | Time | Needs |
|---|---|---|---|---|
| approximo::independent_set::Greedy (default) | \f$(\Delta+2)/3\f$ | upper, \f$n - \lvert M\rvert\f$ | \f$O(n + m)\f$ | — |

### Minimum-degree greedy (Halldórsson & Radhakrishnan 1997)

```
Greedy(G)
  S <- {}
  while G is not empty:
      let v be a vertex of minimum degree in G
      S <- S + {v}
      remove v and its neighbors from G
  return S
```

Minimum degrees are maintained with a bucket queue, so the whole run is linear.

- **Feasible.** When \f$v\f$ is added, all its neighbors are removed, so no later vertex is
  adjacent to it.
- **Guarantee.** \f$\mathrm{OPT} \le \tfrac{\Delta+2}{3}\,|S|\f$ (Halldórsson &
  Radhakrishnan). Also \f$|S| \ge \sum_v \tfrac{1}{d(v)+1} \ge \tfrac{n}{\bar d + 1}\f$
  (Caro–Wei, Turán), where \f$\bar d\f$ is the average degree.

### Upper bound

For any matching \f$M\f$, an independent set holds at most one endpoint of each matched
edge, so \f$\mathrm{OPT} \le n - |M|\f$. Greedy computes a maximal matching for this.

The bound is exact on graphs with a perfect matching whose independence number is
\f$n/2\f$ (e.g. grids: greedy is proven optimal on them). It is never below \f$n/2\f$, so
on dense graphs, where OPT is far smaller, it is weak: on random graphs of average degree
40 it certifies only about \f$4.2\times\f$.

## Example

### Placing radio transmitters that do not interfere

\include independent_set_greedy.cpp

Output:

```
Build transmitters at:
  Airport    (1 conflicting sites)
  Hospital   (3 conflicting sites)
  Harbor     (2 conflicting sites)
  University (4 conflicting sites)

Algorithm:     independent_set::greedy
Transmitters:  4
Guarantee:     (5+2)/3-approximation (factor 2.33)
Upper bound:   6  (no placement has more)
Certified:     within 1.500x of the most transmitters on this instance
```
