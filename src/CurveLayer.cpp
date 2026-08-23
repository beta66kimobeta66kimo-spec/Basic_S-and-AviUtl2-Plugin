#include "CurveLayer.h"

#include "Statistics.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
constexpr std::size_t kMinimumSampleCount = 2;
constexpr std::size_t kMaximumSampleCount = 4096;

bool IsFiniteResult(const LinearRegressionResult& regression)
{
    return regression.valid && std::isfinite(regression.intercept) &&
        std::isfinite(regression.slope) && std::isfinite(regression.correlation);
}

double CompensatedSum(const std::vector<double>& values)
{
    double sum = 0.0, correction = 0.0;
    for (const double value : values)
    {
        const double adjusted = value - correction;
        const double next = sum + adjusted;
        correction = (next - sum) - adjusted;
        sum = next;
    }
    return sum;
}

bool SolveHouseholderQr(std::vector<std::vector<double>> matrix,
    std::vector<double> values, std::vector<double>& solution)
{
    const std::size_t rows = matrix.size();
    const std::size_t columns = rows == 0 ? 0 : matrix.front().size();
    if (rows < columns || columns == 0 || values.size() != rows) return false;
    constexpr double rankTolerance = 256.0 * std::numeric_limits<double>::epsilon();
    for (std::size_t column = 0; column < columns; ++column)
    {
        double norm = 0.0;
        for (std::size_t row = column; row < rows; ++row)
            norm = std::hypot(norm, matrix[row][column]);
        if (!(norm > rankTolerance * std::sqrt(static_cast<double>(rows)))) return false;
        const double alpha = matrix[column][column] >= 0.0 ? -norm : norm;
        std::vector<double> reflector(rows - column);
        reflector[0] = matrix[column][column] - alpha;
        for (std::size_t row = column + 1; row < rows; ++row)
            reflector[row - column] = matrix[row][column];
        double reflectorNormSquared = 0.0;
        for (const double value : reflector) reflectorNormSquared += value * value;
        if (!(reflectorNormSquared > 0.0) || !std::isfinite(reflectorNormSquared)) return false;
        const double beta = 2.0 / reflectorNormSquared;
        for (std::size_t target = column; target < columns; ++target)
        {
            double dot = 0.0;
            for (std::size_t row = column; row < rows; ++row)
                dot += reflector[row - column] * matrix[row][target];
            for (std::size_t row = column; row < rows; ++row)
                matrix[row][target] -= beta * reflector[row - column] * dot;
        }
        double valueDot = 0.0;
        for (std::size_t row = column; row < rows; ++row)
            valueDot += reflector[row - column] * values[row];
        for (std::size_t row = column; row < rows; ++row)
            values[row] -= beta * reflector[row - column] * valueDot;
        matrix[column][column] = alpha;
    }
    solution.assign(columns, 0.0);
    for (std::size_t reverse = columns; reverse-- > 0;)
    {
        double residual = values[reverse];
        for (std::size_t column = reverse + 1; column < columns; ++column)
            residual -= matrix[reverse][column] * solution[column];
        if (!std::isfinite(residual) ||
            std::abs(matrix[reverse][reverse]) <= rankTolerance)
            return false;
        solution[reverse] = residual / matrix[reverse][reverse];
        if (!std::isfinite(solution[reverse])) return false;
    }
    return true;
}

double Binomial(int n, int k)
{
    double value = 1.0;
    for (int index = 1; index <= k; ++index)
        value *= static_cast<double>(n - (k - index)) / static_cast<double>(index);
    return value;
}

bool ConvertNormalizedCoefficients(const std::vector<double>& normalized,
    double center, double scale, std::vector<double>& original)
{
    original.assign(normalized.size(), 0.0);
    for (std::size_t power = 0; power < normalized.size(); ++power)
    {
        const double scaled = normalized[power] / std::pow(scale, static_cast<int>(power));
        for (std::size_t xPower = 0; xPower <= power; ++xPower)
        {
            const double term = scaled * Binomial(static_cast<int>(power), static_cast<int>(xPower)) *
                std::pow(-center, static_cast<int>(power - xPower));
            original[xPower] += term;
        }
    }
    return std::all_of(original.begin(), original.end(),
        [](double value) { return std::isfinite(value); });
}

double EvaluateCoefficients(const std::vector<double>& coefficients, double x)
{
    double value = 0.0;
    for (auto coefficient = coefficients.rbegin(); coefficient != coefficients.rend(); ++coefficient)
        value = value * x + *coefficient;
    return value;
}

bool PopulateFitStatistics(const DataModel::DataSeries& series,
    CurveModelMetadata& metadata)
{
    if (series.points.empty() || metadata.coefficients.empty()) return false;
    std::vector<double> observed, errors, totals;
    observed.reserve(series.points.size());
    for (const auto& point : series.points) observed.push_back(point.y);
    const double mean = CompensatedSum(observed) / static_cast<double>(observed.size());
    for (const auto& point : series.points)
    {
        const double predicted = EvaluateCoefficients(metadata.coefficients, point.x);
        if (!std::isfinite(predicted)) return false;
        errors.push_back((point.y - predicted) * (point.y - predicted));
        totals.push_back((point.y - mean) * (point.y - mean));
    }
    const double sse = CompensatedSum(errors), sst = CompensatedSum(totals);
    const double scale = (std::max)(1.0, std::abs(mean));
    const double tolerance = std::numeric_limits<double>::epsilon() * scale *
        scale * static_cast<double>(observed.size());
    metadata.rSquared = sst <= tolerance ? (sse <= tolerance ? 1.0 : 0.0) :
        1.0 - sse / sst;
    metadata.hasRSquared = std::isfinite(metadata.rSquared);
    metadata.observationCount = observed.size();
    metadata.parameterCount = metadata.coefficients.size();
    if (metadata.hasRSquared && metadata.observationCount > metadata.parameterCount)
    {
        const double n = static_cast<double>(metadata.observationCount);
        metadata.adjustedRSquared = 1.0 - (1.0 - metadata.rSquared) *
            (n - 1.0) / (n - static_cast<double>(metadata.parameterCount));
        metadata.hasAdjustedRSquared = std::isfinite(metadata.adjustedRSquared);
    }
    return metadata.hasRSquared;
}
}

CurveResult BuildManualCurve(const DataModel::DataSeries& displaySeries,
    CurveModelKind model, int degree, const std::vector<double>& coefficients,
    std::size_t sampleCount)
{
    CurveResult result;
    result.source = CurveSourceKind::DataFit;
    result.model = model;
    const int activeDegree = model == CurveModelKind::Linear ? 1 : degree;
    if ((model != CurveModelKind::Linear && model != CurveModelKind::Polynomial) ||
        activeDegree < 1 || activeDegree > 5 ||
        !DataModel::ValidateDataSeries(displaySeries) ||
        displaySeries.points.size() < 2 || sampleCount < kMinimumSampleCount ||
        sampleCount > kMaximumSampleCount ||
        coefficients.size() < static_cast<std::size_t>(activeDegree + 1))
        return result;
    result.metadata.coefficients.assign(coefficients.begin(),
        coefficients.begin() + activeDegree + 1);
    if (!std::all_of(result.metadata.coefficients.begin(),
        result.metadata.coefficients.end(), [](double value) { return std::isfinite(value); }))
        return result;
    auto [minimum, maximum] = std::minmax_element(displaySeries.points.begin(),
        displaySeries.points.end(), [](const auto& left, const auto& right)
        { return left.x < right.x; });
    if (!(maximum->x > minimum->x)) return result;
    result.metadata.parameterSource = CurveParameterSource::Manual;
    result.metadata.degree = activeDegree;
    if (!PopulateFitStatistics(displaySeries, result.metadata)) return {};
    result.sampledPoints.reserve(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        const double t = static_cast<double>(index) / static_cast<double>(sampleCount - 1);
        const double x = minimum->x + (maximum->x - minimum->x) * t;
        const double y = EvaluateCoefficients(result.metadata.coefficients, x);
        if (!std::isfinite(y)) return {};
        result.sampledPoints.push_back({x, y});
    }
    result.valid = true;
    return result;
}

CurveResult FitLinearCurve(const DataModel::DataSeries& displaySeries,
    std::size_t sampleCount)
{
    CurveResult result;
    result.source = CurveSourceKind::DataFit;
    result.model = CurveModelKind::Linear;
    if (!DataModel::ValidateDataSeries(displaySeries) ||
        displaySeries.points.size() < 2 || sampleCount < kMinimumSampleCount ||
        sampleCount > kMaximumSampleCount)
        return result;

    const std::vector<double> xValues = [&]
    {
        std::vector<double> values;
        values.reserve(displaySeries.points.size());
        for (const auto& point : displaySeries.points) values.push_back(point.x);
        return values;
    }();
    const std::vector<float> yValues = DataModel::ProjectYValuesToFloat(displaySeries);
    const LinearRegressionResult regression =
        CalculateLinearRegression(xValues, yValues);
    if (!IsFiniteResult(regression)) return result;

    const auto [minimum, maximum] = std::minmax_element(xValues.begin(), xValues.end());
    if (!std::isfinite(*minimum) || !std::isfinite(*maximum) ||
        !(*maximum > *minimum))
        return result;

    result.sampledPoints.reserve(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        const double t = static_cast<double>(index) /
            static_cast<double>(sampleCount - 1);
        const double x = *minimum + (*maximum - *minimum) * t;
        const double y = regression.intercept + regression.slope * x;
        if (!std::isfinite(x) || !std::isfinite(y)) return {};
        result.sampledPoints.push_back({x, y});
    }

    result.metadata.coefficients = {regression.intercept, regression.slope};
    result.metadata.rSquared = (std::clamp)(
        regression.correlation * regression.correlation, 0.0, 1.0);
    result.metadata.observationCount = displaySeries.points.size();
    result.metadata.parameterCount = 2;
    result.metadata.hasRSquared = true;
    if (result.metadata.observationCount > result.metadata.parameterCount)
    {
        const double observations = static_cast<double>(result.metadata.observationCount);
        result.metadata.adjustedRSquared = 1.0 -
            (1.0 - result.metadata.rSquared) * (observations - 1.0) /
            (observations - static_cast<double>(result.metadata.parameterCount));
        result.metadata.hasAdjustedRSquared =
            std::isfinite(result.metadata.adjustedRSquared);
    }
    result.valid = result.sampledPoints.size() == sampleCount;
    return result;
}

CurveResult BuildTrailingMovingAverage(
    const DataModel::DataSeries& displaySeries, std::size_t windowSize)
{
    CurveResult result;
    result.source = CurveSourceKind::Smoothing;
    result.model = CurveModelKind::MovingAverage;
    if (!DataModel::ValidateDataSeries(displaySeries) || windowSize < 2 ||
        windowSize > displaySeries.points.size())
        return result;

    const std::size_t outputCount = displaySeries.points.size() - windowSize + 1;
    result.sampledPoints.reserve(outputCount);
    result.sourceIndices.reserve(outputCount);
    double sum = 0.0;
    for (std::size_t index = 0; index < displaySeries.points.size(); ++index)
    {
        sum += displaySeries.points[index].y;
        if (index >= windowSize) sum -= displaySeries.points[index - windowSize].y;
        if (index + 1 < windowSize) continue;
        const double average = sum / static_cast<double>(windowSize);
        if (!std::isfinite(average)) return {};
        result.sampledPoints.push_back({displaySeries.points[index].x, average});
        result.sourceIndices.push_back(index);
    }
    result.metadata.observationCount = displaySeries.points.size();
    result.valid = !result.sampledPoints.empty() &&
        result.sampledPoints.size() == result.sourceIndices.size();
    return result;
}

CurveResult FitPolynomialCurve(const DataModel::DataSeries& displaySeries,
    int degree, std::size_t sampleCount)
{
    CurveResult result;
    result.source = CurveSourceKind::DataFit;
    result.model = CurveModelKind::Polynomial;
    if (degree < 2 || degree > 5 || !DataModel::ValidateDataSeries(displaySeries) ||
        displaySeries.points.size() < static_cast<std::size_t>(degree + 1) ||
        sampleCount < kMinimumSampleCount || sampleCount > kMaximumSampleCount)
        return result;

    double minimum = displaySeries.points.front().x;
    double maximum = minimum;
    for (const auto& point : displaySeries.points)
    {
        minimum = (std::min)(minimum, point.x);
        maximum = (std::max)(maximum, point.x);
    }
    const double center = minimum + (maximum - minimum) * 0.5;
    const double scale = (maximum - minimum) * 0.5;
    if (!std::isfinite(center) || !std::isfinite(scale) || !(scale > 0.0)) return result;

    const std::size_t parameters = static_cast<std::size_t>(degree + 1);
    std::vector<std::vector<double>> matrix(displaySeries.points.size(),
        std::vector<double>(parameters, 1.0));
    std::vector<double> yValues;
    yValues.reserve(displaySeries.points.size());
    for (std::size_t row = 0; row < displaySeries.points.size(); ++row)
    {
        const double z = (displaySeries.points[row].x - center) / scale;
        for (std::size_t power = 1; power < parameters; ++power)
            matrix[row][power] = matrix[row][power - 1] * z;
        yValues.push_back(displaySeries.points[row].y);
    }
    std::vector<double> normalized;
    if (!SolveHouseholderQr(matrix, yValues, normalized)) return result;
    std::vector<double> original;
    if (!ConvertNormalizedCoefficients(normalized, center, scale, original)) return result;

    const double mean = CompensatedSum(yValues) / static_cast<double>(yValues.size());
    std::vector<double> squaredErrors, squaredTotals;
    squaredErrors.reserve(yValues.size()); squaredTotals.reserve(yValues.size());
    for (std::size_t index = 0; index < yValues.size(); ++index)
    {
        const double z = (displaySeries.points[index].x - center) / scale;
        const double predicted = EvaluateCoefficients(normalized, z);
        if (!std::isfinite(predicted)) return result;
        squaredErrors.push_back((yValues[index] - predicted) * (yValues[index] - predicted));
        squaredTotals.push_back((yValues[index] - mean) * (yValues[index] - mean));
    }
    const double sse = CompensatedSum(squaredErrors);
    const double sst = CompensatedSum(squaredTotals);
    const double scaleForConstant = (std::max)(1.0, std::abs(mean));
    const bool constantY = sst <= std::numeric_limits<double>::epsilon() *
        scaleForConstant * scaleForConstant * static_cast<double>(yValues.size());
    const double rSquared = constantY ? (sse <= std::numeric_limits<double>::epsilon() *
        scaleForConstant * scaleForConstant ? 1.0 : 0.0) :
        (std::clamp)(1.0 - sse / sst, 0.0, 1.0);

    result.metadata.coefficients = std::move(original);
    result.metadata.normalizedCoefficients = std::move(normalized);
    result.metadata.xCenter = center;
    result.metadata.xScale = scale;
    result.metadata.degree = degree;
    result.metadata.rSquared = rSquared;
    result.metadata.hasRSquared = true;
    result.metadata.observationCount = yValues.size();
    result.metadata.parameterCount = parameters;
    if (result.metadata.observationCount > parameters)
    {
        const double n = static_cast<double>(result.metadata.observationCount);
        result.metadata.adjustedRSquared = 1.0 - (1.0 - rSquared) * (n - 1.0) /
            (n - static_cast<double>(parameters));
        result.metadata.hasAdjustedRSquared =
            std::isfinite(result.metadata.adjustedRSquared);
    }
    result.sampledPoints.reserve(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index)
    {
        const double t = static_cast<double>(index) / static_cast<double>(sampleCount - 1);
        const double x = minimum + (maximum - minimum) * t;
        const double z = (x - center) / scale;
        const double y = EvaluateCoefficients(result.metadata.normalizedCoefficients, z);
        if (!std::isfinite(y)) return {};
        result.sampledPoints.push_back({x, y});
    }
    result.valid = true;
    return result;
}

CurveResult BuildCurveLayer(const DataModel::DataSeries& displaySeries,
    const CurveRequest& request)
{
    if (request.fitMode == CurveFitMode::Manual &&
        (request.model == CurveModelKind::Linear ||
         request.model == CurveModelKind::Polynomial))
        return BuildManualCurve(displaySeries, request.model,
            request.polynomialDegree, request.manualCoefficients,
            request.sampleCount);
    if (request.source == CurveSourceKind::DataFit &&
        request.model == CurveModelKind::Linear)
        return FitLinearCurve(displaySeries, request.sampleCount);
    if (request.source == CurveSourceKind::DataFit &&
        request.model == CurveModelKind::Polynomial)
        return FitPolynomialCurve(displaySeries, request.polynomialDegree,
            request.sampleCount);
    if (request.source == CurveSourceKind::Smoothing &&
        request.model == CurveModelKind::MovingAverage)
        return BuildTrailingMovingAverage(displaySeries,
            request.movingAverageWindow);
    return {};
}

std::optional<double> PredictCurveValue(
    const CurveModelMetadata& metadata, double x) noexcept
{
    if (!std::isfinite(x)) return std::nullopt;
    if (!metadata.normalizedCoefficients.empty())
    {
        if (!std::isfinite(metadata.xCenter) || !std::isfinite(metadata.xScale) ||
            !(metadata.xScale > 0.0)) return std::nullopt;
        const double normalizedX = (x - metadata.xCenter) / metadata.xScale;
        const double normalizedValue = EvaluateCoefficients(
            metadata.normalizedCoefficients, normalizedX);
        return std::isfinite(normalizedValue) ?
            std::optional<double>(normalizedValue) : std::nullopt;
    }
    if (metadata.coefficients.empty()) return std::nullopt;
    double value = 0.0;
    for (auto coefficient = metadata.coefficients.rbegin();
        coefficient != metadata.coefficients.rend(); ++coefficient)
    {
        if (!std::isfinite(*coefficient)) return std::nullopt;
        value = value * x + *coefficient;
        if (!std::isfinite(value)) return std::nullopt;
    }
    return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
}

bool SupportsCurveLayer(int chartType) noexcept
{
    return chartType == 1 || chartType == 2; // Line / Scatter.
}

bool IsValidCurveStyle(const CurveStyle& style) noexcept
{
    return (style.color & 0xFF000000u) == 0 && std::isfinite(style.width) &&
        style.width > 0.0 && style.width <= 20.0 &&
        std::isfinite(style.opacity) && style.opacity >= 0.0 &&
        style.opacity <= 100.0;
}
