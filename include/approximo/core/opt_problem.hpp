#pragma once

#include <approximo/core/guarantee.hpp>

#include <cassert>
#include <chrono>
#include <concepts>
#include <optional>
#include <string_view>
#include <utility>

namespace approximo {

    /// Optimization direction.
    enum class Sense {
        Minimize,   ///< Smaller objective values are better.
        Maximize    ///< Larger objective values are better.
    };

    /**
     * @brief What an algorithm's run() returns.
     *
     * Holds only what the algorithm itself knows: the solution, its guarantee and,
     * optionally, a proven bound on OPT. The objective value, runtime and name are
     * filled in by OptProblem::solve() when it builds the Result.
     *
     * @tparam Solution The problem's solution type.
     */
    template <class Solution>
    struct Output {
        Solution              solution;               ///< The solution found; must be feasible.
        Guarantee             guarantee;              ///< What the algorithm promises about it.
        /// Proven bound on OPT for this instance, if the algorithm computes one:
        /// a lower bound (OPT >= bound) for minimization, an upper bound for maximization.
        std::optional<double> bound = std::nullopt;
    };

    /**
     * @brief What the user gets back from OptProblem::solve().
     * @tparam Solution The problem's solution type.
     */
    template <class Solution>
    struct Result {
        Solution                 solution;                 ///< The solution found (feasible).
        double                   value = 0.0;              ///< Objective value of `solution`.
        Sense                    sense = Sense::Minimize;  ///< Direction of the problem.
        Guarantee                guarantee;                ///< The algorithm's a-priori guarantee.
        std::optional<double>    bound;                    ///< Proven bound on OPT, see Output::bound.
        std::chrono::nanoseconds runtime{};                ///< Wall-clock time of the algorithm's run().
        std::string_view         algorithm;                ///< Name of the algorithm that produced this.

        /**
         * @brief How far from optimal this solution is proven to be, on this instance.
         *
         * Computed from the bound, so unlike `guarantee` it is specific to this run and is
         * often much better than the worst case:
         *  - minimization: value >= OPT >= bound, so the ratio is value / bound;
         *  - maximization: bound >= OPT >= value, so the ratio is bound / value.
         *
         * @return A ratio >= 1 (1 means proven optimal), or std::nullopt when there is no
         *         bound, or the ratio is undefined because the denominator is <= 0.
         */
        std::optional<double> certified_ratio() const {
            if (!bound) return std::nullopt;

            // min: value >= OPT >= bound  ->  value / bound
            // max: bound >= OPT >= value  ->  bound / value
            double num = value, den = *bound;
            if (sense == Sense::Maximize) std::swap(num, den);
            if (num == den) return 1.0;
            if (den <= 0.0) return std::nullopt;
            return num / den;
        }
    };

    /**
     * @brief Satisfied when algorithm type A can solve problem type P.
     *
     * Requires a static `name` convertible to std::string_view and a const member
     * `run(const P&)` returning Output<P::solution_type>.
     */
    template <class A, class P>
    concept AlgorithmFor = requires(const A& algo, const P& problem) {
        { A::name } -> std::convertible_to<std::string_view>;
        { algo.run(problem) } -> std::same_as<Output<typename P::solution_type>>;
    };

    /**
     * @brief Base class for every optimization problem (CRTP).
     *
     * Derived must provide:
     *  - `double evaluate(const Solution&) const;`    the objective value;
     *  - `bool   is_feasible(const Solution&) const;` the constraint check;
     *  - `using  default_algorithm = ...;`            the algorithm used by solve().
     *
     * @tparam Derived  The concrete problem class (CRTP).
     * @tparam Solution The problem's solution type.
     * @tparam S        The optimization direction.
     */
    template <class Derived, class Solution, Sense S>
    class OptProblem {
        public:
            using solution_type = Solution;     ///< The problem's solution type.
            static constexpr Sense sense = S;   ///< The optimization direction.

            /**
             * @brief Solves the instance with the problem's default algorithm.
             * @return The Result of running Derived::default_algorithm.
             */
            auto solve() const {
                return solve(typename Derived::default_algorithm{});
            }

            /**
             * @brief Solves the instance with the given algorithm.
             *
             * Times the algorithm's run(), checks the solution's feasibility (in debug
             * builds only, via assert), evaluates it, and packages everything into a Result.
             *
             * @tparam A    An algorithm satisfying AlgorithmFor<A, Derived>.
             * @param  algo The algorithm (and its parameters) to run.
             * @return The solution, its value, guarantee, bound, runtime and the algorithm's name.
             * @throws Whatever the algorithm throws, e.g. std::invalid_argument for an
             *         instance with no feasible solution.
             */
            template <class A> requires AlgorithmFor<A, Derived>
            Result<Solution> solve(const A& algo) const {
                using clock = std::chrono::steady_clock;

                const auto start = clock::now();
                Output<Solution> out = algo.run(self());
                const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-start);

                assert(self().is_feasible(out.solution) && "algorithm returned an infeasible solution");
                const double value = self().evaluate(out.solution);

                return Result<Solution>{
                    std::move(out.solution), value, S,
                    std::move(out.guarantee), out.bound, elapsed, A::name};
            }
        protected:
            /// Only constructible as a base class.
            OptProblem() = default;

        private:
            /// @return This object as the derived problem.
            const Derived& self() const { return static_cast<const Derived&>(*this); }
    };

    /// Minimization problem shorthand: OptProblem with Sense::Minimize.
    template <class Derived, class Solution>
    using MinProblem = OptProblem<Derived, Solution, Sense::Minimize>;

    /// Maximization problem shorthand: OptProblem with Sense::Maximize.
    template <class Derived, class Solution>
    using MaxProblem = OptProblem<Derived, Solution, Sense::Maximize>;

} // namespace approximo
