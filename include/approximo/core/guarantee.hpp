#pragma once

#include <sstream>
#include <string>
#include <utility>

namespace approximo{

    /**
     * @brief What an algorithm promises about the quality of its solution.
     *
     * A guarantee is a property of the algorithm, valid on every instance, as opposed
     * to Result::certified_ratio(), which is proven only for one particular run.
     *
     * For minimization the promise reads ALG <= factor * OPT + additive, for
     * maximization ALG >= OPT / factor - additive. `factor` is always >= 1 in both
     * cases, so smaller is always better.
     *
     * Build one with the static factories (exact(), ratio(), additive_gap(), scheme(),
     * heuristic()) rather than by setting fields by hand.
     */
    struct Guarantee {
        /// The form of the promise.
        enum class Kind {
            Exact,      ///< Always returns an optimal solution.
            Ratio,      ///< Within a multiplicative factor of OPT.
            Additive,   ///< Within an additive gap of OPT.
            Scheme,     ///< PTAS / FPTAS: within 1 + epsilon of OPT for a chosen epsilon.
            Heuristic   ///< No proven guarantee.
        };

        /// Whether the promise holds always or only probabilistically.
        enum class Randomness {
            Deterministic,          ///< Holds on every run.
            InExpectation,          ///< Holds for the expected value of the solution.
            WithHighProbability     ///< Holds with probability 1 - o(1).
        };

        Kind kind             = Kind::Heuristic;            ///< Form of the promise.
        Randomness randomness = Randomness::Deterministic;  ///< How the promise holds.
        double factor         = 1.0;  ///< Multiplicative factor, >= 1: ALG <= factor * OPT + additive (min).
        double additive       = 0.0;  ///< Additive gap, e.g. 1 for "OPT + 1".
        double epsilon        = 0.0;  ///< Parameter of a PTAS / FPTAS (then factor = 1 + epsilon).
        std::string formula;          ///< Symbolic form when the factor depends on the input, e.g. "H(n)".

        /**
         * @brief Guarantee of an exact algorithm (always optimal).
         * @return A guarantee of kind Kind::Exact with factor 1.
         */
        static Guarantee exact() {
            Guarantee g;
            g.kind = Kind::Exact;
            return g;
        }

        /**
         * @brief Multiplicative approximation guarantee.
         *
         * Use `formula` when the factor depends on the instance, e.g. ratio(2.08, "H(4)")
         * for a greedy set cover whose largest set has 4 elements.
         *
         * @param factor  Approximation factor, >= 1, evaluated on the current instance.
         * @param formula Optional symbolic form of the factor, e.g. "H(d)" or "f".
         * @return A guarantee of kind Kind::Ratio.
         */
        static Guarantee ratio(double factor, std::string formula = {}) {
            Guarantee g;
            g.kind = Kind::Ratio;
            g.factor = factor;
            g.formula = std::move(formula);
            return g;
        }

        /**
         * @brief Additive approximation guarantee: within `gap` of OPT.
         * @param gap Maximum absolute distance from OPT, >= 0.
         * @return A guarantee of kind Kind::Additive with factor 1.
         */
        static Guarantee additive_gap(double gap) {
            Guarantee g;
            g.kind = Kind::Additive;
            g.additive = gap;
            return g;
        }

        /**
         * @brief Guarantee of an approximation scheme (PTAS / FPTAS) run with a given epsilon.
         * @param eps Accuracy parameter, > 0.
         * @return A guarantee of kind Kind::Scheme with factor 1 + eps.
         */
        static Guarantee scheme(double eps) {
            Guarantee g;
            g.kind = Kind::Scheme;
            g.epsilon = eps;
            g.factor = 1.0+eps;
            return g;
        }

        /**
         * @brief No guarantee at all.
         * @return A default guarantee of kind Kind::Heuristic.
         */
        static Guarantee heuristic() { return Guarantee{}; }

        /**
         * @brief Human-readable summary of the guarantee.
         *
         * Examples: "exact", "2-approximation", "H(4)-approximation (factor 2.08)",
         * "OPT + 1", "(1+eps)-approximation, eps = 0.1, in expectation".
         * Numbers are printed with 3 significant digits.
         *
         * @return The description.
         */
        std::string describe() const {
            std::ostringstream os;
            os.precision(3);

            switch (kind) {
                case Kind::Exact:
                    os << "exact"; break;
                case Kind::Ratio:
                    if (formula.empty()) os << factor << "-approximation";
                    else                 os << formula << "-approximation (factor " << factor << ")";
                    break;
                case Kind::Additive:
                    os << "OPT + " << additive;
                    break;
                case Kind::Scheme:
                    os << "(1+eps)-approximation, eps = " << epsilon;
                    break;
                case Kind::Heuristic:
                    os << "heuristic (no guarantee)";
                    break;
            }

            if (randomness == Randomness::InExpectation) {
                os << ", in expectation";
            } else if (randomness == Randomness::WithHighProbability) {
                os << ", with high probability";
            }

            return os.str();
        }
    };
} // namespace approximo
