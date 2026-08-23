#include "NormalDistributionChart.h"

#include "ChartRenderer.h"
#include "NormalDistributionGeometry.h"
#include "NormalDistributionPresentation.h"
#include "TextRenderer.h"

#include <cmath>
#include <format>

namespace
{
constexpr std::uint32_t kKdeBoundaryColor = 0x00A93A50;

void FillDensityRegions(ChartRenderer& renderer,
    const FittedDensityPlotGeometry& geometry, std::uint32_t color,
    float opacity, float alpha)
{
    for (const auto& region : geometry.regions)
    {
        const Color fill = DistributionColor(color, opacity, alpha);
        for (std::size_t index = 1; index + 1 < region.polygon.size(); ++index)
            renderer.DrawTriangle(region.polygon[0].x, region.polygon[0].y,
                region.polygon[index].x, region.polygon[index].y,
                region.polygon[index + 1].x, region.polygon[index + 1].y, fill);
    }
}

void DrawDensityCurve(ChartRenderer& renderer,
    const FittedDensityPlotGeometry& geometry, float width,
    std::uint32_t color, float alpha)
{
    for (std::size_t index = 1; index < geometry.curvePoints.size(); ++index)
        renderer.DrawLine(geometry.curvePoints[index - 1].x,
            geometry.curvePoints[index - 1].y, geometry.curvePoints[index].x,
            geometry.curvePoints[index].y, width,
            DistributionColor(color, 100.0f, alpha));
}

float MapDensityX(double value, const DensityDisplayScale& scale,
    const PlotArea& plotArea)
{
    return plotArea.x + static_cast<float>((value - scale.domainMinimum) /
        (scale.domainMaximum - scale.domainMinimum)) * plotArea.width;
}

void DrawSharedFittedDistribution(ChartRenderer& renderer,
    const PlotArea& plotArea, const NormalDistributionParameters& normalParameters,
    const KernelDensityEstimateResult& kdeEstimate,
    DistributionDisplayMode displayMode, const NormalDistributionStyle& style,
    const KdeDistributionStyle& kdeStyle)
{
    DistributionFitModels models;
    models.normalParameters = normalParameters;
    models.normalCurve = BuildNormalDistributionCurve(normalParameters,
        kNormalDistributionDefaultSegments, style.extent);
    models.kdeEstimate = kdeEstimate;
    models.kdeCurve = SampleKernelDensity(kdeEstimate);
    models.observations.values = kdeEstimate.observations;
    const auto presentation = BuildDistributionPresentationState(models,
        displayMode, style.intervalFillEnabled, kdeStyle,
        renderer.GetRenderState());
    if (!presentation.valid) return;
    const bool showNormal = presentation.normalCurve.valid;
    const bool showKde = presentation.kdeCurve.valid;
    const auto normalGeometry = showNormal
        ? BuildFittedDensityPlotGeometry(presentation.normalCurve,
            presentation.normalRegions, presentation.scale, plotArea)
        : FittedDensityPlotGeometry{};
    const auto kdeGeometry = showKde
        ? BuildFittedDensityPlotGeometry(presentation.kdeCurve,
            presentation.kdeRegions, presentation.scale, plotArea)
        : FittedDensityPlotGeometry{};
    if ((showNormal && !normalGeometry.valid) || (showKde && !kdeGeometry.valid)) return;

    const float alpha = renderer.GetRenderState().alpha;
    const float baselineY = showKde ? kdeGeometry.baselineY : normalGeometry.baselineY;
    // Shared formal order: region fills, baseline, references, Normal, KDE.
    if (showNormal && style.intervalFillEnabled)
        FillDensityRegions(renderer, normalGeometry, style.intervalColor,
            style.intervalOpacity, alpha);
    if (showKde && kdeStyle.quantileRegionsEnabled)
        FillDensityRegions(renderer, kdeGeometry, kdeStyle.regionColor,
            kdeStyle.regionOpacity, alpha);
    if (style.baselineEnabled)
        renderer.DrawLine(MapDensityX(presentation.visibility.left,
                presentation.scale, plotArea), baselineY,
            MapDensityX(presentation.visibility.right,
                presentation.scale, plotArea), baselineY,
            style.baselineWidth,
            DistributionColor(style.baselineColor, 100.0f, alpha));

    if (showNormal && style.sigmaBoundariesEnabled)
        for (int sigma = -3; sigma <= 3; ++sigma)
        {
            if (sigma == 0) continue;
            const double value = normalParameters.mean +
                sigma * normalParameters.standardDeviation;
            const float x = MapDensityX(value, presentation.scale, plotArea);
            if (value >= presentation.visibility.left &&
                value <= presentation.visibility.right)
                renderer.DrawLine(x, plotArea.y, x, baselineY,
                    style.sigmaBoundaryWidth,
                    DistributionColor(style.sigmaBoundaryColor, 45.0f, alpha));
        }
    if (showNormal && style.meanLineEnabled &&
        normalParameters.mean >= presentation.visibility.left &&
        normalParameters.mean <= presentation.visibility.right)
    {
        const float x = MapDensityX(normalParameters.mean,
            presentation.scale, plotArea);
        renderer.DrawLine(x, plotArea.y, x, baselineY, style.meanLineWidth,
            DistributionColor(style.meanLineColor, 100.0f, alpha));
    }
    if (showKde && kdeStyle.quantileBoundariesEnabled &&
        presentation.quantiles.valid)
    {
        const DistributionReferenceBoundary references[] = {
            presentation.quantiles.lower95, presentation.quantiles.firstQuartile,
            presentation.quantiles.median, presentation.quantiles.thirdQuartile,
            presentation.quantiles.upper95};
        for (std::size_t index = 0; index < 5; ++index)
        {
            if (references[index].x < presentation.visibility.left ||
                references[index].x > presentation.visibility.right) continue;
            const float x = MapDensityX(references[index].x,
                presentation.scale, plotArea);
            renderer.DrawLine(x, plotArea.y, x, baselineY,
                index == 2 ? 1.5f : 1.0f,
                DistributionColor(kKdeBoundaryColor,
                    index == 2 ? 100.0f : 50.0f, alpha));
        }
    }
    if (showNormal)
        DrawDensityCurve(renderer, normalGeometry, style.curveWidth,
            style.curveColor, alpha);
    if (showKde)
        DrawDensityCurve(renderer, kdeGeometry, kdeStyle.curveWidth,
            kdeStyle.curveColor, alpha);

    if (showNormal && style.sigmaLabelsEnabled)
    {
        ITextRenderBackend* text = renderer.GetTextRenderBackend();
        if (text != nullptr)
        {
            static const wchar_t* notation[] = {L"-3\u03c3", L"-2\u03c3", L"-1\u03c3",
                L"\u03bc", L"+1\u03c3", L"+2\u03c3", L"+3\u03c3"};
            TextStyle labelStyle;
            labelStyle.fontSize = 11.0f; labelStyle.color = style.curveColor;
            labelStyle.renderAlpha = alpha;
            labelStyle.horizontalAlignment = TextHorizontalAlignment::Center;
            labelStyle.verticalAlignment = TextVerticalAlignment::Top;
            labelStyle.clipRect = {plotArea.x, plotArea.y,
                plotArea.x + plotArea.width, plotArea.y + plotArea.height};
            for (int sigma = -3; sigma <= 3; ++sigma)
            {
                const double value = normalParameters.mean +
                    sigma * normalParameters.standardDeviation;
                if (value < presentation.visibility.left ||
                    value > presentation.visibility.right) continue;
                text->DrawFormalText({std::format(L"{} {:.3g}", notation[sigma + 3], value),
                    {MapDensityX(value, presentation.scale, plotArea), baselineY - 17.0f},
                    labelStyle});
            }
        }
    }
    if (showNormal && style.percentageLabelsEnabled)
    {
        ITextRenderBackend* text = renderer.GetTextRenderBackend();
        if (text != nullptr)
        {
            TextStyle labelStyle;
            labelStyle.fontSize = 11.0f; labelStyle.color = style.curveColor;
            labelStyle.renderAlpha = alpha;
            labelStyle.horizontalAlignment = TextHorizontalAlignment::Center;
            labelStyle.verticalAlignment = TextVerticalAlignment::Top;
            labelStyle.clipRect = {plotArea.x, plotArea.y,
                plotArea.x + plotArea.width, plotArea.y + plotArea.height};
            if (style.percentageDisplay == DistributionPercentageDisplayMode::Cumulative)
            {
                const wchar_t* labels[] = {L"68.27%", L"95.45%", L"99.73%"};
                for (int sigma = 1; sigma <= 3; ++sigma)
                {
                    const double left = normalParameters.mean - sigma * normalParameters.standardDeviation;
                    const double right = normalParameters.mean + sigma * normalParameters.standardDeviation;
                    if (left >= presentation.visibility.left && right <= presentation.visibility.right)
                        text->DrawFormalText({labels[sigma - 1],
                            {(MapDensityX(left, presentation.scale, plotArea) +
                              MapDensityX(right, presentation.scale, plotArea)) * .5f,
                              plotArea.y + 8.0f + 15.0f * (sigma - 1)}, labelStyle});
                }
            }
            else for (const auto& region : normalGeometry.regions)
            {
                if (region.polygon.size() < 4) continue;
                text->DrawFormalText({std::format(L"{:.3g}%", region.semanticProbability * 100.0),
                    {(region.polygon.front().x + region.polygon.back().x) * .5f,
                        plotArea.y + 8.0f}, labelStyle});
            }
        }
    }

    if (showKde && kdeStyle.quantileLabelsEnabled &&
        presentation.quantiles.valid)
    {
        ITextRenderBackend* text = renderer.GetTextRenderBackend();
        if (text != nullptr)
        {
            const DistributionReferenceBoundary references[] = {
                presentation.quantiles.lower95, presentation.quantiles.firstQuartile,
                presentation.quantiles.median, presentation.quantiles.thirdQuartile,
                presentation.quantiles.upper95};
            const wchar_t* labels[] = {L"Q2.5", L"Q25", L"Median", L"Q75", L"Q97.5"};
            TextStyle labelStyle;
            labelStyle.fontSize = 11.0f;
            labelStyle.color = kdeStyle.curveColor;
            labelStyle.renderAlpha = alpha;
            labelStyle.horizontalAlignment = TextHorizontalAlignment::Center;
            labelStyle.verticalAlignment = TextVerticalAlignment::Top;
            labelStyle.clipRect = {plotArea.x, plotArea.y,
                plotArea.x + plotArea.width, plotArea.y + plotArea.height};
            for (std::size_t index = 0; index < 5; ++index)
                if (references[index].x >= presentation.visibility.left &&
                    references[index].x <= presentation.visibility.right)
                    text->DrawFormalText({labels[index],
                        {MapDensityX(references[index].x, presentation.scale,
                            plotArea), baselineY - 17.0f}, labelStyle});
        }
    }
}
}

void NormalDistributionChart::SetParameters(
    const NormalDistributionParameters& value)
{
    parameters = value;
}

void NormalDistributionChart::SetKernelDensityEstimate(
    const KernelDensityEstimateResult& value)
{
    kdeEstimate = value;
}

void NormalDistributionChart::SetDistributionDisplayMode(
    DistributionDisplayMode value)
{
    displayMode = value;
}

void NormalDistributionChart::SetStyle(const NormalDistributionStyle& value)
{
    style = value;
}

void NormalDistributionChart::SetKdeStyle(const KdeDistributionStyle& value)
{
    kdeStyle = value;
}

void NormalDistributionChart::DrawChart(ChartRenderer& renderer)
{
    // The production ChartType 6 default remains this class's original Normal
    // path. Gate C may select the static KDE/overlay paths through this API.
    if (displayMode != DistributionDisplayMode::Normal)
    {
        DrawSharedFittedDistribution(renderer, plotArea, parameters, kdeEstimate,
            displayMode, style, kdeStyle);
        return;
    }
    const NormalDistributionCurve curve = BuildNormalDistributionCurve(parameters,
        kNormalDistributionDefaultSegments, style.extent);
    const NormalDistributionGeometry geometry =
        BuildNormalDistributionGeometry(parameters, curve, plotArea);
    if (!geometry.valid) return;
    const auto visibility = BuildAnimatedDistributionVisibility(
        geometry.curvePoints.front().x, geometry.curvePoints.back().x,
        geometry.meanX, renderer.GetRenderState());
    const auto visible = BuildVisibleNormalDistributionGeometry(geometry, visibility);
    if (!visible.valid) return;
    const float alpha = renderer.GetRenderState().alpha;

    // Background is drawn by Chart. The distribution's semantic draw order is:
    // interval fills, baseline, sigma/mean references, then the curve.
    if (style.intervalFillEnabled) for (const auto& region : visible.intervalRegions)
    {
        const Color fill = DistributionIntervalColor(style, region, alpha);
        const auto& polygon = region.polygon;
        for (std::size_t index = 1; index + 1 < polygon.size(); ++index)
            renderer.DrawTriangle(polygon[0].x, polygon[0].y,
                polygon[index].x, polygon[index].y,
                polygon[index + 1].x, polygon[index + 1].y, fill);
    }

    if (style.baselineEnabled)
        renderer.DrawLine(visible.visibility.left, geometry.baselineY,
            visible.visibility.right, geometry.baselineY, style.baselineWidth,
            DistributionColor(style.baselineColor, 100, alpha));
    if (style.sigmaBoundariesEnabled)
      for (std::size_t index = 0; index < geometry.sigmaBoundaryX.size(); ++index)
    {
        if (index == 3) continue;
        if (geometry.sigmaBoundaryX[index] < visible.visibility.left ||
            geometry.sigmaBoundaryX[index] > visible.visibility.right) continue;
        renderer.DrawLine(geometry.sigmaBoundaryX[index], plotArea.y,
            geometry.sigmaBoundaryX[index], geometry.baselineY,
            style.sigmaBoundaryWidth,
            DistributionColor(style.sigmaBoundaryColor, 45, alpha));
    }
    if (style.meanLineEnabled && geometry.meanX >= visible.visibility.left &&
        geometry.meanX <= visible.visibility.right)
        renderer.DrawLine(geometry.meanX, plotArea.y, geometry.meanX,
            geometry.baselineY, style.meanLineWidth,
            DistributionColor(style.meanLineColor, 100, alpha));
    for (std::size_t index = 1; index < visible.curvePoints.size(); ++index)
    {
        const auto& previous = visible.curvePoints[index - 1];
        const auto& current = visible.curvePoints[index];
        renderer.DrawLine(previous.x, previous.y, current.x, current.y,
            style.curveWidth, DistributionColor(style.curveColor, 100, alpha));
    }

    ITextRenderBackend* text = renderer.GetTextRenderBackend();
    if (text == nullptr) return;
    TextStyle labelStyle;
    labelStyle.fontSize = 12.0f;
    labelStyle.color = style.curveColor;
    labelStyle.renderAlpha = alpha;
    labelStyle.horizontalAlignment = TextHorizontalAlignment::Center;
    labelStyle.verticalAlignment = TextVerticalAlignment::Top;
    labelStyle.clipRect = {plotArea.x, plotArea.y,
        plotArea.x + plotArea.width, plotArea.y + plotArea.height};
    if (style.sigmaLabelsEnabled)
    {
        static const wchar_t* notation[] = {L"-3\u03c3", L"-2\u03c3", L"-1\u03c3", L"\u03bc", L"+1\u03c3", L"+2\u03c3", L"+3\u03c3"};
        for (std::size_t index = 0; index < geometry.sigmaBoundaryX.size(); ++index)
            if (geometry.sigmaBoundaryX[index] >= visible.visibility.left &&
                geometry.sigmaBoundaryX[index] <= visible.visibility.right)
            {
                const int sigma = static_cast<int>(index) - 3;
                const std::wstring label = std::format(L"{} {:.3g}", notation[index],
                    parameters.mean + sigma * parameters.standardDeviation);
                text->DrawFormalText({label,
                    {geometry.sigmaBoundaryX[index], geometry.baselineY - 18.0f}, labelStyle});
            }
    }
    if (style.percentageLabelsEnabled)
    {
        const auto metadata = GetNormalDistributionPercentageMetadata();
        if (style.percentageDisplay == DistributionPercentageDisplayMode::Cumulative)
        {
            const wchar_t* labels[] = {L"68.27%", L"95.45%", L"99.73%"};
            (void)metadata;
            for (int sigma = 1; sigma <= 3; ++sigma)
            {
                const float leftX = geometry.sigmaBoundaryX[3 - sigma];
                const float rightX = geometry.sigmaBoundaryX[3 + sigma];
                if (leftX >= visible.visibility.left && rightX <= visible.visibility.right)
                    text->DrawFormalText({labels[sigma - 1],
                        {(leftX + rightX) * 0.5f, plotArea.y + 8.0f + 16.0f * (sigma - 1)}, labelStyle});
            }
        }
        else
        {
            for (const auto& region : visible.intervalRegions)
            {
                if (region.polygon.size() < 3) continue;
                float minX = region.polygon.front().x, maxX = minX;
                for (const auto& p : region.polygon) { minX = (std::min)(minX,p.x); maxX=(std::max)(maxX,p.x); }
                const std::wstring label = std::format(L"{:.3g}%", region.theoreticalPercentage);
                text->DrawFormalText({label, {(minX + maxX) * .5f, plotArea.y + 8.0f}, labelStyle});
            }
        }
    }
}
