#pragma once

#include <algorithm>
#include <array>

namespace Standalone
{
struct TransformationDialogRect
{
    int x{};
    int y{};
    int width{};
    int height{};

    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
    [[nodiscard]] constexpr bool IsPositive() const noexcept
    {
        return width > 0 && height > 0;
    }
};

struct TransformationDialogLayout
{
    bool wide{};
    TransformationDialogRect pipelineRegion;
    TransformationDialogRect stepRegion;
    TransformationDialogRect previewRegion;
    TransformationDialogRect footerRegion;
    TransformationDialogRect sourceLabel, sourceControl;
    TransformationDialogRect outputLabel, outputControl;
    TransformationDialogRect steps;
    std::array<TransformationDialogRect, 4> stepActions{};
    std::array<TransformationDialogRect, 4> editorLabels{};
    std::array<TransformationDialogRect, 4> editorControls{};
    TransformationDialogRect addStep, updateStep;
    TransformationDialogRect previewSummary;
    TransformationDialogRect beforeLabel, beforeTable;
    TransformationDialogRect afterLabel, afterTable;
    TransformationDialogRect diagnostic, apply, cancel;
};

[[nodiscard]] inline constexpr int ScaleTransformationDialogPixel(
    int value, int dpi) noexcept
{
    return (value * (dpi > 0 ? dpi : 96) + 48) / 96;
}

[[nodiscard]] inline TransformationDialogLayout ComputeTransformationDialogLayout(
    int clientWidth, int clientHeight, int dpi)
{
    const auto s = [dpi](int v) { return ScaleTransformationDialogPixel(v, dpi); };
    const int margin = s(14), gap = s(8), row = s(28), label = s(94);
    const int header = s(22), footerHeight = s(66);
    const int bodyBottom = (std::max)(margin, clientHeight - margin - footerHeight);
    const int bodyHeight = (std::max)(s(360), bodyBottom - margin);
    TransformationDialogLayout out;
    // At high DPI the work area can constrain the logical height before the
    // width. Prefer the horizontal workspace as soon as its three regions fit.
    out.wide = clientWidth >= s(860);

    if (out.wide)
    {
        const int bodyWidth = (std::max)(s(640), clientWidth - margin * 2 - gap * 2);
        const int leftWidth = (std::max)(s(245), bodyWidth * 27 / 100);
        const int centerWidth = (std::max)(s(270), bodyWidth * 30 / 100);
        out.pipelineRegion = {margin, margin, leftWidth, bodyHeight};
        out.stepRegion = {out.pipelineRegion.Right() + gap, margin, centerWidth, bodyHeight};
        out.previewRegion = {out.stepRegion.Right() + gap, margin,
            (std::max)(s(260), clientWidth - margin - (out.stepRegion.Right() + gap)), bodyHeight};
    }
    else
    {
        const int topHeight = (std::max)(s(240), bodyHeight * 48 / 100);
        const int half = (std::max)(s(260), (clientWidth - margin * 2 - gap) / 2);
        out.pipelineRegion = {margin, margin, half, topHeight};
        out.stepRegion = {margin + half + gap, margin,
            (std::max)(s(260), clientWidth - margin - (margin + half + gap)), topHeight};
        out.previewRegion = {margin, margin + topHeight + gap,
            (std::max)(s(540), clientWidth - margin * 2),
            (std::max)(s(150), bodyBottom - (margin + topHeight + gap))};
    }
    out.footerRegion = {margin, clientHeight - margin - footerHeight + gap,
        (std::max)(s(540), clientWidth - margin * 2), footerHeight - gap};

    auto field = [&](const TransformationDialogRect& region, int index,
        TransformationDialogRect& fieldLabel, TransformationDialogRect& control)
    {
        const int y = region.y + header + index * (row + gap);
        const int labelWidth = (std::min)(label, (std::max)(s(72), region.width / 3));
        fieldLabel = {region.x, y, labelWidth - gap, row};
        control = {region.x + labelWidth, y,
            (std::max)(s(96), region.width - labelWidth), row};
    };
    field(out.pipelineRegion, 0, out.sourceLabel, out.sourceControl);
    field(out.pipelineRegion, 1, out.outputLabel, out.outputControl);
    const int pipelineListTop = out.outputControl.Bottom() + gap;
    const int actionRows = out.pipelineRegion.width < s(340) ? 2 : 1;
    const int actionHeight = actionRows * row + (actionRows - 1) * gap;
    const int actionTop = out.pipelineRegion.Bottom() - actionHeight;
    out.steps = {out.pipelineRegion.x, pipelineListTop, out.pipelineRegion.width,
        (std::max)(s(64), actionTop - gap - pipelineListTop)};
    if (actionRows == 1)
    {
        const int buttonWidth = (out.pipelineRegion.width - gap * 3) / 4;
        for (int i = 0; i < 4; ++i)
            out.stepActions[i] = {out.pipelineRegion.x + i * (buttonWidth + gap),
                actionTop, buttonWidth, row};
    }
    else
    {
        const int buttonWidth = (out.pipelineRegion.width - gap) / 2;
        for (int i = 0; i < 4; ++i)
            out.stepActions[i] = {out.pipelineRegion.x + (i % 2) * (buttonWidth + gap),
                actionTop + (i / 2) * (row + gap), buttonWidth, row};
    }

    for (int i = 0; i < 4; ++i)
        field(out.stepRegion, i, out.editorLabels[i], out.editorControls[i]);
    const int editorButtonTop = out.editorControls.back().Bottom() + gap;
    const int editorButtonWidth = (out.stepRegion.width - gap) / 2;
    out.addStep = {out.stepRegion.x, editorButtonTop, editorButtonWidth, row};
    out.updateStep = {out.stepRegion.x + editorButtonWidth + gap, editorButtonTop,
        editorButtonWidth, row};

    const int previewTop = out.previewRegion.y + header;
    out.previewSummary = {out.previewRegion.x, previewTop, out.previewRegion.width, row};
    const int tableTop = out.previewSummary.Bottom() + gap;
    const int tableAvailable = (std::max)(s(100), out.previewRegion.Bottom() - tableTop);
    const int tableHeight = (std::max)(s(42), (tableAvailable - row * 2 - gap * 3) / 2);
    out.beforeLabel = {out.previewRegion.x, tableTop, out.previewRegion.width, row};
    out.beforeTable = {out.previewRegion.x, out.beforeLabel.Bottom(),
        out.previewRegion.width, tableHeight};
    out.afterLabel = {out.previewRegion.x, out.beforeTable.Bottom() + gap,
        out.previewRegion.width, row};
    out.afterTable = {out.previewRegion.x, out.afterLabel.Bottom(),
        out.previewRegion.width, (std::max)(s(42), out.previewRegion.Bottom() - out.afterLabel.Bottom())};

    const int buttonWidth = s(102);
    out.cancel = {out.footerRegion.Right() - buttonWidth,
        out.footerRegion.Bottom() - row, buttonWidth, row};
    out.apply = {out.cancel.x - gap - buttonWidth, out.cancel.y, buttonWidth, row};
    out.diagnostic = {out.footerRegion.x, out.footerRegion.y,
        (std::max)(s(180), out.apply.x - gap - out.footerRegion.x), out.footerRegion.height};
    return out;
}

[[nodiscard]] inline constexpr bool Overlaps(TransformationDialogRect a,
    TransformationDialogRect b) noexcept
{
    return a.x < b.Right() && b.x < a.Right() &&
        a.y < b.Bottom() && b.y < a.Bottom();
}
}
