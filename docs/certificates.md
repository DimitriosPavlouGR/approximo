# How the bounds are derived {#certificates}

[TOC]

Each algorithm returns a bound on the optimum together with its solution. This page shows
why those bounds are valid. All of them come from the same idea: the **LP relaxation** of
the problem and **LP duality**.

## Set cover: lower bounds

### The chain of inequalities

\f[
  \sum_e y_e \;\le\; \mathrm{LP} \;\le\; \mathrm{OPT} \;\le\; \mathrm{value}
\f]

### Step 1: integer program

With \f$x_S = 1\f$ if set \f$S\f$ is chosen:

\f[
  \mathrm{OPT} = \min \sum_S w_S x_S
  \quad\text{s.t.}\quad \sum_{S \ni e} x_S \ge 1 \;\;\forall e,
  \qquad x_S \in \{0, 1\}.
\f]

### Step 2: relaxation, LP <= OPT

Replacing \f$x_S \in \{0,1\}\f$ by \f$x_S \ge 0\f$ keeps every real cover feasible and adds
fractional ones. A minimum over more options can only be smaller, so
\f$\mathrm{LP} \le \mathrm{OPT}\f$.

### Step 3: prices on elements (weak duality)

Give every element a price \f$y_e \ge 0\f$. Multiply each covering constraint by its price
and add them up, then regroup by set:

\f[
  \sum_e y_e \sum_{S \ni e} x_S \;\ge\; \sum_e y_e
  \quad\Longrightarrow\quad
  \sum_S x_S \Big( \sum_{e \in S} y_e \Big) \;\ge\; \sum_e y_e.
\f]

If no set's elements are priced above its weight,

\f[
  \sum_{e \in S} y_e \le w_S \quad \text{for every set } S,
\f]

the left side is at most \f$\sum_S w_S x_S\f$, the cost of \f$x\f$. So *every* cover costs
at least \f$\sum_e y_e\f$, and in particular \f$\mathrm{OPT} \ge \sum_e y_e\f$. Prices
satisfying the rule are a feasible solution of the **dual LP**; the best ones sum to
exactly \f$\mathrm{LP}\f$ (strong duality).

### Step 4: repairing prices by scaling

If prices \f$y \ge 0\f$ break the rule, let

\f[
  \alpha = \max_S \frac{\sum_{e \in S} y_e}{w_S}.
\f]

Dividing all prices by \f$\alpha\f$ makes every set satisfy the rule, so
\f$\sum_e y_e / \alpha\f$ is a valid lower bound. (Elements of zero-weight sets must have
price 0 and are zeroed first.) Both set cover algorithms end with this step.

### Greedy: prices from the run (dual fitting)

When approximo::set_cover::Greedy picks a set \f$S\f$ covering \f$k\f$ new elements, each
of them is charged \f$w_S / k\f$. Every element is charged once, so the prices sum to
exactly greedy's cost, and the bound is \f$\mathrm{cost} / \alpha\f$.

Why \f$\alpha \le H(d)\f$: order the elements of any set \f$S\f$ by when greedy covers them.
Just before the \f$j\f$-th is covered, at least \f$|S| - j + 1\f$ of them are uncovered, so
\f$S\f$ itself was available at cost per new element at most \f$w_S / (|S| - j + 1)\f$.
Greedy picks the cheapest, so that element's price is at most this. Summing over \f$j\f$:

\f[
  \sum_{e \in S} y_e \;\le\; w_S \Big( \tfrac{1}{|S|} + \dots + \tfrac{1}{2} + 1 \Big)
  \;=\; w_S\, H(|S|) \;\le\; w_S\, H(d).
\f]

Hence \f$\mathrm{cost} = \alpha \cdot \mathrm{bound} \le H(d) \cdot \mathrm{OPT}\f$: this is
Chvátal's proof of the guarantee. The library computes the actual \f$\alpha\f$ of the run
instead of the worst case \f$H(d)\f$, which is why the certified ratio is usually much
better than the guarantee.

### LP rounding: prices from the LP solver

approximo::set_cover::LPRounding solves the LP with HiGHS, which also returns the optimal
duals, so \f$\sum_e y_e = \mathrm{LP}\f$. The solver is accurate only up to a tolerance
(a price may be \f$-10^{-12}\f$, or a set may be over by \f$10^{-9}\f$), so the prices are
clamped to \f$\ge 0\f$ and repaired as in step 4. The result is a rigorous bound, equal to
the LP optimum up to rounding.

The LP bound is always at least as strong as greedy's, since the LP's prices are the best
possible ones. It can still be below OPT: on a triangle (vertex cover, unit weights) the LP
is 1.5 while OPT is 2.

## Knapsack: upper bound

Knapsack is a maximization problem, so the certificate is an upper bound
\f$\mathrm{OPT} \le \mathrm{bound}\f$.

Relaxing \f$x_i \in \{0,1\}\f$ to \f$0 \le x_i \le 1\f$ gives the **fractional knapsack**,
whose optimum is at least OPT. Dantzig (1957) showed it is solved greedily: take items by
density \f$v_i / w_i\f$ until one, the *critical item* \f$k\f$, does not fit, then take the
fraction of \f$k\f$ that fills the remaining capacity:

\f[
  \mathrm{OPT} \;\le\; \mathrm{LP} \;=\; \sum_{i < k} v_i + \frac{C - \sum_{i<k} w_i}{w_k}\, v_k .
\f]

approximo::knapsack::Greedy computes this bound in the same pass as its solution. If
every item fits there is no critical item and the bound equals the solution's value, which
is then proven optimal.

The same chain also proves the guarantee: the items before \f$k\f$ are packed by greedy,
and the best single item is worth at least \f$v_k\f$, so the better of the two is at least
\f$\mathrm{LP}/2 \ge \mathrm{OPT}/2\f$.

## Vertex cover: lower bound

The vertex cover LP has a variable per vertex and a constraint \f$x_u + x_v \ge 1\f$ per
edge, so its dual puts a price \f$y_e \ge 0\f$ on each edge, with the rule that the edges
touching any vertex are priced at most 1 in total.

approximo::vertex_cover::Matching prices every edge \f$(u, v)\f$ of its matching \f$M\f$
at \f$\min(w_u, w_v)\f$ (1 when unweighted) and every other edge at 0. Matched edges share
no vertex, so each vertex touches at most one priced edge, priced at most its weight, and
the rule holds: by weak duality \f$\mathrm{OPT} \ge \sum_{(u,v) \in M} \min(w_u, w_v)\f$.
(The direct argument is shorter: a cover needs a different vertex for each matched edge.)

approximo::vertex_cover::LPRounding takes the optimal duals from HiGHS and repairs them
exactly as in set cover step 4 (clamp to \f$\ge 0\f$, zero the edges at zero-weight
vertices, divide by \f$\alpha\f$), giving the LP optimum up to rounding.

## Independent set: upper bound

Independent set is a maximization problem, so the certificate is an upper bound. Its LP
relaxation (\f$x_u + x_v \le 1\f$ per edge) is useless as a bound: \f$x_v = \tfrac12\f$
everywhere is feasible, so the LP is always at least \f$n/2\f$.

approximo::independent_set::Greedy uses a combinatorial bound of the same strength or
better: for a matching \f$M\f$, each matched edge contributes at most one vertex, and each
unmatched vertex at most one, so \f$\mathrm{OPT} \le |M| + (n - 2|M|) = n - |M|\f$.
(This is the clique-cover bound with cliques of size 1 and 2; larger cliques would give
a tighter bound on dense graphs.)
