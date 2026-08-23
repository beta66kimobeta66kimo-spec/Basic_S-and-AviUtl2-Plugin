#include "HeatmapGeometry.h"
#include "HeatmapPresentation.h"
#include "HeatmapValueMapping.h"
#include "MatrixData.h"
#include "HeatmapMatrixLayout.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
void Require(bool condition, std::string_view message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

bool Near(double left, double right, double epsilon = 1.0e-6)
{
    return std::abs(left - right) <= epsilon;
}

void TestMatrixIndexingAndValidity()
{
    const MatrixData matrix(2, 3, {1, 2, 3, 4, 5, 6});
    Require(matrix.IsValid(), "2x3 matrix is structurally valid");
    Require(matrix.ValueCount() == 6, "value count is preserved");
    Require(matrix.ValueAt(0, 0) == 1.0 && matrix.ValueAt(0, 2) == 3.0 &&
        matrix.ValueAt(1, 0) == 4.0 && matrix.ValueAt(1, 2) == 6.0,
        "lookup follows row-major indexing");
    Require(!matrix.ValueAt(2, 0) && !matrix.ValueAt(0, 3),
        "out-of-range lookup fails safely");
    Require(!MatrixData{}.IsValid(), "empty matrix is invalid");
    Require(!MatrixData(0, 3, {}).IsValid(), "zero rows are invalid");
    Require(!MatrixData(2, 0, {}).IsValid(), "zero columns are invalid");
    Require(!MatrixData(2, 3, {1, 2, 3}).IsValid(),
        "dimension/value mismatch is invalid");
}

void TestRangeAndNormalization()
{
    HeatmapRange range = CalculateHeatmapRange(
        MatrixData(1, 3, {10.0, 20.0, 30.0}));
    Require(range.valid && range.hasSpan && range.minimum == 10.0 &&
        range.maximum == 30.0, "positive range is calculated");
    Require(Near(*NormalizeHeatmapValue(range, 10.0), 0.0) &&
        Near(*NormalizeHeatmapValue(range, 20.0), 0.5) &&
        Near(*NormalizeHeatmapValue(range, 30.0), 1.0),
        "range endpoints and midpoint normalize deterministically");

    range = CalculateHeatmapRange(MatrixData(1, 3, {-8.0, 0.0, 12.0}));
    Require(range.valid && range.minimum == -8.0 && range.maximum == 12.0,
        "mixed negative/positive range is calculated");

    range = CalculateHeatmapRange(MatrixData(2, 2, {7.0, 7.0, 7.0, 7.0}));
    Require(range.valid && !range.hasSpan,
        "all-equal range is valid without a span");
    Require(Near(*NormalizeHeatmapValue(range, 7.0), 0.5),
        "all-equal values map to the midpoint");
    Require(!NormalizeHeatmapValue({}, 1.0),
        "invalid range cannot normalize a value");
}

void TestColorInterpolation()
{
    const Color low{0.0f, 0.2f, 0.4f, 0.5f};
    const Color high{1.0f, 0.8f, 0.6f, 1.0f};
    Color color = InterpolateHeatmapColor(low, high, 0.0);
    Require(Near(color.r, low.r) && Near(color.g, low.g) &&
        Near(color.b, low.b) && Near(color.a, low.a),
        "gradient low endpoint is exact");
    color = InterpolateHeatmapColor(low, high, 1.0);
    Require(Near(color.r, high.r) && Near(color.g, high.g) &&
        Near(color.b, high.b) && Near(color.a, high.a),
        "gradient high endpoint is exact");
    color = InterpolateHeatmapColor(low, high, 0.5);
    Require(Near(color.r, 0.5) && Near(color.g, 0.5) &&
        Near(color.b, 0.5) && Near(color.a, 0.75),
        "gradient midpoint interpolates every RGBA channel");
}

void TestGeometry()
{
    const PlotArea plot{10.0f, 20.0f, 100.0f, 80.0f};
    auto cells = BuildHeatmapCells(
        MatrixData(2, 2, {0.0, 1.0, 2.0, 3.0}),
        plot, Colors::Blue, Colors::Red);
    Require(cells.size() == 4, "2x2 matrix produces four cells");
    Require(cells[0].row == 0 && cells[0].column == 0 &&
        Near(cells[0].bounds.x, 10.0) && Near(cells[0].bounds.y, 20.0) &&
        Near(cells[0].bounds.width, 50.0) && Near(cells[0].bounds.height, 40.0),
        "row zero starts at the top-left");
    Require(cells[3].row == 1 && cells[3].column == 1 &&
        Near(cells[3].bounds.x + cells[3].bounds.width, 110.0) &&
        Near(cells[3].bounds.y + cells[3].bounds.height, 100.0),
        "zero-spacing cells reach the actual plot bottom-right");

    cells = BuildHeatmapCells(
        MatrixData(2, 2, {0.0, 1.0, 2.0, 3.0}),
        plot, Colors::Blue, Colors::Red, 1000.0);
    Require(cells.size() == 4, "excessive spacing is clamped, not destructive");
    for (const HeatmapCell& cell : cells)
    {
        Require(cell.bounds.width > 0.0f && cell.bounds.height > 0.0f,
            "spaced cell dimensions stay positive");
        Require(cell.bounds.x >= plot.x && cell.bounds.y >= plot.y &&
            cell.bounds.x + cell.bounds.width <= plot.x + plot.width &&
            cell.bounds.y + cell.bounds.height <= plot.y + plot.height,
            "spaced cells remain inside the plot rectangle");
    }
}

void TestNonFinitePolicy()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    const MatrixData matrix(1, 4, {1.0, nan, infinity, 3.0});
    const HeatmapRange range = CalculateHeatmapRange(matrix);
    Require(range.valid && range.minimum == 1.0 && range.maximum == 3.0,
        "range ignores non-finite entries");
    const auto cells = BuildHeatmapCells(
        matrix, {0, 0, 40, 10}, Colors::Blue, Colors::Red);
    Require(cells.size() == 2 && cells[0].column == 0 && cells[1].column == 3,
        "non-finite cells are omitted without shifting row-major positions");
    Require(!NormalizeHeatmapValue(range, nan) &&
        !NormalizeHeatmapValue(range, infinity),
        "non-finite values never normalize");
    Require(BuildHeatmapCells(MatrixData(1, 2, {nan, infinity}),
        {0, 0, 10, 10}, Colors::Blue, Colors::Red).empty(),
        "matrix with no finite values has no drawable cells");
}

void TestSingleAndRectangularMatrices()
{
    auto cells = BuildHeatmapCells(MatrixData(1, 1, {42.0}),
        {0, 0, 25, 30}, Colors::Blue, Colors::Red);
    Require(cells.size() == 1 && Near(cells[0].normalizedValue, 0.5) &&
        Near(cells[0].bounds.width, 25.0) && Near(cells[0].bounds.height, 30.0),
        "1x1 matrix yields one midpoint-colored full-plot cell");

    std::vector<double> values(15);
    for (std::size_t index = 0; index < values.size(); ++index)
    {
        values[index] = static_cast<double>(index);
    }
    cells = BuildHeatmapCells(MatrixData(3, 5, std::move(values)),
        {0, 0, 150, 90}, Colors::Blue, Colors::Red);
    Require(cells.size() == 15, "3x5 matrix produces exactly 15 cells");
    Require(cells.back().row == 2 && cells.back().column == 4,
        "rectangular matrix preserves deterministic row-major placement");

    cells = BuildHeatmapCells(MatrixData(1, 3, {1.0, 2.0, 3.0}),
        {0, 0, 90, 30}, Colors::Blue, Colors::Red);
    Require(cells.size() == 3 && Near(cells.front().bounds.height, 30.0) &&
        Near(cells.back().bounds.x + cells.back().bounds.width, 90.0),
        "1xN matrix spans one full-height row");

    cells = BuildHeatmapCells(MatrixData(3, 1, {1.0, 2.0, 3.0}),
        {0, 0, 30, 90}, Colors::Blue, Colors::Red);
    Require(cells.size() == 3 && Near(cells.front().bounds.width, 30.0) &&
        Near(cells.back().bounds.y + cells.back().bounds.height, 90.0),
        "Nx1 matrix spans one full-width column");
}

void TestValueFormattingAndCellLabelFit()
{
    Require(FormatHeatmapValue(12.0) == L"12",
        "integer labels omit trailing zeros");
    Require(FormatHeatmapValue(12.5) == L"12.5",
        "decimal labels remain compact");
    Require(FormatHeatmapValue(-3.25) == L"-3.25",
        "negative labels preserve their sign");
    Require(FormatHeatmapValue(12.3456) == L"12.3456",
        "compact formatting is deterministic");
    Require(FormatHeatmapValue(
        std::numeric_limits<double>::quiet_NaN()).empty(),
        "non-finite values never produce labels");
    Require(CanFitHeatmapCellLabel({0, 0, 40, 20}, 30, 12),
        "label fitting accepts text inside its cell");
    Require(!CanFitHeatmapCellLabel({0, 0, 8, 8}, 10, 10),
        "dense cells safely suppress oversized labels");
    const auto fitted = FitHeatmapCellLabelFontSize(
        {0, 0, 40, 18}, 36, 22, 18);
    Require(fitted.has_value() && *fitted >= 6.0f && *fitted < 18.0f,
        "Formal value labels reduce to a readable font instead of rejecting every dense cell");
    Require(!FitHeatmapCellLabelFontSize(
        {0, 0, 4, 4}, 36, 22, 18).has_value(),
        "cells too small for the minimum readable font remain safely suppressed");
}

void TestCategoryLabelsAndLayout()
{
    const HeatmapLabels labels = GenerateDefaultHeatmapLabels(2, 3);
    Require(labels.rowLabels == std::vector<std::wstring>{L"R1", L"R2"},
        "default rows use deterministic R1..Rn labels");
    Require(labels.columnLabels ==
        std::vector<std::wstring>{L"C1", L"C2", L"C3"},
        "default columns use deterministic C1..Cn labels");

    const PlotArea outer{10, 20, 200, 120};
    const HeatmapPresentationLayout layout = BuildHeatmapPresentationLayout(
        outer, true, true, 24, 14, 12);
    Require(layout.valid && layout.cellPlot.x > outer.x &&
        layout.cellPlot.y > outer.y && layout.cellPlot.width > 0 &&
        layout.cellPlot.height > 0,
        "category margins reserve a positive inner cell plot");
    Require(layout.legendBar.y >= layout.cellPlot.y + layout.cellPlot.height &&
        layout.legendBar.y + layout.legendBar.height <= outer.y + outer.height,
        "legend remains below cells and inside the outer plot");
    Require(CanDrawHeatmapCategoryLabels(layout, 2, 3, 20, 12),
        "category labels fit aligned row and column slots");
    const TextPoint firstRow = GetHeatmapRowLabelAnchor(layout, 0, 2);
    const TextPoint secondRow = GetHeatmapRowLabelAnchor(layout, 1, 2);
    const TextPoint firstColumn = GetHeatmapColumnLabelAnchor(layout, 0, 3);
    Require(firstRow.x < layout.cellPlot.x &&
        Near(firstRow.y, layout.cellPlot.y + layout.cellPlot.height * 0.25) &&
        Near(secondRow.y, layout.cellPlot.y + layout.cellPlot.height * 0.75),
        "row labels align left at row centers with row zero on top");
    Require(firstColumn.y < layout.cellPlot.y &&
        Near(firstColumn.x,
            layout.cellPlot.x + layout.cellPlot.width / 6.0, 1.0e-4),
        "column labels align above column centers");
    const auto cells = BuildHeatmapCells(MatrixData(2, 3,
        {1, 2, 3, 4, 5, 6}), layout.cellPlot, Colors::Blue, Colors::Red);
    Require(cells.front().row == 0 &&
        Near(cells.front().bounds.y, layout.cellPlot.y) &&
        cells[3].bounds.y > cells.front().bounds.y,
        "row zero remains at the top after presentation margins");

    const HeatmapPresentationLayout disabled = BuildHeatmapPresentationLayout(
        outer, false, false, 0, 0, 0);
    Require(disabled.valid && Near(disabled.cellPlot.x, outer.x) &&
        Near(disabled.cellPlot.y, outer.y) &&
        Near(disabled.cellPlot.width, outer.width) &&
        Near(disabled.cellPlot.height, outer.height),
        "disabled presentation preserves Part 1 cell geometry");
    Require(!BuildHeatmapPresentationLayout(
        {0, 0, 20, 20}, true, true, 30, 14, 12).valid,
        "small output dimensions fail safely without negative geometry");
}

void TestLegend()
{
    const PlotArea bounds{0, 0, 120, 12};
    HeatmapLegend legend = BuildHeatmapLegend(
        MatrixData(1, 3, {10, 20, 30}), bounds,
        Colors::Blue, Colors::Red, 3);
    Require(legend.valid && legend.range.minimum == 10 &&
        legend.range.maximum == 30 && legend.minimumLabel == L"10" &&
        legend.maximumLabel == L"30",
        "legend exposes normal finite min/max values");
    Require(legend.segments.size() == 3 &&
        Near(legend.segments.front().color.b, 1.0) &&
        Near(legend.segments.front().color.r, 0.0) &&
        Near(legend.segments[1].color.r, 0.5) &&
        Near(legend.segments[1].color.b, 0.5) &&
        Near(legend.segments.back().color.r, 1.0) &&
        Near(legend.segments.back().color.b, 0.0),
        "legend reuses low, midpoint, and high interpolation semantics");

    legend = BuildHeatmapLegend(MatrixData(1, 2, {-5, 7}), bounds,
        Colors::Blue, Colors::Red);
    Require(legend.valid && legend.range.minimum == -5 &&
        legend.range.maximum == 7,
        "legend supports a negative/positive range");
    legend = BuildHeatmapLegend(MatrixData(1, 2, {4, 4}), bounds,
        Colors::Blue, Colors::Red);
    Require(legend.valid && !legend.range.hasSpan &&
        legend.minimumLabel == L"4" && legend.maximumLabel == L"4",
        "equal-range legend remains valid");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    Require(!BuildHeatmapLegend(MatrixData(1, 2, {nan, nan}), bounds,
        Colors::Blue, Colors::Red).valid,
        "no-finite-value matrix has no misleading legend");
}

void TestCategorySerializationAndFallback()
{
    const auto rows = ParseHeatmapCategoryLabels(
        L"North\n\u4e2d\u5340\nSouth\nExtra", 3, L'R');
    Require(rows == std::vector<std::wstring>{L"North", L"\u4e2d\u5340", L"South"},
        "UTF-16 category parser preserves UTF-8-decoded text and ignores extras");
    const auto columns = ParseHeatmapCategoryLabels(L"2023\n\n", 3, L'C');
    Require(columns == std::vector<std::wstring>{L"2023", L"C2", L"C3"},
        "missing and empty category entries use deterministic fallback");
    Require(SerializeHeatmapCategoryLabels(rows) == L"North\n\u4e2d\u5340\nSouth",
        "category serialization uses stable newline-separated text");
    Require(NormalizeHeatmapLabelText(L"R1\\nR2\\nR3") == L"R1\nR2\nR3",
        "Host escaped newlines normalize to real multiline text");
    Require(NormalizeHeatmapLabelText(L"R1\r\nR2\rR3") == L"R1\nR2\nR3",
        "CRLF and CR normalize to the canonical LF representation");
    const auto escapedRows = ParseHeatmapCategoryLabels(
        L"\u5317\u90e8\\n\u4e2d\u90e8\\n\u5357\u90e8", 3, L'R');
    Require(escapedRows == std::vector<std::wstring>{
        L"\u5317\u90e8", L"\u4e2d\u90e8", L"\u5357\u90e8"},
        "escaped Host newlines preserve Traditional Chinese labels");
    Require(SerializeHeatmapCategoryLabels(escapedRows) ==
        L"\u5317\u90e8\n\u4e2d\u90e8\n\u5357\u90e8",
        "escaped Host readback round-trips to canonical LF serialization");
    Require(FormatHeatmapCategoryLabelsForEditor(escapedRows) ==
        L"\u5317\u90e8\r\n\u4e2d\u90e8\r\n\u5357\u90e8",
        "multiline Win32 editors receive real CRLF line breaks");
    const auto emptyFallback = ParseHeatmapCategoryLabels(L"A\\n\\nC", 3, L'R');
    Require(emptyFallback == std::vector<std::wstring>{L"A", L"R2", L"C"},
        "empty escaped lines retain deterministic fallback labels");
}

void TestRevealAndLabelTiming()
{
    const auto cells = BuildHeatmapCells(MatrixData(2, 2, {1, 2, 3, 4}),
        {0, 0, 20, 20}, Colors::Blue, Colors::Red);
    HeatmapRevealState state = BuildHeatmapRevealState(cells, 0.0f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells);
    Require(state.cellAlpha == std::vector<float>{0, 0, 0, 0},
        "zero progress hides every row-major cell");
    state = BuildHeatmapRevealState(cells, 0.375f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells);
    Require(state.cellAlpha == std::vector<float>{1, .5f, 0, 0} &&
        state.labelAlpha == state.cellAlpha,
        "intermediate progress reveals row-major cells with partial alpha");
    state = BuildHeatmapRevealState(cells, 1.0f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells);
    Require(state.cellAlpha == std::vector<float>{1, 1, 1, 1},
        "full progress restores all cells");
    state = BuildHeatmapRevealState(cells, .9f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::AfterCells);
    Require(state.labelAlpha == std::vector<float>{0, 0, 0, 0},
        "After Cells suppresses labels until reveal completes");
    state = BuildHeatmapRevealState(cells, 1.0f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::AfterCells);
    Require(state.labelAlpha == std::vector<float>{1, 1, 1, 1},
        "After Cells shows all labels at completion");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const auto drawable = BuildHeatmapCells(MatrixData(2, 2, {1, nan, 2, 3}),
        {0, 0, 20, 20}, Colors::Blue, Colors::Red);
    Require(drawable.size() == 3 && drawable[0].row == 0 &&
        drawable[1].row == 1 && drawable[1].column == 0,
        "non-finite cells are removed before deterministic reveal ordering");
    Require(BuildHeatmapRevealState(drawable, .5f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells).cellAlpha ==
        std::vector<float>{1, .5f, 0},
        "reveal progress counts drawable cells only");

    const auto cellTogether = BuildHeatmapRevealState(cells, .375f,
        HeatmapRevealPattern::Cell, HeatmapRevealTiming::Together,
        HeatmapLabelTiming::WithCells);
    Require(cellTogether.cellAlpha == std::vector<float>{.375f, .375f, .375f, .375f},
        "Cell Together applies one global alpha to all drawable cells");
    const auto rowTogether = BuildHeatmapRevealState(cells, .375f,
        HeatmapRevealPattern::Row, HeatmapRevealTiming::Together,
        HeatmapLabelTiming::WithCells);
    Require(rowTogether.cellAlpha == std::vector<float>{.75f, .75f, 0, 0},
        "Row Together reveals an entire active row");
    const auto rowSequential = BuildHeatmapRevealState(cells, .375f,
        HeatmapRevealPattern::Row, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells);
    Require(rowSequential.cellAlpha == std::vector<float>{1, .5f, 0, 0},
        "Row Sequential reveals members inside the active row");
    const auto columnTogether = BuildHeatmapRevealState(cells, .375f,
        HeatmapRevealPattern::Column, HeatmapRevealTiming::Together,
        HeatmapLabelTiming::WithCells);
    Require(columnTogether.cellAlpha == std::vector<float>{.75f, 0, .75f, 0},
        "Column Together reveals an entire active column");
    const auto columnSequential = BuildHeatmapRevealState(cells, .375f,
        HeatmapRevealPattern::Column, HeatmapRevealTiming::Sequential,
        HeatmapLabelTiming::WithCells);
    Require(columnSequential.cellAlpha == std::vector<float>{1, 0, .5f, 0},
        "Column Sequential reveals members inside the active column");
    Require(rowTogether.cellAlpha != rowSequential.cellAlpha &&
        columnTogether.cellAlpha != columnSequential.cellAlpha &&
        cellTogether.cellAlpha != state.cellAlpha,
        "Together and Sequential produce materially different intermediate states");
}

void TestMatrixImportMaterialization()
{
    std::vector<double> source(17);
    for (std::size_t index = 0; index < source.size(); ++index)
        source[index] = static_cast<double>(index + 1);
    const std::vector<double> original = source;
    auto result = MaterializeHeatmapMatrixByColumns(source, 5, -7.0);
    Require(result.valid && result.rows == 4 && result.columns == 5 &&
        result.capacity == 20 && result.paddingCount == 3,
        "17 imported values with five columns materialize as 4x5 plus three pads");
    Require(result.matrix.Values()[16] == 17.0 &&
        result.matrix.Values()[17] == -7.0 &&
        result.matrix.Values()[19] == -7.0,
        "padding uses the Heatmap Default Value without overwriting source values");
    Require(source == original, "matrix materialization leaves Dynamic Data immutable");

    result = MaterializeHeatmapMatrixByColumns(std::vector<double>(20, 1.0), 5, 0.0);
    Require(result.valid && result.rows == 4 && result.paddingCount == 0,
        "exact columns-anchor fit has no padding");
    result = MaterializeHeatmapMatrixManual({1, 2, 3}, 2, 3, 9.0);
    Require(result.valid && result.paddingCount == 3 &&
        result.matrix.Values().back() == 9.0,
        "manual larger capacity pads deterministically");
    Require(!MaterializeHeatmapMatrixManual({1, 2, 3, 4}, 1, 3, 0.0).valid,
        "manual insufficient capacity fails safely without truncation");
    Require(!MaterializeHeatmapMatrixByColumns({}, 5, 0.0).valid,
        "empty imported data is safe");
    Require(!MaterializeHeatmapMatrixByColumns({1, 2}, 0, 0.0).valid &&
        !MaterializeHeatmapMatrixByColumns(std::vector<double>(99, 1.0), 60, 0.0).valid,
        "zero columns and derived capacities above the bound fail safely");
}

void TestHeatmapChartTransitionMaterialization()
{
    std::vector<double> imported(49);
    for (std::size_t index = 0; index < imported.size(); ++index)
        imported[index] = static_cast<double>(index + 1);

    // Bar -> Heatmap: the source already exists while Rows is still only a
    // derived UI value. Columns alone is sufficient to build a valid frame.
    auto heatmap = MaterializeHeatmapMatrixByColumns(imported, 5, -1.0);
    Require(heatmap.valid && heatmap.rows == 10 && heatmap.columns == 5 &&
        heatmap.capacity == 50 && heatmap.paddingCount == 1,
        "imported data can transition from Bar to Heatmap before derived Rows is committed");
    Require(heatmap.matrix.ValueCount() == heatmap.capacity &&
        heatmap.matrix.Values().front() == 1.0 &&
        heatmap.matrix.Values()[48] == 49.0 &&
        heatmap.matrix.Values()[49] == -1.0,
        "transition materialization never indexes beyond source or destination bounds");

    // Heatmap -> another chart -> Heatmap must be deterministic and must not
    // retain references into a previous materialized vector.
    const auto restored = MaterializeHeatmapMatrixByColumns(imported, 5, -1.0);
    Require(restored.valid && restored.rows == heatmap.rows &&
        restored.matrix.Values() == heatmap.matrix.Values(),
        "switching away from Heatmap and back rematerializes deterministic owned data");

    const auto defaultColumns = MaterializeHeatmapMatrixByColumns(imported, 5, 0.0);
    Require(defaultColumns.valid && defaultColumns.rows == 10,
        "imported values with default Columns resolve without a pre-existing Rows value");
    const auto changedColumns = MaterializeHeatmapMatrixByColumns(imported, 7, 0.0);
    Require(changedColumns.valid && changedColumns.rows == 7 &&
        changedColumns.capacity == 49 && changedColumns.paddingCount == 0,
        "changing Columns while Heatmap is active safely derives a new matrix");

    Require(!MaterializeHeatmapMatrixByColumns({}, 5, 0.0).valid,
        "empty Dynamic Data skips Heatmap materialization safely during transition");
    Require(!MaterializeHeatmapMatrixByColumns(imported, 0, 0.0).valid &&
        !MaterializeHeatmapMatrixByColumns(imported, 101, 0.0).valid &&
        !MaterializeHeatmapMatrixByColumns(imported, 3, 0.0, 20).valid,
        "zero, out-of-range, and transient insufficient dimensions fail safely");
}
}

int main()
{
    TestMatrixIndexingAndValidity();
    TestRangeAndNormalization();
    TestColorInterpolation();
    TestGeometry();
    TestNonFinitePolicy();
    TestSingleAndRectangularMatrices();
    TestValueFormattingAndCellLabelFit();
    TestCategoryLabelsAndLayout();
    TestLegend();
    TestCategorySerializationAndFallback();
    TestRevealAndLabelTiming();
    TestMatrixImportMaterialization();
    TestHeatmapChartTransitionMaterialization();
    return EXIT_SUCCESS;
}
