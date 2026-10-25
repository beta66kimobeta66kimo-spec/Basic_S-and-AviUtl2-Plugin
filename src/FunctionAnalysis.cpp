#include "FunctionAnalysis.h"
#include "MathematicalRelation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
constexpr int kIntegralMaximumDepth = 14;
constexpr int kIntegralPreviewIntervals = 128;

std::optional<double> Value(const EvaluableFunction& function, double x) noexcept
{
    const auto evaluated = function.Evaluate(x);
    return evaluated.valid && std::isfinite(evaluated.value)
        ? std::optional<double>{evaluated.value} : std::nullopt;
}

double StepScale(const EvaluableFunction& function, double x) noexcept
{
    return (std::max)({1.0, std::abs(x),
        (function.DomainMaximum() - function.DomainMinimum()) * 0.01});
}

struct SimpsonState
{
    const EvaluableFunction& function;
    bool valid = true;
};

double AdaptiveSimpson(SimpsonState& state, double a, double b,
    double fa, double fm, double fb, double whole, double tolerance,
    int depth) noexcept
{
    const double middle = (a + b) * 0.5;
    const double leftMiddle = (a + middle) * 0.5;
    const double rightMiddle = (middle + b) * 0.5;
    const auto flm = Value(state.function, leftMiddle);
    const auto frm = Value(state.function, rightMiddle);
    if (!flm || !frm)
    {
        state.valid = false;
        return 0.0;
    }
    const double left = (middle - a) * (fa + 4.0 * *flm + fm) / 6.0;
    const double right = (b - middle) * (fm + 4.0 * *frm + fb) / 6.0;
    const double combined = left + right;
    if (!std::isfinite(combined))
    {
        state.valid = false;
        return 0.0;
    }
    if (depth <= 0 || std::abs(combined - whole) <= 15.0 * tolerance)
        return combined + (combined - whole) / 15.0;
    const double leftResult = AdaptiveSimpson(state, a, middle, fa, *flm,
        fm, left, tolerance * 0.5, depth - 1);
    if (!state.valid) return 0.0;
    const double rightResult = AdaptiveSimpson(state, middle, b, fm, *frm,
        fb, right, tolerance * 0.5, depth - 1);
    return state.valid ? leftResult + rightResult : 0.0;
}
}

std::optional<double> FunctionTangent::Evaluate(double x) const noexcept
{
    if (!valid || !std::isfinite(x)) return std::nullopt;
    const double value = pointY + slope * (x - pointX);
    return std::isfinite(value) ? std::optional<double>{value} : std::nullopt;
}

EvaluableFunction::EvaluableFunction(FunctionExpression::ExpressionAst ast,
    FunctionExpression::VariableIdentifier independentVariable,
    double minimum, double maximum) noexcept
    : ast_(std::move(ast)), independentVariable_(independentVariable),
      minimum_(minimum), maximum_(maximum)
{
}

std::optional<EvaluableFunction> EvaluableFunction::Create(
    std::wstring_view expression, double domainMinimum, double domainMaximum)
{
    if (!std::isfinite(domainMinimum) || !std::isfinite(domainMaximum) ||
        !(domainMaximum > domainMinimum)) return std::nullopt;
    auto relation = Mathematics::ParseMathematicalRelation(expression);
    if (!relation.valid) return std::nullopt;
    const auto projection = Mathematics::TryProjectAsExplicitFunction(
        relation.relation);
    if (!projection) return std::nullopt;
    auto parsed = FunctionExpression::ParseExpression(projection->expression);
    if (!parsed.valid) return std::nullopt;
    return EvaluableFunction(std::move(parsed.ast), projection->kind ==
        Mathematics::ExplicitProjectionKind::YFromX ?
            FunctionExpression::VariableIdentifier::X :
            FunctionExpression::VariableIdentifier::Y,
        domainMinimum, domainMaximum);
}

bool EvaluableFunction::Contains(double x) const noexcept
{
    return std::isfinite(x) && x >= minimum_ && x <= maximum_;
}

FunctionExpression::EvaluationResult EvaluableFunction::Evaluate(
    double x) const noexcept
{
    if (!Contains(x)) return {false, 0.0,
        FunctionExpression::EvaluationError::DomainError};
    FunctionExpression::VariableBindings bindings;
    bindings.Set(independentVariable_, x);
    return FunctionExpression::EvaluateExpression(ast_, bindings);
}

std::optional<double> EvaluableFunction::FirstDerivative(double x) const noexcept
{
    if (!Contains(x)) return std::nullopt;
    const double h = (std::max)(std::cbrt(
        std::numeric_limits<double>::epsilon()) * StepScale(*this, x),
        (maximum_ - minimum_) * 1.0e-9);
    const auto f0 = Value(*this, x);
    if (!f0 || !(h > 0.0)) return std::nullopt;
    if (x - h >= minimum_ && x + h <= maximum_)
    {
        const auto left = Value(*this, x - h);
        const auto right = Value(*this, x + h);
        if (!left || !right) return std::nullopt;
        const double result = (*right - *left) / (2.0 * h);
        return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
    }
    if (x + 2.0 * h <= maximum_)
    {
        const auto f1 = Value(*this, x + h);
        const auto f2 = Value(*this, x + 2.0 * h);
        if (!f1 || !f2) return std::nullopt;
        const double result = (-3.0 * *f0 + 4.0 * *f1 - *f2) / (2.0 * h);
        return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
    }
    if (x - 2.0 * h >= minimum_)
    {
        const auto f1 = Value(*this, x - h);
        const auto f2 = Value(*this, x - 2.0 * h);
        if (!f1 || !f2) return std::nullopt;
        const double result = (3.0 * *f0 - 4.0 * *f1 + *f2) / (2.0 * h);
        return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
    }
    return std::nullopt;
}

std::optional<double> EvaluableFunction::SecondDerivative(double x) const noexcept
{
    if (!Contains(x)) return std::nullopt;
    const double h = (std::max)(std::pow(
        std::numeric_limits<double>::epsilon(), 0.25) * StepScale(*this, x),
        (maximum_ - minimum_) * 1.0e-8);
    const auto f0 = Value(*this, x);
    if (!f0 || !(h > 0.0)) return std::nullopt;
    if (x - h >= minimum_ && x + h <= maximum_)
    {
        const auto left = Value(*this, x - h);
        const auto right = Value(*this, x + h);
        if (!left || !right) return std::nullopt;
        const double result = (*right - 2.0 * *f0 + *left) / (h * h);
        return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
    }
    const bool forward = x + 3.0 * h <= maximum_;
    const bool backward = x - 3.0 * h >= minimum_;
    if (!forward && !backward) return std::nullopt;
    const double direction = forward ? 1.0 : -1.0;
    const auto f1 = Value(*this, x + direction * h);
    const auto f2 = Value(*this, x + direction * 2.0 * h);
    const auto f3 = Value(*this, x + direction * 3.0 * h);
    if (!f1 || !f2 || !f3) return std::nullopt;
    const double result = (2.0 * *f0 - 5.0 * *f1 + 4.0 * *f2 - *f3) /
        (h * h);
    return std::isfinite(result) ? std::optional<double>{result} : std::nullopt;
}

std::optional<double> EvaluableFunction::DefiniteIntegral(
    double a, double b) const noexcept
{
    if (!std::isfinite(a) || !std::isfinite(b) || !Contains(a) ||
        !Contains(b)) return std::nullopt;
    if (a == b) return 0.0;
    const double sign = b < a ? -1.0 : 1.0;
    if (b < a) std::swap(a, b);
    const double middle = (a + b) * 0.5;
    const auto fa = Value(*this, a);
    const auto fm = Value(*this, middle);
    const auto fb = Value(*this, b);
    if (!fa || !fm || !fb) return std::nullopt;
    const double whole = (b - a) * (*fa + 4.0 * *fm + *fb) / 6.0;
    if (!std::isfinite(whole)) return std::nullopt;
    SimpsonState state{*this};
    const double tolerance = 1.0e-8 * (std::max)(1.0, std::abs(whole));
    const double result = AdaptiveSimpson(state, a, b, *fa, *fm, *fb,
        whole, tolerance, kIntegralMaximumDepth);
    return state.valid && std::isfinite(result)
        ? std::optional<double>{result * sign} : std::nullopt;
}

double ClampAnalysisPointToDomain(double x, double minimum,
    double maximum) noexcept
{
    if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
        !(maximum > minimum)) return 0.0;
    if (!std::isfinite(x)) return minimum;
    return (std::clamp)(x, minimum, maximum);
}

bool SetAnalysisPoint(MathematicalAnalysisState& state, double x,
    double minimum, double maximum, AnalysisParameterSource source) noexcept
{
    if (!std::isfinite(x) || !std::isfinite(minimum) ||
        !std::isfinite(maximum) || !(maximum > minimum)) return false;
    state.pointX = ClampAnalysisPointToDomain(x, minimum, maximum);
    state.pointSource = source;
    return true;
}

MathematicalAnalysisResult EvaluateAnalysis(const EvaluableFunction& function,
    const MathematicalAnalysisState& state) noexcept
{
    MathematicalAnalysisResult result;
    result.pointX = ClampAnalysisPointToDomain(state.pointX,
        function.DomainMinimum(), function.DomainMaximum());
    const auto point = function.Evaluate(result.pointX);
    if (point.valid && std::isfinite(point.value))
    {
        result.pointValid = true;
        result.value = point.value;
        result.firstDerivative = function.FirstDerivative(result.pointX);
        result.secondDerivative = function.SecondDerivative(result.pointX);
        if (result.firstDerivative)
            result.tangent = {true, result.pointX, result.value,
                *result.firstDerivative};
    }
    if (!state.integralEnabled) return result;
    result.integralValid = false;
    const auto integral = function.DefiniteIntegral(state.integralA,
        state.integralB);
    if (!integral) return result;
    result.integral = *integral;
    const double start = (std::min)(state.integralA, state.integralB);
    const double end = (std::max)(state.integralA, state.integralB);
    result.integralSamples.reserve(kIntegralPreviewIntervals + 1);
    for (int index = 0; index <= kIntegralPreviewIntervals; ++index)
    {
        const double x = start + (end - start) * index /
            kIntegralPreviewIntervals;
        const auto sample = function.Evaluate(x);
        if (!sample.valid || !std::isfinite(sample.value))
        {
            result.integralSamples.clear();
            return result;
        }
        result.integralSamples.push_back({x, sample.value});
    }
    result.integralValid = true;
    return result;
}
