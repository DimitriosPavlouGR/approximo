# Set cover {#problem_set_cover}

[TOC]

## Problem

Given a universe \f$U = \{0, \dots, n-1\}\f$ and sets \f$S_0, \dots, S_{m-1} \subseteq U\f$
with weights \f$w_i \ge 0\f$, choose sets whose union is \f$U\f$, minimizing their total
weight. Unweighted set cover is the case \f$w_i = 1\f$.

Two parameters of an instance determine the guarantees:

- \f$d\f$: the size of the largest set;
- \f$f\f$: the *frequency*, the largest number of sets any element belongs to.

Class: approximo::set_cover::SetCover. A solution is the list of chosen set indices.

```cpp
#include <approximo/set_cover/set_cover.hpp>
using namespace approximo::set_cover;

SetCover unweighted(4, {{0, 1}, {1, 2}, {2, 3}});
SetCover weighted  (4, {{0, 1}, {1, 2}, {2, 3}}, {1.0, 5.0, 2.0});
```

Sets are sorted and deduplicated. The constructor throws `std::invalid_argument` for an
element outside the universe, a negative or NaN weight, or a wrong number of weights. An
instance where some element is in no set is accepted, but every algorithm throws
`std::invalid_argument` when solving it.

## Algorithms

| Algorithm | Guarantee | Bound on OPT | Time | Needs |
|---|---|---|---|---|
| approximo::set_cover::Greedy (default) | \f$H(d) \le 1 + \ln d\f$ | dual fitting | \f$O(N \log m)\f$ | — |
| approximo::set_cover::LPRounding | \f$f\f$ | LP optimum | one LP solve | HiGHS |

\f$N\f$ is the total size of all sets. Neither guarantee dominates the other: greedy is
better when sets are small, LP rounding when every element is in few sets (\f$f = 2\f$ for
vertex cover).

### Greedy (Chvátal 1979)

Repeatedly picks the set with the lowest cost per newly covered element,
\f$w_S / |S \setminus \mathrm{covered}|\f$. See @ref certificates for its bound.

### LP rounding (Hochbaum 1982)

Solves the LP relaxation and picks every set with \f$x_S \ge 1/f\f$. Each element is in at
most \f$f\f$ sets whose values sum to at least 1, so one of them is picked: the result is a
cover costing at most \f$f \cdot \mathrm{LP} \le f \cdot \mathrm{OPT}\f$.

## Examples

### Greedy: hiring a team that covers every skill

\include set_cover_greedy.cpp

Output:

```
Hire:
  Frank  (salary  40.0) knows: SQL, Testing
  Alice  (salary  90.0) knows: C++, Linux, Networking
  Bob    (salary  85.0) knows: Python, SQL, Machine learning
  Dave   (salary  60.0) knows: Frontend, Testing

Algorithm:     set_cover::greedy
Total salary:  275.0
Guarantee:     H(5)-approximation (factor 2.28)
Lower bound:   197.2  (no team can cost less)
Certified:     within 1.395x of the cheapest team on this instance
```

### LP rounding: placing security cameras

\include set_cover_lp_rounding.cpp

Output:

```
Put cameras at:
  Main & 2nd  (cost 2.0)
  Oak & 1st   (cost 3.0)
  Oak & 3rd   (cost 3.0)

Algorithm:     set_cover::lp_rounding
Total cost:    8.0
Guarantee:     f-approximation (factor 2)
Lower bound:   8.0  (the LP optimum: no placement can cost less)
Certified:     within 1.000x of the cheapest placement on this instance
```
