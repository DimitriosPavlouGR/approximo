# Adding a problem or algorithm {#extending}

[TOC]

## Layout

Each problem lives in its own folder and namespace:

```
include/approximo/<problem>/
    problem.hpp         the problem class
    <algorithm>.hpp     one header per algorithm
    <problem>.hpp       convenience header including all of the above
tests/<problem>_problem_test.cpp
tests/<problem>_<algorithm>_test.cpp
examples/<problem>_<algorithm>.cpp
docs/<problem>.md
```

## A new problem

Derive from approximo::MinProblem or approximo::MaxProblem (CRTP) and provide `evaluate`,
`is_feasible` and `default_algorithm`:

```cpp
namespace approximo::my_problem {

    using MySolution = std::vector<std::size_t>;

    struct Greedy;   // defined in greedy.hpp

    class MyProblem : public MinProblem<MyProblem, MySolution> {
    public:
        using default_algorithm = Greedy;

        double evaluate(const MySolution& sol) const;      // objective value
        bool   is_feasible(const MySolution& sol) const;   // constraint check
    };
}
```

Validate the input in the constructor and throw `std::invalid_argument` for bad data.

## A new algorithm

An algorithm is a struct with a static `name` and a const `run` returning an
approximo::Output (this is checked by the approximo::AlgorithmFor concept):

```cpp
struct Greedy {
    static constexpr std::string_view name = "my_problem::greedy";

    Output<MySolution> run(const MyProblem& p) const {
        MySolution sol = ...;
        double bound   = ...;     // proven bound on OPT for this instance, if you have one
        return {std::move(sol), Guarantee::ratio(2.0), bound};
    }
};
```

- Return a feasible solution; `solve()` checks it in debug builds.
- Use the approximo::Guarantee factory that matches the literature result.
- Return a bound whenever the algorithm can prove one: it is what makes the certified
  ratio possible. It must be *rigorous*: a lower bound for minimization, an upper bound
  for maximization, valid even with floating-point error (see @ref certificates for how
  the existing algorithms ensure that).
- Throw `std::invalid_argument` for instances with no feasible solution.

## Tests, examples and docs

1. Add the test files to `APPROXIMO_TESTS` in `tests/CMakeLists.txt`. Check the result
   invariants (feasible, value matches, bound on the right side, guarantee holds) on
   hand-made cases and on random instances against a brute-force optimum.
2. Add the example to `APPROXIMO_EXAMPLES` in `examples/CMakeLists.txt`.
3. Add a page `docs/<problem>.md`, list it in `docs/CMakeLists.txt` and link it from
   `docs/index.md`. Document every public class and method with `@brief`, `@param`,
   `@return` and `@throws`.
