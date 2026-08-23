# Function Plotting foundation

Function Plotting is a curve source, not a chart type and not Curve Fitting.
Curve Fitting derives a model from a `DataSeries`; Function Plotting evaluates a
user expression independently. A later sampling gate may convert valid function
values into `CurveResult.sampledPoints` so both sources can share the existing
plot, axes, grid, and `CurveRenderer`.

## Gate A grammar

The parser accepts an expression body (not `f(x)=`) with one lowercase variable,
`x`. Function and constant identifiers are case-insensitive. Whitespace is ignored.

```text
addition       := multiplication (("+" | "-") multiplication)*
multiplication := unary (("*" | "/") unary)*
unary          := ("+" | "-") unary | power
power          := primary ("^" unary)?
primary        := number | "x" | constant
                | function "(" addition ")"
                | "(" addition ")"
```

Power is right-associative. Power binds more tightly than a leading unary sign,
so `-x^2` means `-(x^2)`, while allowing a unary exponent such as `2^-3`.
Implicit multiplication is deliberately unsupported: use `2*x`, `pi*x`, and
`2*sin(x)`.

Numbers support decimal and scientific notation. Constants are `pi`, Unicode
`π`, and Euler's `e`. Unary functions are `sin`, `cos`, `tan`, `asin`, `acos`,
`atan`, `sqrt`, `abs`, `exp`, `ln`, and `log`. `ln` is natural logarithm and
`log` is base 10.

## Real-valued evaluation

The immutable typed AST contains Constant, Variable, Unary, Binary, and
FunctionCall nodes. Parsing is performed once and the same AST may be evaluated
repeatedly for different finite `double` values of `x`.

Evaluation reports deterministic errors rather than throwing. Division by zero,
invalid real domains, overflow, and other non-finite results are distinct.
`0^0` is a domain error and zero to a negative exponent is division by zero.
Negative bases require an integer exponent; no symbolic rational-exponent
recovery is attempted. Finite underflow, including subnormal values, is valid.

## Future gates

Sampling, discontinuity handling, Host fields, UI, and renderer dispatch are not
part of Gate A. Piecewise functions will require a separate condition grammar;
assignments, comparisons, booleans, and ternaries are therefore rejected now.
The AST separates syntax from the current real evaluator, allowing a future
value abstraction (for example complex values) without encoding `double`
evaluation directly into parser actions. Gate A itself remains real-only.

## Gate B sampling and analysis

`FunctionSamplingRequest` defines a finite drawable X range, uniform initial
sample count, adaptive absolute/relative tolerances, hard sample/depth limits,
and bounded numerical-analysis settings. A caller-supplied domain predicate is
reserved for a future condition layer; Gate B does not parse domain syntax.

The sampler evaluates the immutable AST on the initial grid and recursively
compares each actual midpoint with linear interpolation. Refinement uses
`absoluteTolerance + relativeTolerance * max(1, |local values|)`. Midpoints use
`left + (right-left)/2`, and refinement stops at the depth/sample limit or when
double precision cannot represent an interior point.

Drawable output is a vector of typed `FunctionCurveSegment` objects containing
ordered double-precision `CurvePoint` values. Invalid domain values and
finite-sample discontinuity candidates terminate segments; NaN is never used as
a separator. An entirely invalid mathematical domain is a valid request with no
drawable segments.

Vertical asymptotes are bounded numerical candidates. Invalid boundaries,
explosive magnitude, midpoint deviation, relative jump, and local slope growth
trigger narrowing; probes approaching the candidate must show divergent
magnitude. Consequently `sqrt(x)` has a finite domain boundary at zero while
`ln(x)` has a vertical-asymptote candidate there. Duplicate candidates merge.

Horizontal candidates use analysis-only tail probes at geometrically increasing
positive and negative X. Multiple finite values must show shrinking differences
and stable extrapolated limits. Equal left/right limits merge with direction
`Both`; distinct limits remain directional. Constant functions and oscillatory,
linear, polynomial, or divergent tails are rejected. These candidates are
numerical evidence, not symbolic proofs. Gate B does not perform symbolic
algebra or detect oblique asymptotes.

`FunctionCurveGeometry` keeps curve segments and asymptotes separate so a future
renderer can draw solid segment paths and styled reference lines independently.
Gate B adds no renderer, Host state, UI, or asymptote style.
