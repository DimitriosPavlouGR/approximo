# Concepts {#concepts}

[TOC]

## Problems

A problem class holds one instance and knows how to judge a solution. Every problem derives
from approximo::OptProblem through approximo::MinProblem or approximo::MaxProblem and
provides:

- `evaluate(solution)`: the objective value;
- `is_feasible(solution)`: whether the solution satisfies the constraints;
- `default_algorithm`: the algorithm used by `solve()` with no arguments.

## Algorithms

An algorithm is a small struct with a `name` and a `run(problem)` method, so it can carry
parameters and is easy to swap:

```cpp
auto a = problem.solve();                          // default algorithm
auto b = problem.solve(approximo::set_cover::LPRounding{});
```

The requirement is checked at compile time by the approximo::AlgorithmFor concept.

## Results

`solve()` times the algorithm, evaluates its solution and returns an approximo::Result:

| Field | Meaning |
|---|---|
| `solution` | the solution found; always feasible |
| `value` | its objective value |
| `sense` | approximo::Sense::Minimize or approximo::Sense::Maximize |
| `guarantee` | what the algorithm promises on every instance, see below |
| `bound` | a proven bound on the optimum of this instance, if the algorithm has one |
| `runtime` | wall-clock time of the algorithm |
| `algorithm` | the algorithm's name |
| `certified_ratio()` | how far from optimal this solution is proven to be, see below |

## Guarantees

An approximo::Guarantee describes the worst case over *all* instances. Its `factor` is
always \f$\ge 1\f$, for both directions:

- minimization: \f$\mathrm{ALG} \le \mathrm{factor} \cdot \mathrm{OPT} + \mathrm{additive}\f$;
- maximization: \f$\mathrm{ALG} \ge \mathrm{OPT} / \mathrm{factor} - \mathrm{additive}\f$.

| Kind | Created with | Example `describe()` |
|---|---|---|
| exact | `Guarantee::exact()` | `exact` |
| ratio | `Guarantee::ratio(factor, formula)` | `H(4)-approximation (factor 2.08)` |
| additive | `Guarantee::additive_gap(gap)` | `OPT + 1` |
| scheme | `Guarantee::scheme(eps)` | `(1+eps)-approximation, eps = 0.1` |
| heuristic | `Guarantee::heuristic()` | `heuristic (no guarantee)` |

When the factor depends on the instance (like \f$H(d)\f$ for greedy set cover), `factor`
holds its value on the current instance and `formula` its symbolic form.

## Bounds and the certified ratio

The guarantee is a promise about the worst case; the **bound** is a proof about *this*
instance:

- minimization: a lower bound, \f$\mathrm{bound} \le \mathrm{OPT} \le \mathrm{value}\f$;
- maximization: an upper bound, \f$\mathrm{value} \le \mathrm{OPT} \le \mathrm{bound}\f$.

From it, `certified_ratio()` gives how far from optimal the solution is proven to be:
\f$\mathrm{value}/\mathrm{bound}\f$ for minimization, \f$\mathrm{bound}/\mathrm{value}\f$
for maximization. A ratio of 1 means the solution is proven optimal.

The certified ratio is never worse than the guarantee and is usually much better. In the
greedy set cover example the guarantee is \f$H(5) \approx 2.28\f$ but the run is certified
within 1.395 of optimal. It is still only an upper bound on the true ratio: there the
true ratio is \f$275/235 \approx 1.17\f$.

How the bounds are derived is explained in @ref certificates.
