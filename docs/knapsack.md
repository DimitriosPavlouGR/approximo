# 0-1 knapsack {#problem_knapsack}

[TOC]

## Problem

Given items with values \f$v_i \ge 0\f$ and weights \f$w_i \ge 0\f$ and a capacity
\f$C \ge 0\f$, choose items, each at most once, with total weight at most \f$C\f$,
maximizing their total value.

Class: approximo::knapsack::Knapsack. A solution is the list of packed item indices.

```cpp
#include <approximo/knapsack/knapsack.hpp>
using namespace approximo::knapsack;

// Capacity 10; items as {value, weight}.
Knapsack problem(10.0, {{60.0, 5.0}, {50.0, 4.0}, {40.0, 6.0}});
```

The constructor throws `std::invalid_argument` if the capacity, a value or a weight is
negative, infinite or NaN.

## Algorithms

| Algorithm | Guarantee | Bound on OPT | Time | Needs |
|---|---|---|---|---|
| approximo::knapsack::Greedy (default) | \f$2\f$ | fractional optimum (Dantzig) | \f$O(n \log n)\f$ | — |

### Modified greedy

Packs items in order of density \f$v_i / w_i\f$, each one that still fits, then returns the
better of that packing and the single most valuable item that fits.

The second candidate is what makes it a 2-approximation. Density greedy alone can be
arbitrarily bad: with capacity \f$C\f$, an item of value 2 and weight 1, and an item of
value \f$C\f$ and weight \f$C\f$, it packs the first and the second no longer fits.

See @ref certificates for the upper bound and the proof of the guarantee.

## Example: packing a backpack

\include knapsack_greedy.cpp

Output:

```
Pack (most useful per kg first):
  First-aid kit    0.5 kg   usefulness   50
  Rain jacket      0.8 kg   usefulness   45
  Sleeping bag     2.0 kg   usefulness   70
  Food             2.5 kg   usefulness   85
  Water (3 L)      3.0 kg   usefulness   90
  Camera           1.2 kg   usefulness   20

Algorithm:     knapsack::greedy
Weight:        10.0 / 10.0 kg
Usefulness:    360.0
Guarantee:     2-approximation
Upper bound:   372.0  (no packing can be more useful)
Certified:     within 1.033x of the best packing on this instance
```
