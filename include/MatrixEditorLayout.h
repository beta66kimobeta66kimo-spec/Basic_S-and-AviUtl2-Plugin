#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace Mathematics
{
struct MatrixEditorRect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    [[nodiscard]] constexpr int Right() const noexcept { return x + width; }
    [[nodiscard]] constexpr int Bottom() const noexcept { return y + height; }
    [[nodiscard]] constexpr bool Contains(const MatrixEditorRect& other) const noexcept
    {
        return other.x >= x && other.y >= y && other.Right() <= Right() &&
            other.Bottom() <= Bottom();
    }
};

struct MatrixEditorLayout
{
    MatrixEditorRect editorBounds;
    MatrixEditorRect labelBounds;
    MatrixEditorRect matrixBounds;
    MatrixEditorRect bodyBounds;
    MatrixEditorRect leftBracketBounds;
    MatrixEditorRect rightBracketBounds;
    MatrixEditorRect rowSelectorBounds;
    MatrixEditorRect columnSelectorBounds;
    std::vector<MatrixEditorRect> cellBounds;
    std::size_t rows = 0;
    std::size_t columns = 0;
    int cellWidth = 0;
    int cellHeight = 0;
    int rowGap = 0;
    int columnGap = 0;
    bool labelWrapped = false;
    bool dimensionSelectors = false;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return rows > 0 && columns > 0 &&
            cellBounds.size() == rows * columns && cellWidth > 0 &&
            cellHeight > 0 && editorBounds.width > 0 &&
            editorBounds.height > 0;
    }

    [[nodiscard]] const MatrixEditorRect& Cell(std::size_t row,
        std::size_t column) const noexcept
    {
        return cellBounds[row * columns + column];
    }
};

[[nodiscard]] inline MatrixEditorLayout CalculateMatrixEditorLayout(
    int left, int top, int availableWidth, int dpi,
    std::size_t rows, std::size_t columns,
    bool includeDimensionSelectors = false) noexcept
{
    MatrixEditorLayout result;
    if (availableWidth <= 0 || rows == 0 || columns == 0) return result;
    const auto scale = [dpi](int value)
    {
        const int safeDpi = dpi > 0 ? dpi : 96;
        return (value * safeDpi + 48) / 96;
    };
    const int labelWidth = scale(58);
    const int labelHeight = scale(28);
    const int labelGap = scale(8);
    const int bracketWidth = scale(12);
    const int bracketPadding = scale(4);
    const int innerGap = scale(8);
    const int preferredCellWidth = scale(92);
    const int minimumCellWidth = scale(48);
    const int cellHeight = scale(28);
    const int rowGap = scale(6);
    const int columnGap = scale(8);
    const int wrapGap = scale(6);
    const int selectorHeight = scale(28);
    const int selectorGap = scale(6);
    const int selectorWidth = scale(68);
    const int contentTop = top + (includeDimensionSelectors
        ? selectorHeight + selectorGap : 0);

    const int fixedMatrixWidth = bracketWidth * 2 + innerGap * 2 +
        columnGap * static_cast<int>(columns - 1);
    const int minimumMatrixWidth = fixedMatrixWidth +
        minimumCellWidth * static_cast<int>(columns);
    const bool inlineLabel = availableWidth >=
        labelWidth + labelGap + minimumMatrixWidth;
    const int availableMatrixWidth = (std::max)(1, availableWidth -
        (inlineLabel ? labelWidth + labelGap : 0));
    const int availableCellWidth = (std::max)(1,
        (availableMatrixWidth - fixedMatrixWidth) /
            static_cast<int>(columns));
    const int cellWidth = (std::min)(preferredCellWidth, availableCellWidth);
    const int matrixWidth = fixedMatrixWidth +
        cellWidth * static_cast<int>(columns);
    const int bodyHeight = cellHeight * static_cast<int>(rows) +
        rowGap * static_cast<int>(rows - 1);
    const int matrixHeight = bodyHeight + bracketPadding * 2;
    const int totalWidth = matrixWidth +
        (inlineLabel ? labelWidth + labelGap : 0);
    const int componentX = left + (std::max)(0, (availableWidth - totalWidth) / 2);
    const int matrixX = componentX +
        (inlineLabel ? labelWidth + labelGap : 0);
    const int matrixY = contentTop +
        (inlineLabel ? 0 : labelHeight + wrapGap);
    const int bodyX = matrixX + bracketWidth + innerGap;
    const int bodyY = matrixY + bracketPadding;
    const int bodyWidth = cellWidth * static_cast<int>(columns) +
        columnGap * static_cast<int>(columns - 1);

    result.rows = rows;
    result.columns = columns;
    result.cellWidth = cellWidth;
    result.cellHeight = cellHeight;
    result.rowGap = rowGap;
    result.columnGap = columnGap;
    result.labelWrapped = !inlineLabel;
    result.bodyBounds = {bodyX, bodyY, bodyWidth, bodyHeight};
    result.leftBracketBounds = {matrixX, matrixY, bracketWidth, matrixHeight};
    result.rightBracketBounds = {result.bodyBounds.Right() + innerGap,
        matrixY, bracketWidth, matrixHeight};
    result.matrixBounds = {matrixX, matrixY, matrixWidth, matrixHeight};
    result.cellBounds.reserve(rows * columns);
    for (std::size_t row = 0; row < rows; ++row)
        for (std::size_t column = 0; column < columns; ++column)
            result.cellBounds.push_back({
                bodyX + static_cast<int>(column) * (cellWidth + columnGap),
                bodyY + static_cast<int>(row) * (cellHeight + rowGap),
                cellWidth, cellHeight});

    if (inlineLabel)
        result.labelBounds = {componentX,
            matrixY + (matrixHeight - labelHeight) / 2,
            labelWidth, labelHeight};
    else
        result.labelBounds = {matrixX, contentTop, matrixWidth, labelHeight};
    result.dimensionSelectors = includeDimensionSelectors;
    if (includeDimensionSelectors)
    {
        result.rowSelectorBounds = {matrixX, top, selectorWidth,
            selectorHeight};
        result.columnSelectorBounds = {
            result.rowSelectorBounds.Right() + selectorGap, top,
            selectorWidth, selectorHeight};
    }
    const int editorTop = includeDimensionSelectors ? top :
        (std::min)(result.labelBounds.y, result.matrixBounds.y);
    const int editorRight = (std::max)({result.labelBounds.Right(),
        result.matrixBounds.Right(), result.rowSelectorBounds.Right(),
        result.columnSelectorBounds.Right()});
    const int editorBottom = (std::max)(result.labelBounds.Bottom(),
        result.matrixBounds.Bottom());
    result.editorBounds = {componentX, editorTop,
        editorRight - componentX, editorBottom - editorTop};
    return result;
}
}
