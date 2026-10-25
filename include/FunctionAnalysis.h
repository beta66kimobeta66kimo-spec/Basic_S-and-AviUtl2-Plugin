#pragma once

#include "FunctionExpression.h"
#include "IntegralDecomposition.h"

#include <optional>
#include <string_view>
#include <vector>

enum class AnalysisParameterSource
{
    Manual,
    Animation,
    Transition
};

struct MathematicalAnalysisState
{
    AnalysisParameterSource pointSource = AnalysisParameterSource::Manual;
    double pointX = 0.0;
    double pointStart = 0.0;
    double pointEnd = 1.0;
    AnalysisParameterSource integralUpperSource =
        AnalysisParameterSource::Manual;
    double integralUpperStart = 0.0;
    double integralUpperEnd = 1.0;
    double animationProgress = 1.0;
    int animationEasing = 0;
    int pointEnabled = 1;
    int tangentEnabled = 1;
    int firstDerivativeEnabled = 1;
    int secondDerivativeEnabled = 1;
    int integralEnabled = 0;
    double integralA = 0.0;
    double integralB = 1.0;
    Mathematics::IntegralDecompositionMode integralDecompositionMode =
        Mathematics::IntegralDecompositionMode::Structural;
    std::vector<double> integralManualSplitPoints;
};

struct FunctionAnalysisSample
{
    double x = 0.0;
    double y = 0.0;
};

struct FunctionTangent
{
    bool valid = false;
    double pointX = 0.0;
    double pointY = 0.0;
    double slope = 0.0;

    [[nodiscard]] std::optional<double> Evaluate(double x) const noexcept;
};

struct MathematicalAnalysisResult
{
    bool pointValid = false;
    double pointX = 0.0;
    double value = 0.0;
    std::optional<double> firstDerivative;
    std::optional<double> secondDerivative;
    FunctionTangent tangent;
    bool integralValid = false;
    double integral = 0.0;
    std::vector<FunctionAnalysisSample> integralSamples;
};

class EvaluableFunction
{
public:
    [[nodiscard]] static std::optional<EvaluableFunction> Create(
        std::wstring_view expression, double domainMinimum,
        double domainMaximum);

    [[nodiscard]] FunctionExpression::EvaluationResult Evaluate(
        double x) const noexcept;
    [[nodiscard]] std::optional<double> FirstDerivative(double x) const noexcept;
    [[nodiscard]] std::optional<double> SecondDerivative(double x) const noexcept;
    [[nodiscard]] std::optional<double> DefiniteIntegral(
        double a, double b) const noexcept;
    [[nodiscard]] bool Contains(double x) const noexcept;
    [[nodiscard]] double DomainMinimum() const noexcept { return minimum_; }
    [[nodiscard]] double DomainMaximum() const noexcept { return maximum_; }

private:
    EvaluableFunction(FunctionExpression::ExpressionAst ast,
        FunctionExpression::VariableIdentifier independentVariable,
        double minimum, double maximum) noexcept;

    FunctionExpression::ExpressionAst ast_;
    FunctionExpression::VariableIdentifier independentVariable_ =
        FunctionExpression::VariableIdentifier::X;
    double minimum_ = 0.0;
    double maximum_ = 0.0;
};

[[nodiscard]] double ClampAnalysisPointToDomain(double x,
    double minimum, double maximum) noexcept;
[[nodiscard]] bool SetAnalysisPoint(MathematicalAnalysisState& state,
    double x, double minimum, double maximum,
    AnalysisParameterSource source = AnalysisParameterSource::Manual) noexcept;

// Pure and deliberately time-source independent. Gate B supplies Manual
// parameters; future Animation/Transition sources may feed the same state.
[[nodiscard]] MathematicalAnalysisResult EvaluateAnalysis(
    const EvaluableFunction& function,
    const MathematicalAnalysisState& state) noexcept;
