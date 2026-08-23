#pragma once

#include "XYDataModel.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

enum class CurveSourceKind
{
    DataFit,
    Smoothing,
    Function
};

enum class CurveModelKind
{
    None,
    Linear,
    Polynomial,
    MovingAverage
};

enum class CurveFitMode
{
    Automatic = 0,
    Manual = 1
};

enum class CurveParameterSource
{
    Estimated,
    Manual
};

struct CurvePoint
{
    double x = 0.0;
    double y = 0.0;
};

// Coefficients use ascending power order.  A linear model is [intercept,
// slope], leaving the representation compatible with polynomial models.
struct CurveModelMetadata
{
    CurveParameterSource parameterSource = CurveParameterSource::Estimated;
    std::vector<double> coefficients;
    // Stable evaluation form for fitted polynomials: z=(x-center)/scale.
    // Public coefficients above remain the original-X equation contract.
    std::vector<double> normalizedCoefficients;
    double xCenter = 0.0;
    double xScale = 1.0;
    int degree = 0;
    double rSquared = 0.0;
    double adjustedRSquared = 0.0;
    std::size_t observationCount = 0;
    std::size_t parameterCount = 0;
    bool hasRSquared = false;
    bool hasAdjustedRSquared = false;
};

struct CurveStyle
{
    std::uint32_t color = 0x003769B9; // Internal 0x00RRGGBB.
    double width = 2.0;
    double opacity = 100.0;
};

struct CurveResult
{
    bool valid = false;
    CurveSourceKind source = CurveSourceKind::DataFit;
    CurveModelKind model = CurveModelKind::None;
    std::vector<CurvePoint> sampledPoints;
    CurveModelMetadata metadata;

    // For smoothing output, each point maps to the ending observation of its
    // trailing source window.  Data-fit curves have no per-sample identity.
    std::vector<std::size_t> sourceIndices;
};

struct CurveRequest
{
    CurveSourceKind source = CurveSourceKind::DataFit;
    CurveModelKind model = CurveModelKind::None;
    std::size_t sampleCount = 128;
    std::size_t movingAverageWindow = 3;
    int polynomialDegree = 2;
    CurveFitMode fitMode = CurveFitMode::Automatic;
    // Ascending powers: a0 + a1*x + ... + a5*x^5.  Higher latent
    // coefficients are retained when the active polynomial degree decreases.
    std::vector<double> manualCoefficients{0.0, 1.0, 0.0, 0.0, 0.0, 0.0};
};

// Curve fitting consumes the transformed Display DataSeries, never the raw
// Host rows. Function is reserved for the future expression evaluator and is
// deliberately rejected by this data-dependent factory.
CurveResult BuildCurveLayer(const DataModel::DataSeries& displaySeries,
    const CurveRequest& request);

CurveResult FitLinearCurve(const DataModel::DataSeries& displaySeries,
    std::size_t sampleCount = 128);

CurveResult FitPolynomialCurve(const DataModel::DataSeries& displaySeries,
    int degree, std::size_t sampleCount = 128);

CurveResult BuildManualCurve(const DataModel::DataSeries& displaySeries,
    CurveModelKind model, int degree, const std::vector<double>& coefficients,
    std::size_t sampleCount = 128);

CurveResult BuildTrailingMovingAverage(
    const DataModel::DataSeries& displaySeries, std::size_t windowSize = 3);

std::optional<double> PredictCurveValue(
    const CurveModelMetadata& metadata, double x) noexcept;

bool SupportsCurveLayer(int chartType) noexcept;
bool IsValidCurveStyle(const CurveStyle& style) noexcept;
