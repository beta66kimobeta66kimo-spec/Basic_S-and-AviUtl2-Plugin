#pragma once

#include "Animation/AnimationTypes.h"
#include "RegressionResidualBand.h"

#include <string>
#include <vector>

struct RegressionPresentationState
{
    LinearRegressionResult fit;
    ResidualSpreadResult residualSpread;
    RegressionOutlierClassification classification;
    std::vector<bool> outlierFlags;
    double threshold = 0.0;
};

RegressionPresentationState BuildRegressionPresentationState(
    const std::vector<double>& xValues, const std::vector<float>& yValues,
    double thresholdMultiplier, std::size_t displayPointCount);
RegressionPresentationState BuildRegressionPresentationState(
    const LinearRegressionResult& fit, double thresholdMultiplier,
    std::size_t displayPointCount);

struct AnimatedRegressionVisibility
{
    bool visible = false;
    double logicalLeft = 0.0;
    double logicalRight = 0.0;
    float screenLeft = 0.0f;
    float screenRight = 0.0f;
    float overlayAlpha = 1.0f;
    float annotationAlpha = 1.0f;
};

AnimatedRegressionVisibility BuildAnimatedRegressionVisibility(
    const Animation::RenderState& renderState, double logicalLeft,
    double logicalRight, float screenLeft, float screenRight) noexcept;

struct RegressionInfoOptions
{
    bool showFormula = false;
    bool showRSquared = false;
};

std::wstring FormatRegressionFormula(const LinearRegressionResult& fit);
std::wstring FormatRegressionRSquared(const LinearRegressionResult& fit);
std::vector<std::wstring> BuildRegressionInfoLines(
    const LinearRegressionResult& fit, const RegressionInfoOptions& options);
