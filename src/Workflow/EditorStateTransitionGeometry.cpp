#include "Workflow/EditorStateTransitionGeometry.h"

#include "BarPresentation.h"
#include "BoxPlotStats.h"
#include "ChartType.h"
#include "ColorRule.h"
#include "DistributionCurve.h"
#include "EditorState.h"
#include "FunctionRuntime.h"
#include "HeatmapGeometry.h"
#include "HeatmapMatrixLayout.h"
#include "NormalDistributionPresentation.h"
#include "Workflow/FunctionTransitionGeometry.h"
#include "Workflow/StableFunctionSampling.h"
#include "XYDataModel.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace {
const FunctionRuntimeResult& ResolveTransitionFunction(const EditorState& state)
{
    thread_local FunctionRuntimeCache cache;
    FunctionRuntimeRequest request;
    request.inputMode = state.functionInputMode;
    request.expression = state.functionExpression;
    request.piecewise = state.piecewiseFunction;
    request.relationSystem = state.relationSystem;
    request.outputRange = state.functionOutputRange;
    request.sampling.xMin = state.functionXMin;
    request.sampling.xMax = state.functionXMax;
    return cache.Resolve(request);
}

HeatmapMatrixMaterialization MaterializeTransitionHeatmap(
    const EditorState& state)
{
    std::vector<double> source;
    source.reserve(state.data.size());
    for (const auto& point : state.data) source.push_back(point.value);
    return MaterializeHeatmapMatrixByColumns(source,
        state.heatmapColumns > 0
            ? static_cast<std::size_t>(state.heatmapColumns) : 0,
        state.heatmapDefaultValue);
}

std::optional<DataModel::DataSeries> BuildTransitionDataSeries(
    const EditorState& state)
{
    std::vector<double> y;
    y.reserve(state.data.size());
    for (const auto& point : state.data) y.push_back(point.value);
    if (state.xData.mode == XData::Mode::Explicit &&
        XData::ValidateActiveValues(state.xData, state.data.size()))
        return DataModel::BuildXYDataSeries(std::span<const double>(
            state.xData.values.data(), state.data.size()), y);
    return DataModel::BuildOrdinalDataSeries(y);
}
} // namespace

std::optional<Workflow::TransitionGeometryInput>
Workflow::BuildEditorStateTransitionGeometry(const EditorState& state)
{
    using Workflow::TransitionElementGeometry;
    using Workflow::TransitionGeometryInput;
    using Workflow::TransitionPoint2D;
    using Workflow::VisualEndpointKind;

    TransitionGeometryInput result;
    if (state.functionEnabled != 0)
    {
        const FunctionRuntimeResult& runtime = ResolveTransitionFunction(state);
        auto adapted = Workflow::BuildFunctionTransitionGeometry(runtime,
            state.functionColor);
        return adapted.IsReady() ? std::move(adapted.geometry) : std::nullopt;
    }

    if (state.data.empty()) return std::nullopt;
    if (state.chartType == static_cast<int>(ChartType::Heatmap))
    {
        const auto materialized = MaterializeTransitionHeatmap(state);
        if (!materialized.valid || !materialized.matrix.IsValid())
            return std::nullopt;
        const auto cells = BuildHeatmapCells(materialized.matrix,
            {0.0f, 0.0f, 1.0f, 1.0f},
            Colors::FromInt(static_cast<int>(state.heatmapLowColor)),
            Colors::FromInt(static_cast<int>(state.heatmapHighColor)),
            state.heatmapCellSpacing / (std::max)(1, state.width));
        if (cells.empty()) return std::nullopt;
        const auto pack = [](const Color& color)
        {
            const auto channel = [](float value)
            {
                return static_cast<std::uint32_t>(std::lround(
                    (std::clamp)(value, 0.0f, 1.0f) * 255.0f));
            };
            return channel(color.r) << 16 | channel(color.g) << 8 |
                channel(color.b);
        };
        result.elements.reserve(cells.size());
        for (const HeatmapCell& cell : cells)
        {
            const double left = cell.bounds.x;
            const double top = cell.bounds.y;
            const double right = left + cell.bounds.width;
            const double bottom = top + cell.bounds.height;
            result.elements.push_back({{{left, top}, {right, top},
                {right, bottom}, {left, bottom}},
                {(left + right) * .5, (top + bottom) * .5},
                pack(cell.color)});
        }
        result.capabilities = Workflow::DescribeVisualEndpoint(
            VisualEndpointKind::Heatmap, result.elements.size());
        result.capabilities.structurePrimary = materialized.matrix.Rows();
        result.capabilities.structureSecondary = materialized.matrix.Columns();
        return result.IsValid() ? std::optional{std::move(result)}
                                : std::nullopt;
    }
    if (state.chartType == static_cast<int>(ChartType::BoxPlot))
    {
        std::vector<float> values;
        values.reserve(state.data.size());
        for (const auto& item : state.data)
            if (std::isfinite(item.value)) values.push_back(item.value);
        const BoxPlotStats stats = CalculateBoxPlotStats(std::move(values),
            state.boxWhiskerMode == 0 ? BoxWhiskerMode::MinMax
                                      : BoxWhiskerMode::Iqr15);
        if (stats.count == 0) return std::nullopt;
        const double span = (std::max)(
            static_cast<double>(stats.maximum - stats.minimum), 1.0);
        const double low = stats.minimum - span * .1;
        const double high = stats.maximum + span * .1;
        const bool horizontal = state.boxOrientation == 1;
        const auto axis = [&](double value)
        {
            const double ratio = (value - low) / (high - low);
            return horizontal ? ratio : 1.0 - ratio;
        };
        const double center = .5;
        const double half = (std::clamp)(state.boxWidth, .1, .9) * .5;
        const double cap = half * state.boxWhiskerCapSize / .45;
        const double q1 = axis(stats.q1), q3 = axis(stats.q3);
        const double median = axis(stats.median);
        const double lower = axis(stats.lowerWhisker);
        const double upper = axis(stats.upperWhisker);
        const auto point = [&](double along, double across)
        {
            return horizontal ? TransitionPoint2D{along, across}
                              : TransitionPoint2D{across, along};
        };
        const auto addLine = [&](TransitionPoint2D a, TransitionPoint2D b,
            std::uint32_t color)
        {
            constexpr double halfThickness = .004;
            const double dx = b.x - a.x;
            const double dy = b.y - a.y;
            const double length = std::hypot(dx, dy);
            if (!(length > 1.0e-12)) return;
            const double px = -dy / length * halfThickness;
            const double py = dx / length * halfThickness;
            result.elements.push_back({{{a.x + px, a.y + py},
                {b.x + px, b.y + py}, {b.x - px, b.y - py},
                {a.x - px, a.y - py}},
                {(a.x + b.x) * .5, (a.y + b.y) * .5}, color});
        };
        result.elements.push_back({{point(q1, center - half),
            point(q3, center - half), point(q3, center + half),
            point(q1, center + half)}, point((q1 + q3) * .5, center),
            state.boxFillColor});
        addLine(point(median, center - half), point(median, center + half),
            state.boxMedianColor);
        addLine(point(lower, center), point(q1, center),
            state.boxWhiskerColor);
        addLine(point(q3, center), point(upper, center),
            state.boxWhiskerColor);
        addLine(point(lower, center - cap), point(lower, center + cap),
            state.boxWhiskerColor);
        addLine(point(upper, center - cap), point(upper, center + cap),
            state.boxWhiskerColor);
        result.capabilities = Workflow::DescribeVisualEndpoint(
            VisualEndpointKind::BoxPlot, result.elements.size());
        result.capabilities.structurePrimary = 1; // stable v1 component schema
        return result.IsValid() ? std::optional{std::move(result)}
                                : std::nullopt;
    }
    if (state.chartType == static_cast<int>(ChartType::NormalDistribution))
    {
        // A distribution keeps its own semantic identity while exposing one
        // bounded curve representation. Overlay has two simultaneous curves,
        // which this single-curve transition descriptor cannot represent
        // without silently choosing one, so it deliberately fails closed.
        if (state.distributionFitMode == 2) return std::nullopt;
        std::vector<float> observations;
        observations.reserve(state.data.size());
        for (const auto& item : state.data)
        {
            if (!std::isfinite(item.value)) return std::nullopt;
            observations.push_back(static_cast<float>(item.value));
        }
        const auto models = BuildDistributionFitModels(observations,
            StandardDeviationModeFromValue(state.sdMode),
            state.kdeBandwidthMode == 1
                ? KernelDensityBandwidthMode::Explicit
                : KernelDensityBandwidthMode::AutomaticSilverman,
            state.kdeManualBandwidth, state.distributionExtent);
        const FittedDensityCurve curve = state.distributionFitMode == 1
            ? AdaptKernelDensityCurve(models.kdeCurve)
            : AdaptNormalDensityCurve(models.normalCurve);
        if (!curve.valid || curve.samples.size() < 2 ||
            !std::isfinite(curve.domainMinimum) ||
            !std::isfinite(curve.domainMaximum) ||
            !std::isfinite(curve.peakDensity) || curve.peakDensity <= 0.0 ||
            curve.domainMaximum - curve.domainMinimum <= 1.0e-12)
            return std::nullopt;
        result.curve.reserve(curve.samples.size());
        for (const auto& sample : curve.samples)
        {
            if (!std::isfinite(sample.x) || !std::isfinite(sample.density))
                return std::nullopt;
            result.curve.push_back({
                (sample.x - curve.domainMinimum) /
                    (curve.domainMaximum - curve.domainMinimum),
                1.0 - sample.density / curve.peakDensity});
        }
        const auto stableSamples =
            Workflow::BuildStableFunctionTransitionSamples(result.curve);
        if (!stableSamples) return std::nullopt;
        result.curve = *stableSamples;
        const auto peak = std::min_element(result.curve.begin(),
            result.curve.end(), [](TransitionPoint2D left,
                TransitionPoint2D right) { return left.y < right.y; });
        result.elements.push_back({{}, *peak,
            state.distributionFitMode == 1 ? state.kdeCurveColor
                                           : state.distributionCurveColor});
        result.capabilities = Workflow::DescribeVisualEndpoint(
            VisualEndpointKind::NormalDistribution, 1);
        return result.IsValid() ? std::optional{std::move(result)}
                                : std::nullopt;
    }
    std::vector<double> xValues(state.data.size());
    std::vector<double> yValues(state.data.size());
    const bool explicitX = state.xData.mode == XData::Mode::Explicit &&
        XData::ValidateActiveValues(state.xData, state.data.size());
    for (std::size_t index = 0; index < state.data.size(); ++index)
    {
        xValues[index] = explicitX ? state.xData.values[index]
                                   : static_cast<double>(index);
        yValues[index] = state.data[index].value;
        if (!std::isfinite(xValues[index]) || !std::isfinite(yValues[index]))
            return std::nullopt;
    }
    const auto [minimumXIt, maximumXIt] = std::minmax_element(
        xValues.begin(), xValues.end());
    const auto [minimumYIt, maximumYIt] = std::minmax_element(
        yValues.begin(), yValues.end());
    double minimumY = (std::min)(*minimumYIt, 0.0);
    double maximumY = (std::max)(*maximumYIt, 0.0);
    if (maximumY - minimumY <= 1.0e-12)
    {
        minimumY -= .5;
        maximumY += .5;
    }
    const double xSpan = *maximumXIt - *minimumXIt;
    const double ySpan = maximumY - minimumY;
    const auto normalizedX = [&](std::size_t index)
    {
        return xSpan > 1.0e-12
            ? (xValues[index] - *minimumXIt) / xSpan : .5;
    };
    const auto normalizedY = [&](double value)
    {
        return 1.0 - (value - minimumY) / ySpan;
    };
    const auto colorAt = [&](std::size_t index)
    {
        return ColorRules::ResolveDataColor(state.colorRule, state.data, index);
    };

    if (state.chartType == static_cast<int>(ChartType::Polar))
    {
        double total = 0.0;
        double maximum = 0.0;
        for (double value : yValues)
        {
            total += (std::max)(value, 0.0);
            maximum = (std::max)(maximum, (std::max)(value, 0.0));
        }
        if (total <= 1.0e-12 || maximum <= 1.0e-12)
            return std::nullopt;
        constexpr double kTwoPi = 6.28318530717958647692;
        const double direction = state.direction == 0 ? 1.0 : -1.0;
        double angle = state.startAngle * kTwoPi / 360.0;
        const double innerRadius = .45 *
            (std::clamp)(state.innerRadius, 0, 95) / 100.0;
        for (std::size_t index = 0; index < yValues.size(); ++index)
        {
            const double sweep = direction * (state.polarStyle == 0
                ? kTwoPi * (std::max)(yValues[index], 0.0) / total
                : kTwoPi / static_cast<double>(yValues.size()));
            const double outerRadius = state.polarStyle == 0 ? .45 :
                innerRadius + (.45 - innerRadius) *
                    ((std::max)(yValues[index], 0.0) / maximum);
            const int arcSamples = (std::max)(2,
                static_cast<int>(std::ceil(std::abs(sweep) /
                    (kTwoPi / 48.0))));
            TransitionElementGeometry element;
            const double anchorRadius = (innerRadius + outerRadius) * .5;
            element.anchor = {.5 + anchorRadius *
                    std::cos(angle + sweep * .5),
                .5 + anchorRadius * std::sin(angle + sweep * .5)};
            element.color = colorAt(index);
            for (int sample = 0; sample <= arcSamples; ++sample)
            {
                const double theta = angle + sweep * sample / arcSamples;
                element.boundary.push_back({.5 + outerRadius * std::cos(theta),
                    .5 + outerRadius * std::sin(theta)});
            }
            for (int sample = arcSamples; sample >= 0; --sample)
            {
                const double theta = angle + sweep * sample / arcSamples;
                element.boundary.push_back({.5 + innerRadius * std::cos(theta),
                    .5 + innerRadius * std::sin(theta)});
            }
            result.elements.push_back(std::move(element));
            angle += sweep;
        }
        result.capabilities = Workflow::DescribeVisualEndpoint(
            state.polarStyle == 1 ? VisualEndpointKind::Rose
                                  : VisualEndpointKind::Pie,
            result.elements.size());
    }
    else if (state.chartType == static_cast<int>(ChartType::Bar))
    {
        const auto barSeries = BuildTransitionDataSeries(state);
        const auto baselines = barSeries
            ? BarPresentation::BuildBarBaseline(*barSeries,
                state.barBaselineMode, state.customBarBaseline)
            : BarPresentation::BaselineResult{};
        if (!baselines.valid || baselines.baselineValues.size() !=
            yValues.size()) return std::nullopt;
        std::vector<float> barValues;
        barValues.reserve(yValues.size());
        for (const double value : yValues)
            barValues.push_back(static_cast<float>(value));
        const auto domain = BarPresentation::BuildBarScaleDomain(barValues,
            baselines.baselineValues);
        if (!domain.valid || domain.maximum - domain.minimum <= 1.0e-12)
            return std::nullopt;
        const auto normalizedBarY = [&](double value)
        {
            return 1.0 - (value - domain.minimum) /
                (domain.maximum - domain.minimum);
        };
        const double step = state.data.size() > 1
            ? 1.0 / static_cast<double>(state.data.size() - 1) : 1.0;
        const double halfWidth = (std::min)(.40 * step, .20);
        for (std::size_t index = 0; index < state.data.size(); ++index)
        {
            const double x = normalizedX(index);
            const double y = normalizedBarY(yValues[index]);
            const double baseline = normalizedBarY(
                baselines.baselineValues[index]);
            const double left = (std::clamp)(x - halfWidth, 0.0, 1.0);
            const double right = (std::clamp)(x + halfWidth, 0.0, 1.0);
            result.elements.push_back({{{left, baseline},
                {left, y}, {right, y}, {right, baseline}},
                {x, y}, colorAt(index)});
        }
        result.capabilities = Workflow::DescribeVisualEndpoint(
            VisualEndpointKind::Bar, result.elements.size());
    }
    else if (state.chartType == static_cast<int>(ChartType::Line) ||
        state.chartType == static_cast<int>(ChartType::Scatter))
    {
        const bool line = state.chartType == static_cast<int>(ChartType::Line);
        for (std::size_t index = 0; index < state.data.size(); ++index)
        {
            const TransitionPoint2D anchor{normalizedX(index),
                normalizedY(yValues[index])};
            result.elements.push_back({{}, anchor, colorAt(index)});
            if (line) result.curve.push_back(anchor);
        }
        result.capabilities = Workflow::DescribeVisualEndpoint(line
            ? VisualEndpointKind::Line : VisualEndpointKind::Scatter,
            result.elements.size());
    }
    else return std::nullopt;
    return result.IsValid() ? std::optional{std::move(result)} : std::nullopt;
}



