#include "HeatmapChart.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "ChartRenderer.h"
#include "HeatmapGeometry.h"
#include "TextRenderer.h"
#include "Animation/AnimationCapabilities.h"

namespace
{
constexpr float kCategoryLabelSize = 14.0f;
constexpr float kLegendLabelSize = 12.0f;
constexpr float kCategoryGap = 6.0f;
constexpr float kLegendLabelGap = 4.0f;

TextRect ToTextRect(const PlotArea& area)
{
    return {area.x, area.y, area.x + area.width, area.y + area.height};
}
}

void HeatmapChart::SetMatrix(MatrixData matrix)
{
    matrix_ = std::move(matrix);
}

void HeatmapChart::SetGradientColors(
    const Color& lowColor, const Color& highColor)
{
    lowColor_ = lowColor;
    highColor_ = highColor;
}

void HeatmapChart::SetCellSpacing(double spacing)
{
    spacing_ = spacing;
}

void HeatmapChart::SetLabels(HeatmapLabels labels)
{
    labels_ = std::move(labels);
}

void HeatmapChart::SetPresentation(bool valueLabelsEnabled,
    std::uint32_t valueLabelColor, float valueLabelSize,
    bool categoryLabelsEnabled, bool legendEnabled,
    HeatmapLabelTiming labelTiming)
{
    valueLabelsEnabled_ = valueLabelsEnabled;
    valueLabelColor_ = valueLabelColor & 0x00FFFFFFu;
    valueLabelSize_ = std::isfinite(valueLabelSize)
        ? (std::clamp)(valueLabelSize, 6.0f, 72.0f) : 18.0f;
    categoryLabelsEnabled_ = categoryLabelsEnabled;
    legendEnabled_ = legendEnabled;
    labelTiming_ = labelTiming;
}

void HeatmapChart::SetReveal(
    HeatmapRevealPattern pattern, HeatmapRevealTiming timing)
{
    revealPattern_ = pattern;
    revealTiming_ = timing;
}

void HeatmapChart::DrawChart(ChartRenderer& renderer)
{
    ITextRenderBackend* textBackend = renderer.GetTextRenderBackend();
    HeatmapLabels labels = labels_;
    if (labels.rowLabels.size() != matrix_.Rows() ||
        labels.columnLabels.size() != matrix_.Columns())
        labels = GenerateDefaultHeatmapLabels(matrix_.Rows(), matrix_.Columns());

    TextStyle categoryStyle;
    categoryStyle.fontSize = kCategoryLabelSize;
    categoryStyle.color = valueLabelColor_;
    TextStyle legendStyle = categoryStyle;
    legendStyle.fontSize = kLegendLabelSize;
    float maximumRowWidth = 0.0f;
    float maximumColumnWidth = 0.0f;
    float categoryHeight = 0.0f;
    float legendHeight = 0.0f;
    const bool categoryRequested = categoryLabelsEnabled_ && textBackend != nullptr;
    const bool legendRequested = legendEnabled_ && textBackend != nullptr;
    if (categoryRequested)
    {
        for (const std::wstring& label : labels.rowLabels)
        {
            const TextMetrics metrics = textBackend->MeasureText(label, categoryStyle);
            maximumRowWidth = (std::max)(maximumRowWidth, metrics.width);
            categoryHeight = (std::max)(categoryHeight, metrics.height);
        }
        for (const std::wstring& label : labels.columnLabels)
        {
            const TextMetrics metrics = textBackend->MeasureText(label, categoryStyle);
            maximumColumnWidth = (std::max)(maximumColumnWidth, metrics.width);
            categoryHeight = (std::max)(categoryHeight, metrics.height);
        }
    }
    if (legendRequested)
        legendHeight = textBackend->MeasureText(L"-0.00000", legendStyle).height;

    HeatmapPresentationLayout layout = BuildHeatmapPresentationLayout(
        plotArea, categoryRequested, legendRequested,
        maximumRowWidth, categoryHeight, legendHeight);
    bool drawPresentation = layout.valid;
    if (!drawPresentation)
    {
        layout.cellPlot = plotArea;
        layout.valid = true;
    }
    const std::vector<HeatmapCell> cells = BuildHeatmapCells(
        matrix_, layout.cellPlot, lowColor_, highColor_, spacing_);
    const HeatmapRevealState reveal = BuildHeatmapRevealState(
        cells, renderer.GetRenderState().progress, revealPattern_,
        revealTiming_, labelTiming_);
    for (std::size_t index = 0; index < cells.size(); ++index)
    {
        const HeatmapCell& cell = cells[index];
        if (reveal.cellAlpha[index] <= 0.0f) continue;
        Color color = cell.color;
        color.a *= reveal.cellAlpha[index];
        renderer.DrawRectangle(
            cell.bounds.x,
            cell.bounds.y,
            cell.bounds.x + cell.bounds.width,
            cell.bounds.y + cell.bounds.height,
            color);
    }

    const Animation::RenderState& renderState = renderer.GetRenderState();
    const float renderAlpha = renderState.alpha;
    const float annotationAlpha = Animation::ComposeSemanticLayerAlpha(
        1.0f, renderState, Animation::SemanticLayer::Annotation);
    const float regionProgress = Animation::CalculateSemanticLayerProgress(
        renderState, Animation::SemanticLayer::Region);
    const TextRect outerClip = ToTextRect(plotArea);
    const bool drawCategories = drawPresentation && categoryRequested &&
        CanDrawHeatmapCategoryLabels(layout, matrix_.Rows(), matrix_.Columns(),
            maximumColumnWidth, categoryHeight);
    if (drawCategories)
    {
        categoryStyle.renderAlpha = annotationAlpha;
        categoryStyle.clipRect = outerClip;
        categoryStyle.verticalAlignment = TextVerticalAlignment::Middle;
        categoryStyle.horizontalAlignment = TextHorizontalAlignment::Right;
        for (std::size_t row = 0; row < labels.rowLabels.size(); ++row)
            textBackend->DrawFormalText({labels.rowLabels[row],
                GetHeatmapRowLabelAnchor(
                    layout, row, matrix_.Rows(), kCategoryGap),
                categoryStyle});
        categoryStyle.horizontalAlignment = TextHorizontalAlignment::Center;
        categoryStyle.verticalAlignment = TextVerticalAlignment::Bottom;
        for (std::size_t column = 0; column < labels.columnLabels.size(); ++column)
            textBackend->DrawFormalText({labels.columnLabels[column],
                GetHeatmapColumnLabelAnchor(
                    layout, column, matrix_.Columns(), kCategoryGap),
                categoryStyle});
    }

    if (valueLabelsEnabled_ && textBackend != nullptr)
    {
        TextStyle valueStyle;
        valueStyle.fontSize = valueLabelSize_;
        valueStyle.color = valueLabelColor_;
        valueStyle.renderAlpha = renderAlpha;
        valueStyle.horizontalAlignment = TextHorizontalAlignment::Center;
        valueStyle.verticalAlignment = TextVerticalAlignment::Middle;
        for (std::size_t index = 0; index < cells.size(); ++index)
        {
            const HeatmapCell& cell = cells[index];
            if (reveal.labelAlpha[index] <= 0.0f) continue;
            const std::wstring text = FormatHeatmapValue(cell.value);
            if (text.empty()) continue;
            TextMetrics metrics = textBackend->MeasureText(text, valueStyle);
            const std::optional<float> fittedSize = FitHeatmapCellLabelFontSize(
                cell.bounds, metrics.width, metrics.height, valueStyle.fontSize);
            if (!fittedSize) continue;
            TextStyle fittedStyle = valueStyle;
            fittedStyle.fontSize = *fittedSize;
            if (*fittedSize < valueStyle.fontSize)
            {
                metrics = textBackend->MeasureText(text, fittedStyle);
                if (!CanFitHeatmapCellLabel(
                    cell.bounds, metrics.width, metrics.height))
                    continue;
            }
            fittedStyle.clipRect = ToTextRect(cell.bounds);
            fittedStyle.renderAlpha = renderAlpha * reveal.labelAlpha[index];
            textBackend->DrawFormalText({text,
                {cell.bounds.x + cell.bounds.width * 0.5f,
                 cell.bounds.y + cell.bounds.height * 0.5f}, fittedStyle});
        }
    }

    if (drawPresentation && legendRequested)
    {
        const HeatmapLegend legend = BuildHeatmapLegend(
            matrix_, layout.legendBar, lowColor_, highColor_);
        if (legend.valid)
        {
            for (const HeatmapLegendSegment& segment : legend.segments)
            {
                Color color = segment.color;
                color.a *= regionProgress;
                renderer.DrawRectangle(segment.bounds.x, segment.bounds.y,
                    segment.bounds.x + segment.bounds.width,
                    segment.bounds.y + segment.bounds.height, color);
            }
            legendStyle.renderAlpha = annotationAlpha;
            legendStyle.clipRect = outerClip;
            legendStyle.verticalAlignment = TextVerticalAlignment::Top;
            legendStyle.horizontalAlignment = TextHorizontalAlignment::Left;
            const float labelY = layout.legendBar.y +
                layout.legendBar.height + kLegendLabelGap;
            textBackend->DrawFormalText({legend.minimumLabel,
                {layout.legendBar.x, labelY}, legendStyle});
            legendStyle.horizontalAlignment = TextHorizontalAlignment::Right;
            textBackend->DrawFormalText({legend.maximumLabel,
                {layout.legendBar.x + layout.legendBar.width, labelY}, legendStyle});
        }
    }
}
