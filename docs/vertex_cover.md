# Vertex cover {#problem_vertex_cover}

[TOC]

## Problem

Given an undirected graph \f$G = (V, E)\f$ with \f$V = \{0, \dots, n-1\}\f$ and vertex
weights \f$w_v \ge 0\f$, choose a set of vertices \f$S \subseteq V\f$ such that every edge
has at least one endpoint in \f$S\f$, minimizing \f$\sum_{v \in S} w_v\f$. Cardinality
vertex cover is the case \f$w_v = 1\f$.

Class: approximo::vertex_cover::VertexCover. A solution is the list of chosen vertices.

```cpp
#include <approximo/vertex_cover/vertex_cover.hpp>
using namespace approximo::vertex_cover;

VertexCover unweighted(4, {{0, 1}, {1, 2}, {2, 3}});
VertexCover weighted  (4, {{0, 1}, {1, 2}, {2, 3}}, {1.0, 5.0, 2.0, 1.0});
```

Each edge is stored as \f$(u, v)\f$ with \f$u < v\f$, and duplicate edges are removed. The
constructor throws `std::invalid_argument` for an endpoint outside the graph, a self-loop
\f$(u, u)\f$, a negative or NaN weight, or a wrong number of weights.

Vertex cover is the special case of @ref problem_set_cover "set cover" where the elements
are the edges and each vertex is the set of edges touching it, so every element has
frequency \f$f = 2\f$.

## Algorithms

| Algorithm | Guarantee | Bound on OPT | Time | Needs |
|---|---|---|---|---|
| approximo::vertex_cover::Matching (default) | \f$2\f$ for equal weights, none otherwise | matching size | \f$O(n + m)\f$ | — |
| approximo::vertex_cover::LPRounding | \f$2\f$ for any weights | LP optimum | one LP solve | HiGHS |

Which to use:

- **Unweighted:** Matching. It is linear time, while LP rounding solves an LP that takes
  seconds on graphs with tens of thousands of vertices. On unweighted graphs the LP often
  has the all-\f$\tfrac12\f$ solution as an optimum, and rounding it returns *every*
  vertex, so LP rounding is usually no better here. Its LP bound is stronger, though, so
  running it can still prove a matching cover is closer to optimal than 2.
- **Weighted:** LP rounding. Matching ignores the weights and has no guarantee: on a star
  with a cheap center and expensive leaves it picks a leaf, while OPT is the center alone.

### Maximal matching (Gavril, Yannakakis)

```
Matching-VC(G)
  S <- {}
  compute a maximal matching M in G
  for each edge (u, v) in M:
      add both u and v to S
  return S
```

The maximal matching is built greedily: scan the edges and keep each one whose endpoints
are both still unmatched.

- **Feasible.** An edge with neither endpoint in \f$S\f$ would have both endpoints
  unmatched, so it could be added to \f$M\f$, contradicting maximality.
- **2-approximation.** The edges of \f$M\f$ share no vertex, so any cover needs a distinct
  vertex for each of them: \f$\mathrm{OPT} \ge |M|\f$. Hence
  \f$|S| = 2|M| \le 2 \cdot \mathrm{OPT}\f$.

The bound \f$|M|\f$ is returned with the solution. Since the value is always exactly
\f$2|M|\f$, the certified ratio is always 2 (or 1 for a graph without edges): this
algorithm cannot prove that it did better than its worst case, even when it did. The
factor 2 is tight, e.g. on a single edge or a perfect matching.

With weights the bound becomes \f$\sum_{(u,v) \in M} \min(w_u, w_v)\f$, still valid, but
the guarantee is reported as approximo::Guarantee::heuristic() unless all weights are equal.

### LP rounding (Hochbaum 1982)

```
VertexCover-LP(G, w)
  solve the LP  min sum_v w_v x_v  s.t.  x_u + x_v >= 1 for every edge (u, v),  x >= 0
  return S = { v : x*_v >= 1/2 }
```

- **Feasible.** For every edge \f$x^*_u + x^*_v \ge 1\f$, so \f$x^*_u \ge \tfrac12\f$ or
  \f$x^*_v \ge \tfrac12\f$: at least one endpoint is in \f$S\f$.
- **2-approximation.** Every \f$v \in S\f$ has \f$2x^*_v \ge 1\f$, so
  \f$w(S) \le \sum_v w_v \cdot 2x^*_v = 2\,\mathrm{LP} \le 2\,\mathrm{OPT}\f$.

The LP is solved with HiGHS, and its optimal duals give the bound (see @ref certificates).
This is @ref problem_set_cover "set cover" LP rounding with \f$f = 2\f$.

## Examples

### Matching: placing network monitoring agents

\include vertex_cover_matching.cpp

Output:

```
Run agents on:
  gateway
  web-1
  web-2
  db

Algorithm:     vertex_cover::matching
Agents:        4
Guarantee:     2-approximation
Lower bound:   2  (no placement uses fewer agents)
Certified:     within 2.000x of the fewest agents on this instance
```

### LP rounding: monitoring agents with license fees

\include vertex_cover_lp_rounding.cpp

Output:

```
Run agents on:
  web-1    (fee 3.0)
  web-2    (fee 3.0)
  backup   (fee 1.0)
  auth     (fee 2.0)

Algorithm:     vertex_cover::lp_rounding
Total fees:    9.0
Guarantee:     2-approximation
Lower bound:   9.0  (the LP optimum: no placement costs less)
Certified:     within 1.000x of the cheapest placement on this instance

For comparison, vertex_cover::matching costs 23.0 (heuristic (no guarantee)).
```
