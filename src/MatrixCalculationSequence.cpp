#include "MatrixCalculationSequence.h"

#include "MathematicalAnimation.h"

#include "Workflow/TemporalStepTiming.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>

namespace Mathematics
{
namespace
{
bool IsFinite(std::span<const double> values) noexcept
{
    return std::all_of(values.begin(), values.end(),
        [](double value) { return std::isfinite(value); });
}

std::wstring FormatFactor(double value)
{
    const auto number = FormatCalculationNumber(value);
    return value < 0.0 ? L"(" + number + L")" : number;
}

std::wstring FormatPair(const CalculationProductTerm& term)
{
    return FormatFactor(term.matrixValue) + L" \u00d7 " +
        FormatFactor(term.vectorValue);
}

std::wstring FormatElementwiseExpression(
    MatrixCalculationOperationType type, const CalculationProductTerm& term)
{
    const wchar_t* symbol = type == MatrixCalculationOperationType::MatrixAdd
        ? L" + " : type == MatrixCalculationOperationType::MatrixSubtract
        ? L" \u2212 " : L" \u00d7 ";
    return FormatCalculationNumber(term.matrixValue) + symbol +
        (type == MatrixCalculationOperationType::MatrixSubtract
                && term.vectorValue < 0.0
            ? L"(" + FormatCalculationNumber(term.vectorValue) + L")"
            : FormatCalculationNumber(term.vectorValue));
}

std::wstring FormatTransposeMapping(const CalculationProductTerm& term)
{
    return L"A(" + std::to_wstring(term.row + 1) + L"," +
        std::to_wstring(term.column + 1) + L") \u2192 A\u1d40(" +
        std::to_wstring(term.column + 1) + L"," +
        std::to_wstring(term.row + 1) + L")";
}

std::wstring FormatProductSum(std::span<const CalculationProductTerm> terms)
{
    std::wstring result;
    for (std::size_t index = 0; index < terms.size(); ++index)
    {
        const double value = terms[index].product;
        if (index == 0) result += FormatCalculationNumber(value);
        else if (value < 0.0)
            result += L" \u2212 " + FormatCalculationNumber(std::abs(value));
        else result += L" + " + FormatCalculationNumber(value);
    }
    return result;
}

double TextWidth(std::wstring_view text, double fontSize) noexcept
{
    return (std::max)(fontSize * 0.36,
        fontSize * 0.58 * static_cast<double>(text.size()));
}

MathematicalExpressionLayout LayoutMathematicalExpressionImpl(
    std::span<const MathematicalExpressionToken> tokens, double left,
    double fontSize, double gapEm) noexcept
{
    MathematicalExpressionLayout result;
    if (tokens.empty() || !std::isfinite(left) || !std::isfinite(fontSize) ||
        !std::isfinite(gapEm) || fontSize <= 0.0 || gapEm < 0.0)
        return result;
    result.left = left;
    double cursor = left;
    const double gap = fontSize * gapEm;
    for (std::size_t index = 0; index < tokens.size(); ++index)
    {
        if (tokens[index].text.empty()) return {};
        MathematicalExpressionTokenLayout placed;
        placed.token = tokens[index];
        placed.left = cursor;
        placed.right = placed.left + TextWidth(placed.token.text, fontSize);
        result.tokens.push_back(std::move(placed));
        cursor = result.tokens.back().right;
        if (index + 1 < tokens.size()) cursor += gap;
    }
    result.right = cursor;
    result.valid = std::isfinite(result.right) && result.right >= result.left;
    return result;
}

std::vector<MathematicalExpressionToken> RowOperationExpressionTokens(
    const ElementaryRowOperation& operation)
{
    const auto row = [](std::size_t value) {
        return L"R" + std::to_wstring(value + 1);
    };
    using Type = MathematicalExpressionTokenType;
    if (operation.type == ElementaryRowOperationType::Swap)
        return {{Type::RowIdentifier,row(operation.targetRow)},
            {Type::Arrow,L"\u2194"},
            {Type::RowIdentifier,row(operation.sourceRow)}};
    if (operation.type == ElementaryRowOperationType::Scale)
        return {{Type::RowIdentifier,row(operation.targetRow)},
            {Type::Arrow,L"\u2190"},
            {Type::Number,FormatCalculationNumber(operation.scalar)},
            {Type::RowIdentifier,row(operation.targetRow)}};
    return {{Type::RowIdentifier,row(operation.targetRow)},
        {Type::Arrow,L"\u2190"},
        {Type::RowIdentifier,row(operation.targetRow)},
        {Type::Operator,operation.scalar < 0.0 ? L"\u2212" : L"+"},
        {Type::Number,FormatCalculationNumber(std::abs(operation.scalar))},
        {Type::RowIdentifier,row(operation.sourceRow)}};
}

struct OrderedScalarExpressionLayout
{
    double functionX = 0.0;
    double functionRight = 0.0;
    double equalsX = 0.0;
    double equalsRight = 0.0;
    double valueX = 0.0;
    double valueRight = 0.0;
};

OrderedScalarExpressionLayout CalculateOrderedScalarExpressionLayout(
    double left, std::wstring_view functionText, std::wstring_view valueText,
    double fontSize) noexcept
{
    OrderedScalarExpressionLayout result;
    const std::array<MathematicalExpressionToken,3> tokens{{
        {MathematicalExpressionTokenType::Identifier,
            std::wstring(functionText)},
        {MathematicalExpressionTokenType::Equals,L"="},
        {MathematicalExpressionTokenType::Number,std::wstring(valueText)}}};
    const auto layout = LayoutMathematicalExpressionImpl(tokens, left,
        fontSize, 0.35);
    if (!layout.valid) return result;
    result.functionX = layout.tokens[0].left;
    result.functionRight = layout.tokens[0].right;
    result.equalsX = layout.tokens[1].left;
    result.equalsRight = layout.tokens[1].right;
    result.valueX = layout.tokens[2].left;
    result.valueRight = layout.tokens[2].right;
    return result;
}

struct StructuredCalculationLayout
{
    double fontSize = 30.0;
    double lineHeight = 36.0;
    double cellWidth = 54.0;
    double bracketWidth = 10.5;
    double matrixLeft = 36.0;
    double matrixRight = 0.0;
    double multiplyX = 0.0;
    double inputLeft = 0.0;
    double inputRight = 0.0;
    double equalsX = 0.0;
    double resultLabelX = 0.0;
    double resultLeft = 0.0;
    double resultRight = 0.0;
    double operandHeight = 0.0;
    double derivationTop = 0.0;
    double termSlotWidth = 0.0;
    double workingLeft = 0.0;
    std::size_t maximumRows = 0;
    std::size_t maximumColumns = 0;
    std::size_t maximumInputRows = 0;
    std::size_t maximumInputColumns = 0;
    std::size_t maximumResultRows = 0;
    std::size_t maximumResultColumns = 0;
    std::size_t maximumWorkingRows = 0;
    std::size_t maximumWorkingColumns = 0;
    MathRectD envelope{};
};

StructuredCalculationLayout CalculateStructuredLayout(
    const MatrixCalculationSequence& sequence,
    const ResolvedCalculationSequence& resolved)
{
    StructuredCalculationLayout layout;
    layout.fontSize = sequence.presentation.fontSize;
    layout.lineHeight = layout.fontSize * 1.35;
    layout.bracketWidth = layout.fontSize * 0.35;
    double maximumNumberWidth = layout.fontSize * 1.2;
    double maximumTermWidth = layout.fontSize * 2.5;
    double maximumSumWidth = layout.fontSize * 3.0;
    double maximumScalarExpressionWidth = 0.0;
    double maximumAlgorithmLabelWidth = 0.0;
    for (const auto& operation : resolved.operations)
    {
        layout.maximumRows = (std::max)(layout.maximumRows,
            operation.matrix.Rows());
        layout.maximumColumns = (std::max)(layout.maximumColumns,
            operation.matrix.Columns());
        for (const double value : operation.matrix.Values())
            maximumNumberWidth = (std::max)(maximumNumberWidth,
                TextWidth(FormatCalculationNumber(value), layout.fontSize));
        const bool matrixResult = IsMatrixResultCalculationOperation(
            operation.type);
        const bool binaryMatrix = IsBinaryMatrixCalculationOperation(
            operation.type);
        const bool scalarInput = operation.type ==
            MatrixCalculationOperationType::ScalarMatrixMultiply;
        const bool scalarResult = operation.result.type ==
            CalculationValueType::Scalar;
        if (operation.type ==
                MatrixCalculationOperationType::MatrixRowEchelonForm ||
            operation.type == MatrixCalculationOperationType::
                MatrixReducedRowEchelonForm ||
            operation.type == MatrixCalculationOperationType::MatrixInverse)
        {
            const auto title = operation.type == MatrixCalculationOperationType::
                    MatrixRowEchelonForm ? std::wstring_view(L"REF(A) =")
                : operation.type == MatrixCalculationOperationType::
                    MatrixReducedRowEchelonForm
                    ? std::wstring_view(L"RREF(A) =")
                    : std::wstring_view(L"[ I | A^-1 ] =");
            maximumAlgorithmLabelWidth = (std::max)(
                maximumAlgorithmLabelWidth,
                TextWidth(title, layout.fontSize));
        }
        const std::size_t inputRows = scalarInput ? 1 : binaryMatrix
            ? operation.rightMatrix.Rows() : operation.vector.size();
        const std::size_t inputColumns = binaryMatrix
            ? operation.rightMatrix.Columns() : 1;
        const std::size_t resultRows = scalarResult ? 1 : matrixResult
            ? operation.result.matrix.Rows() : operation.result.vector.size();
        const std::size_t resultColumns = matrixResult
            ? operation.result.matrix.Columns() : 1;
        layout.maximumInputRows = (std::max)(layout.maximumInputRows,inputRows);
        layout.maximumInputColumns = (std::max)(layout.maximumInputColumns,inputColumns);
        layout.maximumResultRows = (std::max)(layout.maximumResultRows,resultRows);
        layout.maximumResultColumns = (std::max)(layout.maximumResultColumns,resultColumns);
        const std::array<double,1> scalarInputValue{operation.scalar};
        const std::array<double,1> scalarResultValue{operation.result.scalar};
        const auto inputValues = scalarInput
            ? std::span<const double>(scalarInputValue) : binaryMatrix
            ? operation.rightMatrix.Values() : std::span<const double>(operation.vector);
        const auto resultValues = scalarResult
            ? std::span<const double>(scalarResultValue) : matrixResult
            ? operation.result.matrix.Values() : std::span<const double>(operation.result.vector);
        for (const double value : inputValues)
            maximumNumberWidth = (std::max)(maximumNumberWidth,
                TextWidth(FormatCalculationNumber(value), layout.fontSize));
        for (const double value : resultValues)
            maximumNumberWidth = (std::max)(maximumNumberWidth,
                TextWidth(FormatCalculationNumber(value), layout.fontSize));
        if (scalarResult)
        {
            const auto functionText = operation.type ==
                    MatrixCalculationOperationType::MatrixTrace
                ? std::wstring_view(L"tr(A)") : std::wstring_view(L"det(A)");
            const auto valueText = FormatCalculationNumber(
                operation.result.scalar);
            const auto scalarLayout = CalculateOrderedScalarExpressionLayout(
                0.0, functionText, valueText, layout.fontSize);
            maximumScalarExpressionWidth = (std::max)(
                maximumScalarExpressionWidth, scalarLayout.valueRight);
        }
        const auto plan = BuildMatrixCalculationPlan(operation);
        for (const auto& step : plan.presentationSteps)
        {
            if (step.matrixSnapshot.IsValid())
            {
                layout.maximumWorkingRows = (std::max)(
                    layout.maximumWorkingRows, step.matrixSnapshot.Rows());
                layout.maximumWorkingColumns = (std::max)(
                    layout.maximumWorkingColumns,
                    step.matrixSnapshot.Columns());
            }
            if (step.rowOperation)
                maximumAlgorithmLabelWidth = (std::max)(
                    maximumAlgorithmLabelWidth,
                    TextWidth(FormatElementaryRowOperation(
                        *step.rowOperation), layout.fontSize));
            for (const auto& term : step.terms)
                maximumTermWidth = (std::max)(maximumTermWidth,
                    TextWidth(operation.type ==
                            MatrixCalculationOperationType::MatrixMatrixMultiply ||
                        operation.type ==
                            MatrixCalculationOperationType::MatrixVectorMultiply
                        ? FormatPair(term)
                        : FormatElementwiseExpression(operation.type, term),
                        layout.fontSize * 0.82));
            if (!step.terms.empty())
                maximumSumWidth = (std::max)(maximumSumWidth,
                    TextWidth(FormatProductSum(step.terms), layout.fontSize));
        }
    }
    layout.maximumRows = (std::max)(layout.maximumRows,
        static_cast<std::size_t>(1));
    layout.maximumColumns = (std::max)(layout.maximumColumns,
        static_cast<std::size_t>(1));
    layout.maximumInputRows = (std::max)(layout.maximumInputRows,
        static_cast<std::size_t>(1));
    layout.maximumInputColumns = (std::max)(layout.maximumInputColumns,
        static_cast<std::size_t>(1));
    layout.maximumResultRows = (std::max)(layout.maximumResultRows,
        static_cast<std::size_t>(1));
    layout.maximumResultColumns = (std::max)(layout.maximumResultColumns,
        static_cast<std::size_t>(1));
    layout.cellWidth = maximumNumberWidth + layout.fontSize * 0.55;
    layout.termSlotWidth = maximumTermWidth + layout.fontSize * 0.65;
    layout.matrixLeft = TextWidth(L"A =", layout.fontSize) +
        layout.fontSize * 0.45;
    layout.matrixRight = layout.matrixLeft + 2.0 * layout.bracketWidth +
        layout.cellWidth * static_cast<double>(layout.maximumColumns);
    layout.multiplyX = layout.matrixRight + layout.fontSize * 0.55;
    layout.inputLeft = layout.multiplyX + TextWidth(L"\u00d7", layout.fontSize) +
        layout.fontSize * 0.55;
    layout.inputRight = layout.inputLeft + 2.0 * layout.bracketWidth +
        layout.cellWidth * static_cast<double>(layout.maximumInputColumns);
    layout.equalsX = layout.inputRight + layout.fontSize * 0.55;
    layout.resultLabelX = layout.equalsX + TextWidth(L"=", layout.fontSize) +
        layout.fontSize * 0.45;
    layout.resultLeft = layout.resultLabelX + TextWidth(L"C =", layout.fontSize) +
        layout.fontSize * 0.45;
    layout.resultRight = layout.resultLeft + 2.0 * layout.bracketWidth +
        layout.cellWidth * static_cast<double>(layout.maximumResultColumns);
    layout.operandHeight = layout.lineHeight * static_cast<double>((std::max)(
        {layout.maximumRows, layout.maximumInputRows,
            layout.maximumResultRows}));
    layout.derivationTop = layout.operandHeight + layout.fontSize * 0.85;
    layout.workingLeft = maximumAlgorithmLabelWidth + layout.fontSize * 0.8;
    const double derivationWidth = layout.fontSize * 1.8 +
        layout.termSlotWidth * static_cast<double>(layout.maximumColumns);
    const double workingWidth = layout.workingLeft +
        2.0 * layout.bracketWidth + layout.cellWidth *
        static_cast<double>(layout.maximumWorkingColumns);
    const double scalarExpressionRight = layout.equalsX +
        maximumScalarExpressionWidth;
    layout.envelope = {0.0, 0.0,
        (std::max)({layout.resultRight, scalarExpressionRight,
            derivationWidth, maximumSumWidth}),
        layout.derivationTop + layout.lineHeight * (std::max)({3.25,
            static_cast<double>(layout.maximumRows) + 1.5,
            static_cast<double>(layout.maximumWorkingRows) + 1.0})};
    layout.envelope.right = (std::max)(layout.envelope.right, workingWidth);
    return layout;
}

MathSemanticKey CalculationKey(CalculationOperationId operationId,
    CalculationGeometryRole role, std::size_t row, std::size_t column,
    MathPresentationKind kind, std::wstring_view symbol)
{
    return {operationId, 0, kind, std::wstring(symbol),
        {static_cast<std::uint16_t>(role), static_cast<std::uint16_t>(row),
            static_cast<std::uint16_t>(column)}, 0,
        CalculationGeometrySemanticId(role, row, column)};
}

void AddText(EvaluatedMathematicalGeometry& geometry,
    CalculationOperationId operationId, CalculationGeometryRole role,
    std::size_t row, std::size_t column, std::wstring text,
    double x, double y, double fontSize, double opacity = 1.0,
    bool highlighted = false)
{
    EvaluatedMathematicalElement element;
    element.key = CalculationKey(operationId, role, row, column,
        role == CalculationGeometryRole::MultiplyOperator ||
        role == CalculationGeometryRole::EqualsOperator
            ? MathPresentationKind::Operator : MathPresentationKind::Number,
        text);
    element.drawable = MathDrawableKind::Text;
    element.bounds = {x, y, x + TextWidth(text, fontSize),
        y + fontSize * kMathematicalTextLineBoxEm};
    element.baseline = y + fontSize * kMathematicalTextAscentEm;
    element.text = std::move(text);
    element.opacity = (std::clamp)(opacity, 0.0, 1.0);
    element.revealFraction = 1.0;
    element.highlighted = highlighted;
    geometry.elements.push_back(std::move(element));
}

void AddBracket(EvaluatedMathematicalGeometry& geometry,
    CalculationOperationId operationId, CalculationGeometryRole role,
    std::size_t ordinal, double x, double y, double width, double height,
    bool left)
{
    EvaluatedMathematicalElement element;
    element.key = CalculationKey(operationId, role, 0, ordinal,
        MathPresentationKind::Parentheses, left ? L"[" : L"]");
    element.drawable = MathDrawableKind::VectorPath;
    element.bounds = {x, y, x + width, y + height};
    element.baseline = y + height;
    element.path = left
        ? std::vector<std::pair<double,double>>{{x + width,y},{x,y},
            {x,y + height},{x + width,y + height}}
        : std::vector<std::pair<double,double>>{{x,y},{x + width,y},
            {x + width,y + height},{x,y + height}};
    element.opacity = 1.0;
    element.revealFraction = 1.0;
    geometry.elements.push_back(std::move(element));
}

void AddPairConnector(EvaluatedMathematicalGeometry& geometry,
    CalculationOperationId operationId, std::size_t row, std::size_t column,
    double centerX, double y, double height, double reveal)
{
    EvaluatedMathematicalElement element;
    element.key = CalculationKey(operationId,
        CalculationGeometryRole::PairConnector, row, column,
        MathPresentationKind::Operator, L"pair");
    element.drawable = MathDrawableKind::VectorPath;
    element.bounds = {centerX, y, centerX, y + height};
    element.baseline = y + height;
    element.path = {{centerX, y}, {centerX, y + height}};
    element.opacity = 0.7;
    element.revealFraction = (std::clamp)(reveal, 0.0, 1.0);
    element.highlighted = true;
    geometry.elements.push_back(std::move(element));
}

EvaluatedMathematicalGeometry BuildStructuredGeometry(
    const MatrixCalculationPlan& plan,
    const StructuredCalculationLayout& layout,
    std::size_t stepIndex, double stepProgress)
{
    EvaluatedMathematicalGeometry result;
    if (!plan.valid || stepIndex >= plan.presentationSteps.size()) return result;
    result.valid = true;
    result.bounds = layout.envelope;
    const auto& operation = plan.operation;
    const auto& step = plan.presentationSteps[stepIndex];
    const auto activeRow = step.row;
    const auto activeColumn = step.column;
    const auto resultActiveRow = step.targetRow ? step.targetRow : activeRow;
    const auto resultActiveColumn = step.targetColumn
        ? step.targetColumn : activeColumn;
    const bool matrixMultiply = operation.type ==
        MatrixCalculationOperationType::MatrixMatrixMultiply;
    const bool matrixResult = IsMatrixResultCalculationOperation(operation.type);
    const bool binaryMatrix = IsBinaryMatrixCalculationOperation(operation.type);
    const bool scalarInput = operation.type ==
        MatrixCalculationOperationType::ScalarMatrixMultiply;
    const bool scalarResult = operation.result.type ==
        CalculationValueType::Scalar;
    const bool unaryMatrix = !scalarInput && !binaryMatrix &&
        operation.type != MatrixCalculationOperationType::MatrixVectorMultiply;
    const bool rowStage = activeRow.has_value();
    const bool assembled = step.kind == CalculationPresentationStepKind::
        AssembleResult || step.kind == CalculationPresentationStepKind::Complete ||
        step.kind == CalculationPresentationStepKind::CommitScalarResult;
    const double matrixTop = (layout.operandHeight -
        layout.lineHeight * operation.matrix.Rows()) * 0.5;
    const std::size_t inputRows = scalarInput ? 1 : binaryMatrix
        ? operation.rightMatrix.Rows() : operation.vector.size();
    const std::size_t inputColumns = binaryMatrix
        ? operation.rightMatrix.Columns() : 1;
    const std::size_t resultRows = scalarResult ? 1 : matrixResult
        ? operation.result.matrix.Rows() : operation.result.vector.size();
    const std::size_t resultColumns = matrixResult
        ? operation.result.matrix.Columns() : 1;
    const double inputTop = (layout.operandHeight -
        layout.lineHeight * inputRows) * 0.5;
    const double resultTop = (layout.operandHeight -
        layout.lineHeight * resultRows) * 0.5;

    const bool rowAlgorithm = operation.type ==
            MatrixCalculationOperationType::MatrixRowEchelonForm ||
        operation.type ==
            MatrixCalculationOperationType::MatrixReducedRowEchelonForm ||
        operation.type == MatrixCalculationOperationType::MatrixInverse;
    if (rowAlgorithm)
    {
        const auto algorithm = operation.type ==
                MatrixCalculationOperationType::MatrixRowEchelonForm
            ? RowEchelonForm(operation.matrix)
            : operation.type == MatrixCalculationOperationType::
                    MatrixReducedRowEchelonForm
                ? ReducedRowEchelonForm(operation.matrix)
                : InvertMatrix(operation.matrix);
        if (!algorithm.IsValid()) return {};
        const MatrixData& working = step.matrixSnapshot.IsValid()
            ? step.matrixSnapshot : algorithm.trace.finalMatrix;
        const std::size_t split = step.augmentedSplitColumn != 0
            ? step.augmentedSplitColumn : algorithm.trace.augmentedSplitColumn;
        const double workingTop = layout.derivationTop;
        const double workingRight = layout.workingLeft +
            2.0 * layout.bracketWidth + layout.cellWidth * working.Columns();
        AddText(result, operation.id, CalculationGeometryRole::MatrixValue,
            0, 255, L"A =", 0.0, matrixTop, layout.fontSize);
        AddBracket(result, operation.id,
            CalculationGeometryRole::MatrixBracket, 0, layout.matrixLeft,
            matrixTop, layout.bracketWidth,
            layout.lineHeight * operation.matrix.Rows(), true);
        AddBracket(result, operation.id,
            CalculationGeometryRole::MatrixBracket, 1,
            layout.matrixRight - layout.bracketWidth, matrixTop,
            layout.bracketWidth, layout.lineHeight * operation.matrix.Rows(),
            false);
        for (std::size_t row = 0; row < operation.matrix.Rows(); ++row)
            for (std::size_t column = 0;
                column < operation.matrix.Columns(); ++column)
                AddText(result, operation.id,
                    CalculationGeometryRole::MatrixValue, row, column,
                    FormatCalculationNumber(*operation.matrix.ValueAt(
                        row, column)), layout.matrixLeft +
                        layout.bracketWidth + layout.cellWidth * column,
                    matrixTop + layout.lineHeight * row, layout.fontSize);
        const std::wstring label = step.rowOperation
            ? FormatElementaryRowOperation(*step.rowOperation)
            : operation.type == MatrixCalculationOperationType::
                    MatrixRowEchelonForm ? L"REF(A) ="
            : operation.type == MatrixCalculationOperationType::
                    MatrixReducedRowEchelonForm ? L"RREF(A) ="
            : L"[ I | A\u207b\u00b9 ] =";
        if (step.rowOperation)
        {
            const auto tokens = RowOperationExpressionTokens(
                *step.rowOperation);
            const auto expression = LayoutMathematicalExpression(tokens, 0.0,
                layout.fontSize);
            for (std::size_t index = 0; index < expression.tokens.size();
                ++index)
                AddText(result, operation.id,
                    CalculationGeometryRole::RowOperation, 0, index,
                    expression.tokens[index].token.text,
                    expression.tokens[index].left, workingTop,
                    layout.fontSize, 1.0, true);
        }
        else
            AddText(result, operation.id,
                CalculationGeometryRole::ResultLabel, 0, 0, label, 0.0,
                workingTop, layout.fontSize);
        AddBracket(result, operation.id,
            CalculationGeometryRole::ResultBracket, 0, layout.workingLeft,
            workingTop, layout.bracketWidth,
            layout.lineHeight * working.Rows(), true);
        AddBracket(result, operation.id,
            CalculationGeometryRole::ResultBracket, 1,
            workingRight - layout.bracketWidth, workingTop,
            layout.bracketWidth, layout.lineHeight * working.Rows(), false);
        for (std::size_t row = 0; row < working.Rows(); ++row)
            for (std::size_t column = 0; column < working.Columns(); ++column)
            {
                const bool highlighted = step.rowOperation &&
                    (row == step.rowOperation->targetRow ||
                     (step.rowOperation->type !=
                            ElementaryRowOperationType::Scale &&
                      row == step.rowOperation->sourceRow));
                AddText(result, operation.id,
                    CalculationGeometryRole::WorkingMatrix, row, column,
                    FormatCalculationNumber(*working.ValueAt(row, column)),
                    layout.workingLeft + layout.bracketWidth +
                        layout.cellWidth * column,
                    workingTop + layout.lineHeight * row, layout.fontSize,
                    1.0, highlighted);
            }
        if (split != 0 && split < working.Columns())
        {
            EvaluatedMathematicalElement separator;
            separator.key = CalculationKey(operation.id,
                CalculationGeometryRole::AugmentedSeparator, 0, 0,
                MathPresentationKind::Operator, L"|");
            separator.drawable = MathDrawableKind::VectorPath;
            const double x = layout.workingLeft + layout.bracketWidth +
                layout.cellWidth * split - layout.fontSize * 0.2;
            separator.bounds = {x, workingTop, x,
                workingTop + layout.lineHeight * working.Rows()};
            separator.baseline = separator.bounds.bottom;
            separator.path = {{x, separator.bounds.top},
                {x, separator.bounds.bottom}};
            separator.opacity = 0.8;
            separator.revealFraction = 1.0;
            result.elements.push_back(std::move(separator));
        }
        return result;
    }

    AddText(result, operation.id, CalculationGeometryRole::MatrixValue,
        0, 255, L"A =", 0.0, matrixTop, layout.fontSize);
    AddBracket(result, operation.id, CalculationGeometryRole::MatrixBracket,
        0, layout.matrixLeft, matrixTop, layout.bracketWidth,
        layout.lineHeight * operation.matrix.Rows(), true);
    AddBracket(result, operation.id, CalculationGeometryRole::MatrixBracket,
        1, layout.matrixRight - layout.bracketWidth, matrixTop,
        layout.bracketWidth, layout.lineHeight * operation.matrix.Rows(), false);
    for (std::size_t row = 0; row < operation.matrix.Rows(); ++row)
        for (std::size_t column = 0; column < operation.matrix.Columns(); ++column)
        {
            const bool active = rowStage && row == *activeRow &&
                (matrixMultiply || operation.type ==
                    MatrixCalculationOperationType::MatrixVectorMultiply ||
                    !activeColumn || column == *activeColumn);
            AddText(result, operation.id, CalculationGeometryRole::MatrixValue,
                row, column, FormatCalculationNumber(
                    *operation.matrix.ValueAt(row, column)),
                layout.matrixLeft + layout.bracketWidth +
                    layout.cellWidth * column,
                matrixTop + layout.lineHeight * row, layout.fontSize, 1.0,
                active);
        }
    const wchar_t* operationSymbol = operation.type ==
            MatrixCalculationOperationType::MatrixAdd ? L"+" :
        operation.type == MatrixCalculationOperationType::MatrixSubtract ? L"\u2212" :
        operation.type == MatrixCalculationOperationType::MatrixHadamardProduct ? L"\u2299" :
        operation.type == MatrixCalculationOperationType::MatrixTranspose ? L"T" :
        operation.type == MatrixCalculationOperationType::MatrixPower ? L"^" :
        scalarResult ? L"" : L"\u00d7";
    AddText(result, operation.id, CalculationGeometryRole::MultiplyOperator,
        0, 0, operationSymbol, layout.multiplyX,
        (layout.operandHeight - layout.lineHeight) * 0.5,
        layout.fontSize);
    if (!unaryMatrix && !scalarInput)
    {
        AddBracket(result, operation.id, CalculationGeometryRole::InputBracket,
            0, layout.inputLeft, inputTop, layout.bracketWidth,
            layout.lineHeight * inputRows, true);
        AddBracket(result, operation.id, CalculationGeometryRole::InputBracket,
            1, layout.inputRight - layout.bracketWidth, inputTop,
            layout.bracketWidth, layout.lineHeight * inputRows, false);
    }
    if (!scalarInput)
      for (std::size_t row = 0; row < inputRows; ++row)
        for (std::size_t column = 0; column < inputColumns; ++column)
        {
            const double value = scalarInput ? operation.scalar : binaryMatrix
                ? *operation.rightMatrix.ValueAt(row,column)
                : operation.vector[row];
            const bool columnActive = binaryMatrix && activeColumn &&
                step.kind != CalculationPresentationStepKind::SelectRow &&
                (matrixMultiply ? column == *activeColumn :
                    row == *activeRow && column == *activeColumn);
            const bool vectorActive = !matrixResult && rowStage &&
                (step.kind == CalculationPresentationStepKind::PairTerms ||
                 step.kind == CalculationPresentationStepKind::MultiplyTerms);
            AddText(result, operation.id, CalculationGeometryRole::InputValue,
                row, column, FormatCalculationNumber(value),
                layout.inputLeft + layout.bracketWidth +
                    layout.cellWidth * column,
                inputTop + layout.lineHeight * row, layout.fontSize, 1.0,
                columnActive || vectorActive);
        }
    if (scalarInput)
        AddText(result, operation.id, CalculationGeometryRole::ScalarOperand,
            0, 0, FormatCalculationNumber(operation.scalar), layout.inputLeft,
            inputTop, layout.fontSize);
    const double expressionY =
        (layout.operandHeight - layout.lineHeight) * 0.5;
    const std::wstring scalarFunction = operation.type ==
            MatrixCalculationOperationType::MatrixTrace
        ? L"tr(A)" : L"det(A)";
    const std::wstring scalarValue = scalarResult
        ? FormatCalculationNumber(operation.result.scalar) : std::wstring{};
    const auto scalarExpression = CalculateOrderedScalarExpressionLayout(
        layout.equalsX, scalarFunction, scalarValue, layout.fontSize);
    if (scalarResult)
    {
        AddText(result, operation.id, CalculationGeometryRole::ResultLabel,
            0, 0, scalarFunction, scalarExpression.functionX, expressionY,
            layout.fontSize);
        AddText(result, operation.id,
            CalculationGeometryRole::EqualsOperator, 0, 0, L"=",
            scalarExpression.equalsX, expressionY, layout.fontSize);
    }
    else
    {
        AddText(result, operation.id,
            CalculationGeometryRole::EqualsOperator, 0, 0, L"=",
            layout.equalsX, expressionY, layout.fontSize);
        AddText(result, operation.id, CalculationGeometryRole::ResultLabel,
            0, 0, matrixResult ? L"C =" : L"r =", layout.resultLabelX,
            expressionY, layout.fontSize);
    }
    if (!scalarResult)
    {
        AddBracket(result, operation.id, CalculationGeometryRole::ResultBracket,
            0, layout.resultLeft, resultTop, layout.bracketWidth,
            layout.lineHeight * resultRows, true);
        AddBracket(result, operation.id, CalculationGeometryRole::ResultBracket,
            1, layout.resultRight - layout.bracketWidth, resultTop,
            layout.bracketWidth, layout.lineHeight * resultRows, false);
    }
    const bool powerStage = operation.type ==
        MatrixCalculationOperationType::MatrixPower &&
        step.kind == CalculationPresentationStepKind::ResolveComponent &&
        step.matrixSnapshot.IsValid();
    const std::size_t activeOrdinal = resultActiveRow
        ? *resultActiveRow * resultColumns + resultActiveColumn.value_or(0) : 0;
    for (std::size_t row = 0; row < resultRows; ++row)
        for (std::size_t column = 0; column < resultColumns; ++column)
        {
            const std::size_t ordinal = row * resultColumns + column;
            const std::size_t presentationOrdinal = operation.type ==
                    MatrixCalculationOperationType::MatrixTranspose
                ? column * operation.matrix.Columns() + row : ordinal;
            const std::size_t activePresentationOrdinal = activeRow
                ? *activeRow * operation.matrix.Columns() +
                    activeColumn.value_or(0) : activeOrdinal;
            const bool previouslyResolved = assembled || powerStage ||
                (resultActiveRow && presentationOrdinal <
                    activePresentationOrdinal);
            const bool resolving = resultActiveRow && ordinal == activeOrdinal &&
                step.kind == CalculationPresentationStepKind::ResolveComponent;
            const double valueOpacity = previouslyResolved ? 1.0 :
                resolving ? stepProgress : 0.0;
            const double placeholderOpacity = 1.0 - valueOpacity;
            const double x = scalarResult ? scalarExpression.valueX :
                layout.resultLeft + layout.bracketWidth +
                    layout.cellWidth * column;
            const auto resultRole = scalarResult
                ? CalculationGeometryRole::ScalarResult
                : CalculationGeometryRole::ResultValue;
            if (placeholderOpacity > 0.0)
                AddText(result, operation.id,
                    resultRole, row,
                    matrixResult ? column + 128 : 1, L"?", x,
                    resultTop + layout.lineHeight * row, layout.fontSize,
                    placeholderOpacity);
            if (valueOpacity > 0.0)
            {
                const double value = scalarResult ? operation.result.scalar : matrixResult
                    ? *(powerStage
                        ? step.matrixSnapshot.ValueAt(row, column)
                        : operation.result.matrix.ValueAt(row,column))
                    : operation.result.vector[row];
                AddText(result, operation.id,
                    resultRole, row, column,
                    FormatCalculationNumber(value), x,
                    resultTop + layout.lineHeight * row, layout.fontSize,
                    valueOpacity, resolving || assembled);
            }
        }

    if (powerStage)
    {
        AddText(result, operation.id,
            CalculationGeometryRole::ResolvedExpression, step.exponentStage,
            0, L"A^" + std::to_wstring(step.exponentStage),
            layout.fontSize * 1.8, layout.derivationTop,
            layout.fontSize, stepProgress, true);
        return result;
    }
    if (step.kind == CalculationPresentationStepKind::IdentifyDiagonal)
    {
        AddText(result, operation.id, CalculationGeometryRole::SumExpression,
            step.row.value_or(0), step.column.value_or(0),
            operation.type == MatrixCalculationOperationType::MatrixTrace
                ? L"diagonal sum = " + FormatCalculationNumber(step.sum)
                : L"det(A) = " + FormatCalculationNumber(step.sum),
            0.0, layout.derivationTop, layout.fontSize, stepProgress, true);
        return result;
    }
    if (step.kind == CalculationPresentationStepKind::EliminatePivot)
    {
        const auto pivot = step.row.value_or(0);
        const bool swapped=step.targetRow&&*step.targetRow!=pivot;
        AddText(result, operation.id, CalculationGeometryRole::ResolvedExpression,
            pivot, 0, L"elimination pivot " + std::to_wstring(pivot + 1) +
                (swapped?L" (row swap, sign changes)":L""),
            0.0, layout.derivationTop, layout.fontSize * 0.82,
            stepProgress, true);
        if (step.matrixSnapshot.IsValid())
            for (std::size_t row = 0; row < step.matrixSnapshot.Rows(); ++row)
                for (std::size_t column = 0;
                    column < step.matrixSnapshot.Columns(); ++column)
                    AddText(result, operation.id,
                        CalculationGeometryRole::WorkingMatrix,row,column,
                        FormatCalculationNumber(*step.matrixSnapshot.ValueAt(
                            row,column)),layout.fontSize*1.8+
                            layout.cellWidth*column,
                        layout.derivationTop+layout.lineHeight*(row+1),
                        layout.fontSize*0.82,stepProgress,
                        row==pivot&&column==pivot);
        return result;
    }
    if (operation.type == MatrixCalculationOperationType::MatrixDeterminant &&
        step.kind == CalculationPresentationStepKind::SumTerms &&
        !step.terms.empty())
    {
        const auto& term=step.terms.front();
        const auto expression=FormatCalculationNumber(term.matrixValue)+
            L" \u2212 "+FormatFactor(term.vectorValue)+L" = "+
            FormatCalculationNumber(step.sum);
        AddText(result,operation.id,CalculationGeometryRole::SumExpression,
            0,0,expression,0.0,layout.derivationTop,layout.fontSize,
            stepProgress,true);
        return result;
    }
    if (step.kind == CalculationPresentationStepKind::CommitScalarResult)
    {
        // The ordered top-level function / equals / value group is the single
        // authority for the committed Scalar expression.  Do not emit a
        // second stitched expression in the derivation row.
        return result;
    }
    if (!activeRow) return result;
    const auto row = *activeRow;
    const auto column = activeColumn.value_or(0);
    const auto termsStep = std::find_if(plan.presentationSteps.begin(),
        plan.presentationSteps.end(), [&](const auto& candidate) {
            return candidate.row == activeRow &&
                candidate.column.value_or(0) == column &&
                !candidate.terms.empty();
        });
    const auto& terms = step.terms.empty() &&
        termsStep != plan.presentationSteps.end() ? termsStep->terms : step.terms;
    AddText(result, operation.id, CalculationGeometryRole::ActiveRowLabel,
        row, column, matrixMultiply
            ? L"row " + std::to_wstring(row + 1) + L" × column " +
                std::to_wstring(column + 1)
            : L"row " + std::to_wstring(row + 1), 0.0,
        layout.derivationTop, layout.fontSize * 0.82, 1.0, true);
    if (matrixMultiply &&
        step.kind != CalculationPresentationStepKind::SelectRow)
        AddText(result, operation.id,
            CalculationGeometryRole::ActiveColumnLabel, row, column,
            L"column " + std::to_wstring(column + 1),
            layout.inputLeft, inputTop - layout.lineHeight * 0.72,
            layout.fontSize * 0.72, 1.0, true);
    const double termsX = layout.fontSize * 1.8;
    if (step.kind == CalculationPresentationStepKind::PairTerms ||
        step.kind == CalculationPresentationStepKind::MultiplyTerms)
    {
        for (std::size_t column = 0; column < terms.size(); ++column)
        {
            const double x = termsX + layout.termSlotWidth * column;
            AddText(result, operation.id, CalculationGeometryRole::PairTerm,
                row, column, operation.type ==
                        MatrixCalculationOperationType::MatrixTranspose
                    ? FormatTransposeMapping(terms[column])
                    : matrixMultiply || !matrixResult
                    ? FormatPair(terms[column])
                    : FormatElementwiseExpression(operation.type, terms[column]), x,
                layout.derivationTop, layout.fontSize * 0.82,
                step.kind == CalculationPresentationStepKind::PairTerms
                    ? stepProgress : 1.0, true);
            AddPairConnector(result, operation.id, row, column,
                x + layout.termSlotWidth * 0.35,
                layout.derivationTop + layout.lineHeight * 0.78,
                layout.lineHeight * 0.42,
                step.kind == CalculationPresentationStepKind::PairTerms
                    ? stepProgress : 1.0);
            if (step.kind == CalculationPresentationStepKind::MultiplyTerms)
                AddText(result, operation.id,
                    CalculationGeometryRole::ProductTerm, row, column,
                    FormatCalculationNumber(terms[column].product), x,
                    layout.derivationTop + layout.lineHeight,
                    layout.fontSize, stepProgress, true);
        }
    }
    else if (step.kind == CalculationPresentationStepKind::SumTerms ||
        step.kind == CalculationPresentationStepKind::ResolveComponent)
    {
        const auto sum = operation.type ==
                MatrixCalculationOperationType::MatrixTranspose
            ? terms.empty() ? std::wstring{} :
                FormatTransposeMapping(terms.front())
            : matrixMultiply || !matrixResult
            ? FormatProductSum(terms)
            : terms.empty() ? std::wstring{} :
                FormatElementwiseExpression(operation.type, terms.front());
        AddText(result, operation.id,
            CalculationGeometryRole::SumExpression, row, column, sum,
            termsX, layout.derivationTop + layout.lineHeight * 0.5,
            layout.fontSize, 1.0, true);
        if (step.kind == CalculationPresentationStepKind::ResolveComponent)
            AddText(result, operation.id,
                CalculationGeometryRole::ResolvedExpression, row, column,
                L"= " + FormatCalculationNumber(step.sum), termsX,
                layout.derivationTop + layout.lineHeight * 1.55,
                layout.fontSize, stepProgress, true);
    }
    return result;
}
}

MathematicalExpressionLayout LayoutMathematicalExpression(
    std::span<const MathematicalExpressionToken> tokens, double left,
    double fontSize, double gapEm) noexcept
{
    return LayoutMathematicalExpressionImpl(tokens, left, fontSize, gapEm);
}

CalculationValue CalculationValue::Vector(std::vector<double> value)
{
    CalculationValue result;
    result.type = CalculationValueType::Vector;
    result.vector = std::move(value);
    return result;
}

CalculationValue CalculationValue::Matrix(MatrixData value)
{
    CalculationValue result;
    result.type = CalculationValueType::Matrix;
    result.matrix = std::move(value);
    return result;
}

CalculationValue CalculationValue::Scalar(double value)
{
    CalculationValue result;
    result.type = CalculationValueType::Scalar;
    result.scalar = value;
    return result;
}

bool CalculationValue::IsValid() const noexcept
{
    switch (type)
    {
    case CalculationValueType::Scalar: return std::isfinite(scalar);
    case CalculationValueType::Vector:
        return !vector.empty() && IsFinite(vector);
    case CalculationValueType::Matrix:
        return matrix.IsValid() && IsFinite(matrix.Values());
    default: return false;
    }
}

std::optional<CalculationOperandSource> GetCalculationOperandSource(
    const MatrixCalculationOperation& operation,
    CalculationOperandRole role) noexcept
{
    const auto signature = GetCalculationOperationSignature(operation.type);
    if (!signature) return std::nullopt;
    const auto found = std::find_if(signature->inputs.begin(),
        signature->inputs.begin() + signature->inputCount,
        [role](const auto& slot) { return slot.role == role; });
    if (found == signature->inputs.begin() + signature->inputCount)
        return std::nullopt;
    if (!found->allowsPreviousResult) return CalculationOperandSource::Manual;
    switch (role)
    {
    case CalculationOperandRole::MatrixA:
        return operation.matrixASource;
    case CalculationOperandRole::Vector:
        return operation.matrixVector.vectorSource;
    case CalculationOperandRole::MatrixB:
        return operation.matrixMatrix.matrixBSource;
    case CalculationOperandRole::ScalarK:
        return operation.scalarSource;
    default: return CalculationOperandSource::Manual;
    }
}

std::optional<CalculationValue> GetManualCalculationOperand(
    const MatrixCalculationOperation& operation, CalculationOperandRole role)
{
    const auto signature = GetCalculationOperationSignature(operation.type);
    if (!signature) return std::nullopt;
    const auto found = std::find_if(signature->inputs.begin(),
        signature->inputs.begin() + signature->inputCount,
        [role](const auto& slot) { return slot.role == role; });
    if (found == signature->inputs.begin() + signature->inputCount)
        return std::nullopt;
    switch (role)
    {
    case CalculationOperandRole::MatrixA:
        return CalculationValue::Matrix(operation.type ==
                MatrixCalculationOperationType::MatrixVectorMultiply
            ? operation.matrixVector.matrix : operation.matrixMatrix.matrixA);
    case CalculationOperandRole::Vector:
        return CalculationValue::Vector(operation.matrixVector.manualVector);
    case CalculationOperandRole::MatrixB:
        return CalculationValue::Matrix(operation.matrixMatrix.manualMatrixB);
    case CalculationOperandRole::ScalarK:
        return CalculationValue::Scalar(operation.manualScalar);
    default: return std::nullopt;
    }
}

ResolvedCalculationInputs ResolveCalculationInputs(
    const MatrixCalculationOperation& operation,
    const std::optional<CalculationValue>& previousResult) noexcept
{
    ResolvedCalculationInputs result;
    const auto signature = GetCalculationOperationSignature(operation.type);
    if (!signature) return result;
    result.valueCount = signature->inputCount;
    for (std::size_t index = 0; index < signature->inputCount; ++index)
    {
        const auto& slot = signature->inputs[index];
        const auto source = GetCalculationOperandSource(operation, slot.role);
        if (!source || *source < CalculationOperandSource::Manual ||
            *source > CalculationOperandSource::PreviousResult ||
            (*source == CalculationOperandSource::PreviousResult &&
                !slot.allowsPreviousResult))
        {
            result.error = CalculationInputResolutionError::InvalidOperation;
            return result;
        }
        if (*source == CalculationOperandSource::Manual)
        {
            auto value = GetManualCalculationOperand(operation, slot.role);
            if (!value || !value->IsValid() ||
                value->type != slot.requiredType)
            {
                result.error =
                    CalculationInputResolutionError::InvalidManualValue;
                return result;
            }
            result.values[index] = std::move(*value);
        }
        else
        {
            if (!previousResult)
            {
                result.error =
                    CalculationInputResolutionError::MissingPreviousResult;
                return result;
            }
            if (!previousResult->IsValid() ||
                previousResult->type != slot.requiredType)
            {
                result.error = CalculationInputResolutionError::
                    PreviousResultTypeMismatch;
                return result;
            }
            result.values[index] = *previousResult;
        }
    }
    result.valid = true;
    result.error = CalculationInputResolutionError::None;
    return result;
}

MatrixVectorMultiplyResult MultiplyMatrixVector(const MatrixData& matrix,
    std::span<const double> vector) noexcept
{
    MatrixVectorMultiplyResult result;
    if (!matrix.IsValid()) return result;
    if (matrix.Columns() != vector.size())
    { result.error = MatrixVectorMultiplyError::DimensionMismatch; return result; }
    if (!IsFinite(matrix.Values()) || !IsFinite(vector))
    { result.error = MatrixVectorMultiplyError::NonFiniteValue; return result; }
    result.values.assign(matrix.Rows(), 0.0);
    for (std::size_t row = 0; row < matrix.Rows(); ++row)
        for (std::size_t column = 0; column < matrix.Columns(); ++column)
        {
            result.values[row] += *matrix.ValueAt(row, column) * vector[column];
            if (!std::isfinite(result.values[row]))
            { result.values.clear(); result.error = MatrixVectorMultiplyError::NonFiniteValue; return result; }
        }
    result.error = MatrixVectorMultiplyError::None;
    return result;
}

MatrixMatrixMultiplyResult MultiplyMatrixMatrix(const MatrixData& left,
    const MatrixData& right) noexcept
{
    MatrixMatrixMultiplyResult result;
    if (!left.IsValid() || !right.IsValid()) return result;
    if (left.Columns() != right.Rows())
    {
        result.error = MatrixMatrixMultiplyError::DimensionMismatch;
        return result;
    }
    if (!IsFinite(left.Values()) || !IsFinite(right.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    std::vector<double> values(left.Rows() * right.Columns(), 0.0);
    for (std::size_t row = 0; row < left.Rows(); ++row)
        for (std::size_t column = 0; column < right.Columns(); ++column)
            for (std::size_t inner = 0; inner < left.Columns(); ++inner)
            {
                auto& value = values[row * right.Columns() + column];
                value += *left.ValueAt(row, inner) *
                    *right.ValueAt(inner, column);
                if (!std::isfinite(value))
                {
                    result.error = MatrixMatrixMultiplyError::NonFiniteValue;
                    return result;
                }
            }
    result.value = MatrixData(left.Rows(), right.Columns(), std::move(values));
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

MatrixOperationResult EvaluateMatrixElementwise(const MatrixData& left,
    const MatrixData& right, MatrixElementwiseOperation operation) noexcept
{
    MatrixOperationResult result;
    if (!left.IsValid() || !right.IsValid()) return result;
    if (left.Rows() != right.Rows() || left.Columns() != right.Columns())
    {
        result.error = MatrixMatrixMultiplyError::DimensionMismatch;
        return result;
    }
    if (!IsFinite(left.Values()) || !IsFinite(right.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    std::vector<double> values(left.Values().size());
    for (std::size_t index = 0; index < values.size(); ++index)
    {
        switch (operation)
        {
        case MatrixElementwiseOperation::Add:
            values[index] = left.Values()[index] + right.Values()[index];
            break;
        case MatrixElementwiseOperation::Subtract:
            values[index] = left.Values()[index] - right.Values()[index];
            break;
        case MatrixElementwiseOperation::HadamardProduct:
            values[index] = left.Values()[index] * right.Values()[index];
            break;
        default: return result;
        }
        if (!std::isfinite(values[index]))
        {
            result.error = MatrixMatrixMultiplyError::NonFiniteValue;
            return result;
        }
    }
    result.value = MatrixData(left.Rows(), left.Columns(), std::move(values));
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

MatrixOperationResult TransposeMatrix(const MatrixData& value) noexcept
{
    MatrixOperationResult result;
    if (!value.IsValid() || value.Rows() > kMaximumCalculationMatrixRows ||
        value.Columns() > kMaximumCalculationMatrixColumns) return result;
    if (!IsFinite(value.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    std::vector<double> values(value.Rows() * value.Columns());
    for (std::size_t row = 0; row < value.Rows(); ++row)
        for (std::size_t column = 0; column < value.Columns(); ++column)
            values[column * value.Rows() + row] = *value.ValueAt(row, column);
    result.value = MatrixData(value.Columns(), value.Rows(), std::move(values));
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

MatrixOperationResult PowerMatrix(const MatrixData& value,
    std::uint32_t exponent) noexcept
{
    MatrixOperationResult result;
    if (!value.IsValid() || value.Rows() != value.Columns() || exponent > 8 ||
        value.Rows() > kMaximumCalculationMatrixRows)
        return result;
    if (!IsFinite(value.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    std::vector<double> identity(value.Rows() * value.Columns(), 0.0);
    for (std::size_t index = 0; index < value.Rows(); ++index)
        identity[index * value.Columns() + index] = 1.0;
    MatrixData current(value.Rows(), value.Columns(), std::move(identity));
    for (std::uint32_t stage = 0; stage < exponent; ++stage)
    {
        auto product = MultiplyMatrixMatrix(current, value);
        if (!product.IsValid())
        {
            result.error = product.error;
            return result;
        }
        current = std::move(product.value);
    }
    result.value = std::move(current);
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

MatrixOperationResult MultiplyScalarMatrix(double scalar,
    const MatrixData& value) noexcept
{
    MatrixOperationResult result;
    if (!value.IsValid() || value.Rows() > kMaximumCalculationMatrixRows ||
        value.Columns() > kMaximumCalculationMatrixColumns) return result;
    if (!std::isfinite(scalar) || !IsFinite(value.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    std::vector<double> values(value.Values().begin(), value.Values().end());
    for (auto& entry : values)
    {
        entry *= scalar;
        if (!std::isfinite(entry))
        {
            result.error = MatrixMatrixMultiplyError::NonFiniteValue;
            return result;
        }
    }
    result.value = MatrixData(value.Rows(), value.Columns(), std::move(values));
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

ScalarCalculationResult TraceMatrix(const MatrixData& value) noexcept
{
    ScalarCalculationResult result;
    if (!value.IsValid() || value.Rows() != value.Columns() ||
        value.Rows() > kMaximumCalculationMatrixRows) return result;
    if (!IsFinite(value.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    double trace = 0.0;
    for (std::size_t index = 0; index < value.Rows(); ++index)
    {
        trace += *value.ValueAt(index, index);
        if (!std::isfinite(trace))
        {
            result.error = MatrixMatrixMultiplyError::NonFiniteValue;
            return result;
        }
    }
    result.value = trace;
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

ScalarCalculationResult DeterminantMatrix(const MatrixData& value) noexcept
{
    ScalarCalculationResult result;
    if (!value.IsValid() || value.Rows() != value.Columns() ||
        value.Rows() > kMaximumCalculationMatrixRows) return result;
    if (!IsFinite(value.Values()))
    {
        result.error = MatrixMatrixMultiplyError::NonFiniteValue;
        return result;
    }
    const std::size_t size = value.Rows();
    std::vector<double> working(value.Values().begin(), value.Values().end());
    double determinant = 1.0;
    int sign = 1;
    for (std::size_t pivot = 0; pivot < size; ++pivot)
    {
        std::size_t pivotRow = pivot;
        for (std::size_t row = pivot + 1; row < size; ++row)
            if (std::abs(working[row * size + pivot]) >
                std::abs(working[pivotRow * size + pivot])) pivotRow = row;
        if (working[pivotRow * size + pivot] == 0.0)
        {
            result.value = 0.0;
            result.error = MatrixMatrixMultiplyError::None;
            return result;
        }
        if (pivotRow != pivot)
        {
            for (std::size_t column = 0; column < size; ++column)
                std::swap(working[pivot * size + column],
                    working[pivotRow * size + column]);
            sign = -sign;
        }
        const double pivotValue = working[pivot * size + pivot];
        determinant *= pivotValue;
        if (!std::isfinite(determinant))
        {
            result.error = MatrixMatrixMultiplyError::NonFiniteValue;
            return result;
        }
        for (std::size_t row = pivot + 1; row < size; ++row)
        {
            const double factor = working[row * size + pivot] / pivotValue;
            for (std::size_t column = pivot + 1; column < size; ++column)
            {
                auto& entry = working[row * size + column];
                entry -= factor * working[pivot * size + column];
                if (!std::isfinite(entry))
                {
                    result.error = MatrixMatrixMultiplyError::NonFiniteValue;
                    return result;
                }
            }
            working[row * size + pivot] = 0.0;
        }
    }
    result.value = sign * determinant;
    result.error = MatrixMatrixMultiplyError::None;
    return result;
}

namespace
{
bool ValidAlgorithmMatrix(const MatrixData& value, bool augmented = false)
{
    return value.IsValid() && value.Rows() <= kMaximumCalculationMatrixRows &&
        value.Columns() <= (augmented ? 2 * kMaximumCalculationMatrixColumns
                                     : kMaximumCalculationMatrixColumns) &&
        IsFinite(value.Values());
}

MatrixData ApplyRowOperationCore(const MatrixData& matrix,
    const ElementaryRowOperation& operation)
{
    auto values = matrix.Values();
    const auto columns = matrix.Columns();
    const auto rowOffset = [columns](std::size_t row) {
        return row * columns;
    };
    if (operation.type == ElementaryRowOperationType::Swap)
        for (std::size_t column = 0; column < columns; ++column)
            std::swap(values[rowOffset(operation.targetRow) + column],
                values[rowOffset(operation.sourceRow) + column]);
    else if (operation.type == ElementaryRowOperationType::Scale)
        for (std::size_t column = 0; column < columns; ++column)
            values[rowOffset(operation.targetRow) + column] *= operation.scalar;
    else
        for (std::size_t column = 0; column < columns; ++column)
            values[rowOffset(operation.targetRow) + column] += operation.scalar *
                values[rowOffset(operation.sourceRow) + column];
    for (auto& value : values)
    {
        if (std::abs(value) <= kMatrixEliminationTolerance) value = 0.0;
        else if (std::abs(value - 1.0) <= kMatrixEliminationTolerance)
            value = 1.0;
        else if (std::abs(value + 1.0) <= kMatrixEliminationTolerance)
            value = -1.0;
    }
    return MatrixData(matrix.Rows(), columns, std::move(values));
}

MatrixAlgorithmTrace BuildEliminationTrace(const MatrixData& initial,
    std::size_t pivotColumnLimit, bool reduced, std::size_t augmentedSplit)
{
    MatrixAlgorithmTrace trace;
    if (!ValidAlgorithmMatrix(initial, augmentedSplit != 0) ||
        pivotColumnLimit == 0 || pivotColumnLimit > initial.Columns())
        return trace;
    trace.initialMatrix = initial;
    trace.augmentedSplitColumn = augmentedSplit;
    MatrixData working = initial;
    std::size_t pivotRow = 0;
    for (std::size_t column = 0;
        column < pivotColumnLimit && pivotRow < working.Rows(); ++column)
    {
        std::size_t candidate = pivotRow;
        double largest = 0.0;
        for (std::size_t row = pivotRow; row < working.Rows(); ++row)
        {
            const double magnitude = std::abs(*working.ValueAt(row, column));
            if (magnitude > largest)
            {
                largest = magnitude;
                candidate = row;
            }
        }
        if (largest <= kMatrixEliminationTolerance) continue;
        const auto append = [&](const ElementaryRowOperation& operation,
            MatrixData& value, MatrixAlgorithmTrace& output) {
            MatrixAlgorithmStep step;
            step.before = value;
            step.operation = operation;
            step.after = ApplyRowOperationCore(value, operation);
            if (!step.after.IsValid() || !IsFinite(step.after.Values()))
                return false;
            value = step.after;
            output.steps.push_back(std::move(step));
            return true;
        };
        if (candidate != pivotRow && !append({
                ElementaryRowOperationType::Swap, pivotRow, candidate, 1.0},
                working, trace)) return {};
        double pivot = *working.ValueAt(pivotRow, column);
        if (reduced && std::abs(pivot - 1.0) > kMatrixEliminationTolerance)
        {
            if (!append({ElementaryRowOperationType::Scale, pivotRow, 0,
                    1.0 / pivot}, working, trace)) return {};
            pivot = 1.0;
        }
        const std::size_t beginRow = reduced ? 0 : pivotRow + 1;
        for (std::size_t row = beginRow; row < working.Rows(); ++row)
        {
            if (row == pivotRow) continue;
            const double entry = *working.ValueAt(row, column);
            if (std::abs(entry) <= kMatrixEliminationTolerance) continue;
            const double factor = -entry / pivot;
            if (!append({ElementaryRowOperationType::Replace, row, pivotRow,
                    factor}, working, trace)) return {};
        }
        ++pivotRow;
    }
    trace.finalMatrix = working;
    trace.status = MatrixAlgorithmStatus::Complete;
    return trace;
}
}

bool ValidateElementaryRowOperation(const MatrixData& matrix,
    const ElementaryRowOperation& operation) noexcept
{
    if (!ValidAlgorithmMatrix(matrix) ||
        operation.targetRow >= matrix.Rows() ||
        !std::isfinite(operation.scalar)) return false;
    switch (operation.type)
    {
    case ElementaryRowOperationType::Swap:
        return operation.sourceRow < matrix.Rows() &&
            operation.sourceRow != operation.targetRow;
    case ElementaryRowOperationType::Scale:
        return std::abs(operation.scalar) > kMatrixEliminationTolerance;
    case ElementaryRowOperationType::Replace:
        return operation.sourceRow < matrix.Rows() &&
            operation.sourceRow != operation.targetRow &&
            std::abs(operation.scalar) > kMatrixEliminationTolerance;
    default: return false;
    }
}

MatrixOperationResult ApplyElementaryRowOperation(const MatrixData& matrix,
    const ElementaryRowOperation& operation) noexcept
{
    MatrixOperationResult result;
    if (!ValidateElementaryRowOperation(matrix, operation)) return result;
    result.value = ApplyRowOperationCore(matrix, operation);
    result.error = result.value.IsValid() && IsFinite(result.value.Values())
        ? MatrixMatrixMultiplyError::None
        : MatrixMatrixMultiplyError::NonFiniteValue;
    return result;
}

std::wstring FormatElementaryRowOperation(
    const ElementaryRowOperation& operation)
{
    std::wstring result;
    const auto tokens = RowOperationExpressionTokens(operation);
    for (std::size_t index = 0; index < tokens.size(); ++index)
    {
        if (index != 0) result += L" ";
        result += tokens[index].text;
    }
    return result;
}

MatrixAlgorithmResult RowEchelonForm(const MatrixData& value) noexcept
{
    MatrixAlgorithmResult result;
    result.trace = BuildEliminationTrace(value, value.Columns(), false, 0);
    result.status = result.trace.status;
    result.value = result.trace.finalMatrix;
    return result;
}

MatrixAlgorithmResult ReducedRowEchelonForm(const MatrixData& value) noexcept
{
    MatrixAlgorithmResult result;
    result.trace = BuildEliminationTrace(value, value.Columns(), true, 0);
    result.status = result.trace.status;
    result.value = result.trace.finalMatrix;
    return result;
}

MatrixAlgorithmResult InvertMatrix(const MatrixData& value) noexcept
{
    MatrixAlgorithmResult result;
    if (!ValidAlgorithmMatrix(value) || value.Rows() != value.Columns())
        return result;
    const auto size = value.Rows();
    std::vector<double> augmented;
    augmented.reserve(size * size * 2);
    for (std::size_t row = 0; row < size; ++row)
    {
        for (std::size_t column = 0; column < size; ++column)
            augmented.push_back(*value.ValueAt(row, column));
        for (std::size_t column = 0; column < size; ++column)
            augmented.push_back(row == column ? 1.0 : 0.0);
    }
    result.trace = BuildEliminationTrace(MatrixData(size, size * 2,
        std::move(augmented)), size, true, size);
    if (result.trace.status != MatrixAlgorithmStatus::Complete) return result;
    for (std::size_t row = 0; row < size; ++row)
        for (std::size_t column = 0; column < size; ++column)
            if (std::abs(*result.trace.finalMatrix.ValueAt(row, column) -
                    (row == column ? 1.0 : 0.0)) >
                kMatrixEliminationTolerance)
            {
                result.trace.status = MatrixAlgorithmStatus::Singular;
                result.status = MatrixAlgorithmStatus::Singular;
                return result;
            }
    std::vector<double> inverse;
    inverse.reserve(size * size);
    for (std::size_t row = 0; row < size; ++row)
        for (std::size_t column = 0; column < size; ++column)
            inverse.push_back(*result.trace.finalMatrix.ValueAt(row,
                size + column));
    result.value = MatrixData(size, size, std::move(inverse));
    result.status = result.value.IsValid() ? MatrixAlgorithmStatus::Complete
                                          : MatrixAlgorithmStatus::Invalid;
    return result;
}

bool ValidateMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence) noexcept
{
    if (sequence.operations.size() > kMaximumCalculationOperations ||
        sequence.nextOperationId == 0 ||
        !std::isfinite(sequence.presentation.fontSize) ||
        sequence.presentation.fontSize < 8.0 ||
        sequence.presentation.fontSize > 96.0) return false;
    std::set<CalculationOperationId> ids;
    CalculationOperationId maximum = 0;
    for (const auto& operation : sequence.operations)
    {
        const auto signature = GetCalculationOperationSignature(operation.type);
        if (operation.id == 0 || !ids.insert(operation.id).second ||
            !signature ||
            !std::isfinite(operation.durationSeconds) ||
            !std::isfinite(operation.manualScalar) ||
            operation.scalarSource < CalculationOperandSource::Manual ||
            operation.scalarSource > CalculationOperandSource::PreviousResult ||
            operation.durationSeconds <= 0.0 || operation.durationSeconds > 3600.0 ||
            operation.easing < Animation::AnimationCurve::Linear ||
            operation.easing > Animation::AnimationCurve::EaseInOut) return false;
        for (std::size_t index = 0; index < signature->inputCount; ++index)
        {
            const auto& slot = signature->inputs[index];
            const auto source = GetCalculationOperandSource(operation, slot.role);
            const auto manual = GetManualCalculationOperand(operation, slot.role);
            if (!source || *source < CalculationOperandSource::Manual ||
                *source > CalculationOperandSource::PreviousResult ||
                !manual || !manual->IsValid() || manual->type != slot.requiredType)
                return false;
            if (manual->type == CalculationValueType::Matrix &&
                (manual->matrix.Rows() > kMaximumCalculationMatrixRows ||
                    manual->matrix.Columns() >
                        kMaximumCalculationMatrixColumns)) return false;
            if (manual->type == CalculationValueType::Vector &&
                manual->vector.size() > kMaximumCalculationVectorLength)
                return false;
        }
        if (operation.type == MatrixCalculationOperationType::MatrixPower &&
            operation.matrixPowerExponent > 8) return false;
        maximum = (std::max)(maximum, operation.id);
    }
    return sequence.operations.empty() || sequence.nextOperationId > maximum;
}

ResolvedCalculationSequence ResolveMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence) noexcept
{
    ResolvedCalculationSequence result;
    if (!ValidateMatrixCalculationSequence(sequence)) return result;
    std::optional<CalculationValue> previous;
    for (const auto& source : sequence.operations)
    {
        if (!source.enabled) continue;
        ResolvedMatrixCalculationOperation operation;
        operation.id = source.id;
        operation.type = source.type;
        operation.matrixPowerExponent = source.matrixPowerExponent;
        const auto inputs = ResolveCalculationInputs(source, previous);
        if (!inputs.valid)
        {
            result.error = inputs.error ==
                    CalculationInputResolutionError::MissingPreviousResult
                ? CalculationResolutionError::MissingPreviousResult
                : inputs.error == CalculationInputResolutionError::
                    PreviousResultTypeMismatch
                    ? CalculationResolutionError::PreviousResultTypeMismatch
                    : CalculationResolutionError::InvalidOperation;
            return result;
        }
        const auto signature = *GetCalculationOperationSignature(source.type);
        for (std::size_t input = 0; input < signature.inputCount; ++input)
        {
            switch (signature.inputs[input].role)
            {
            case CalculationOperandRole::MatrixA:
                operation.matrix = inputs.values[input].matrix; break;
            case CalculationOperandRole::Vector:
                operation.vector = inputs.values[input].vector; break;
            case CalculationOperandRole::MatrixB:
                operation.rightMatrix = inputs.values[input].matrix; break;
            case CalculationOperandRole::ScalarK:
                operation.scalar = inputs.values[input].scalar; break;
            }
        }
        if (source.type == MatrixCalculationOperationType::MatrixVectorMultiply)
        {
            const auto arithmetic = MultiplyMatrixVector(operation.matrix,
                operation.vector);
            if (!arithmetic.IsValid())
            {
                result.error = arithmetic.error == MatrixVectorMultiplyError::NonFiniteValue
                    ? CalculationResolutionError::NonFiniteValue
                    : CalculationResolutionError::InvalidDimensions;
                return result;
            }
            operation.result = CalculationValue::Vector(arithmetic.values);
        }
        else
        {
            MatrixOperationResult arithmetic;
            switch (source.type)
            {
            case MatrixCalculationOperationType::MatrixMatrixMultiply:
            {
                const auto product = MultiplyMatrixMatrix(operation.matrix,
                    operation.rightMatrix);
                arithmetic.error = product.error;
                arithmetic.value = product.value;
                break;
            }
            case MatrixCalculationOperationType::MatrixAdd:
                arithmetic = EvaluateMatrixElementwise(operation.matrix,
                    operation.rightMatrix, MatrixElementwiseOperation::Add);
                break;
            case MatrixCalculationOperationType::MatrixSubtract:
                arithmetic = EvaluateMatrixElementwise(operation.matrix,
                    operation.rightMatrix,
                    MatrixElementwiseOperation::Subtract);
                break;
            case MatrixCalculationOperationType::MatrixHadamardProduct:
                arithmetic = EvaluateMatrixElementwise(operation.matrix,
                    operation.rightMatrix,
                    MatrixElementwiseOperation::HadamardProduct);
                break;
            case MatrixCalculationOperationType::MatrixTranspose:
                arithmetic = TransposeMatrix(operation.matrix);
                break;
            case MatrixCalculationOperationType::MatrixPower:
                arithmetic = PowerMatrix(operation.matrix,
                    source.matrixPowerExponent);
                break;
            case MatrixCalculationOperationType::MatrixRowEchelonForm:
            {
                const auto reduction = RowEchelonForm(operation.matrix);
                arithmetic.error = reduction.IsValid()
                    ? MatrixMatrixMultiplyError::None
                    : MatrixMatrixMultiplyError::InvalidMatrix;
                arithmetic.value = reduction.value;
                break;
            }
            case MatrixCalculationOperationType::MatrixReducedRowEchelonForm:
            {
                const auto reduction = ReducedRowEchelonForm(operation.matrix);
                arithmetic.error = reduction.IsValid()
                    ? MatrixMatrixMultiplyError::None
                    : MatrixMatrixMultiplyError::InvalidMatrix;
                arithmetic.value = reduction.value;
                break;
            }
            case MatrixCalculationOperationType::MatrixInverse:
            {
                const auto inverse = InvertMatrix(operation.matrix);
                arithmetic.error = inverse.IsValid()
                    ? MatrixMatrixMultiplyError::None
                    : MatrixMatrixMultiplyError::InvalidMatrix;
                arithmetic.value = inverse.value;
                break;
            }
            case MatrixCalculationOperationType::ScalarMatrixMultiply:
                arithmetic = MultiplyScalarMatrix(operation.scalar,
                    operation.matrix);
                break;
            case MatrixCalculationOperationType::MatrixTrace:
            case MatrixCalculationOperationType::MatrixDeterminant:
            {
                const auto scalarResult = source.type ==
                        MatrixCalculationOperationType::MatrixTrace
                    ? TraceMatrix(operation.matrix)
                    : DeterminantMatrix(operation.matrix);
                if (!scalarResult.IsValid())
                {
                    result.error = scalarResult.error ==
                            MatrixMatrixMultiplyError::NonFiniteValue
                        ? CalculationResolutionError::NonFiniteValue
                        : CalculationResolutionError::InvalidDimensions;
                    return result;
                }
                operation.result = CalculationValue::Scalar(scalarResult.value);
                previous = operation.result;
                result.operations.push_back(std::move(operation));
                continue;
            }
            default:
                result.error = CalculationResolutionError::InvalidOperation;
                return result;
            }
            if (!arithmetic.IsValid())
            {
                result.error = arithmetic.error ==
                        MatrixMatrixMultiplyError::NonFiniteValue
                    ? CalculationResolutionError::NonFiniteValue
                    : CalculationResolutionError::InvalidDimensions;
                return result;
            }
            operation.result = CalculationValue::Matrix(arithmetic.value);
        }
        previous = operation.result;
        result.operations.push_back(std::move(operation));
    }
    result.valid = true;
    result.error = CalculationResolutionError::None;
    result.finalResult = previous;
    return result;
}

MatrixCalculationPlan BuildMatrixCalculationPlan(
    const ResolvedMatrixCalculationOperation& operation) noexcept
{
    MatrixCalculationPlan result;
    result.operation = operation;
    result.result = operation.result;
    result.presentationSteps.push_back({CalculationPresentationStepKind::ShowOperands});
    if (operation.type == MatrixCalculationOperationType::MatrixVectorMultiply)
    {
        const auto arithmetic = MultiplyMatrixVector(operation.matrix,
            operation.vector);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Vector ||
            arithmetic.values != operation.result.vector) return {};
        for (std::size_t row = 0; row < operation.matrix.Rows(); ++row)
        {
            std::vector<CalculationProductTerm> terms;
            for (std::size_t column = 0; column < operation.matrix.Columns(); ++column)
            {
                const double a = *operation.matrix.ValueAt(row, column);
                const double v = operation.vector[column];
                terms.push_back({row, column, a, v, a * v});
            }
            result.presentationSteps.push_back({CalculationPresentationStepKind::SelectRow, row, 0});
            result.presentationSteps.push_back({CalculationPresentationStepKind::PairTerms, row, 0, terms});
            result.presentationSteps.push_back({CalculationPresentationStepKind::MultiplyTerms, row, 0, terms});
            result.presentationSteps.push_back({CalculationPresentationStepKind::SumTerms, row, 0, terms, arithmetic.values[row]});
            result.presentationSteps.push_back({CalculationPresentationStepKind::ResolveComponent, row, 0, terms, arithmetic.values[row]});
        }
    }
    else if (operation.type ==
        MatrixCalculationOperationType::MatrixMatrixMultiply)
    {
        const auto arithmetic = MultiplyMatrixMatrix(operation.matrix,
            operation.rightMatrix);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Matrix ||
            arithmetic.value.Rows() != operation.result.matrix.Rows() ||
            arithmetic.value.Columns() != operation.result.matrix.Columns() ||
            arithmetic.value.Values() != operation.result.matrix.Values()) return {};
        for (std::size_t row = 0; row < arithmetic.value.Rows(); ++row)
            for (std::size_t targetColumn = 0;
                targetColumn < arithmetic.value.Columns(); ++targetColumn)
            {
                std::vector<CalculationProductTerm> terms;
                for (std::size_t inner = 0; inner < operation.matrix.Columns(); ++inner)
                {
                    const double left = *operation.matrix.ValueAt(row, inner);
                    const double right = *operation.rightMatrix.ValueAt(inner,
                        targetColumn);
                    terms.push_back({row, inner, left, right, left * right});
                }
                const double sum = *arithmetic.value.ValueAt(row, targetColumn);
                result.presentationSteps.push_back({CalculationPresentationStepKind::SelectRow, row, targetColumn});
                result.presentationSteps.push_back({CalculationPresentationStepKind::PairTerms, row, targetColumn, terms});
                result.presentationSteps.push_back({CalculationPresentationStepKind::MultiplyTerms, row, targetColumn, terms});
                result.presentationSteps.push_back({CalculationPresentationStepKind::SumTerms, row, targetColumn, terms, sum});
                result.presentationSteps.push_back({CalculationPresentationStepKind::ResolveComponent, row, targetColumn, terms, sum});
            }
    }
    else if (operation.type == MatrixCalculationOperationType::MatrixAdd ||
        operation.type == MatrixCalculationOperationType::MatrixSubtract ||
        operation.type ==
            MatrixCalculationOperationType::MatrixHadamardProduct)
    {
        const auto elementwise = operation.type ==
                MatrixCalculationOperationType::MatrixAdd
            ? MatrixElementwiseOperation::Add
            : operation.type == MatrixCalculationOperationType::MatrixSubtract
            ? MatrixElementwiseOperation::Subtract
            : MatrixElementwiseOperation::HadamardProduct;
        const auto arithmetic = EvaluateMatrixElementwise(operation.matrix,
            operation.rightMatrix, elementwise);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Matrix ||
            arithmetic.value.Values() != operation.result.matrix.Values())
            return {};
        for (std::size_t row = 0; row < arithmetic.value.Rows(); ++row)
            for (std::size_t column = 0; column < arithmetic.value.Columns();
                ++column)
            {
                const double left = *operation.matrix.ValueAt(row, column);
                const double right = *operation.rightMatrix.ValueAt(row, column);
                const double value = *arithmetic.value.ValueAt(row, column);
                const std::vector<CalculationProductTerm> terms{{row, column,
                    left, right, value}};
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::SelectRow, row, column});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::PairTerms, row, column,
                    terms});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::MultiplyTerms, row,
                    column, terms});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::SumTerms, row, column,
                    terms, value});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::ResolveComponent, row,
                    column, terms, value});
            }
    }
    else if (operation.type == MatrixCalculationOperationType::MatrixTranspose)
    {
        const auto arithmetic = TransposeMatrix(operation.matrix);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            arithmetic.value.Values() != operation.result.matrix.Values())
            return {};
        for (std::size_t row = 0; row < operation.matrix.Rows(); ++row)
            for (std::size_t column = 0; column < operation.matrix.Columns();
                ++column)
            {
                const double value = *operation.matrix.ValueAt(row, column);
                CalculationPresentationStep select{
                    CalculationPresentationStepKind::SelectRow, row, column};
                select.targetRow = column;
                select.targetColumn = row;
                result.presentationSteps.push_back(select);
                auto mapping = select;
                mapping.kind = CalculationPresentationStepKind::PairTerms;
                mapping.terms = {{row, column, value, value, value}};
                result.presentationSteps.push_back(mapping);
                auto resolve = mapping;
                resolve.kind = CalculationPresentationStepKind::ResolveComponent;
                resolve.sum = value;
                result.presentationSteps.push_back(resolve);
            }
    }
    else if (operation.type == MatrixCalculationOperationType::MatrixPower)
    {
        const auto arithmetic = PowerMatrix(operation.matrix,
            operation.matrixPowerExponent);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            arithmetic.value.Values() != operation.result.matrix.Values())
            return {};
        MatrixData stage(operation.matrix.Rows(), operation.matrix.Columns(),
            std::vector<double>(operation.matrix.Rows() *
                operation.matrix.Columns(), 0.0));
        std::vector<double> identity(stage.Rows() * stage.Columns(), 0.0);
        for (std::size_t index = 0; index < stage.Rows(); ++index)
            identity[index * stage.Columns() + index] = 1.0;
        stage = MatrixData(stage.Rows(), stage.Columns(), std::move(identity));
        for (std::uint32_t exponent = 0;
            exponent <= operation.matrixPowerExponent; ++exponent)
        {
            CalculationPresentationStep power{
                CalculationPresentationStepKind::ResolveComponent};
            power.exponentStage = exponent;
            power.matrixSnapshot = stage;
            result.presentationSteps.push_back(std::move(power));
            if (exponent < operation.matrixPowerExponent)
                stage = MultiplyMatrixMatrix(stage, operation.matrix).value;
        }
    }
    else if (operation.type ==
            MatrixCalculationOperationType::MatrixRowEchelonForm ||
        operation.type ==
            MatrixCalculationOperationType::MatrixReducedRowEchelonForm ||
        operation.type == MatrixCalculationOperationType::MatrixInverse)
    {
        const auto algorithm = operation.type ==
                MatrixCalculationOperationType::MatrixRowEchelonForm
            ? RowEchelonForm(operation.matrix)
            : operation.type ==
                    MatrixCalculationOperationType::MatrixReducedRowEchelonForm
                ? ReducedRowEchelonForm(operation.matrix)
                : InvertMatrix(operation.matrix);
        if (!algorithm.IsValid() || !operation.result.IsValid() ||
            operation.result.type != CalculationValueType::Matrix ||
            algorithm.value.Rows() != operation.result.matrix.Rows() ||
            algorithm.value.Columns() != operation.result.matrix.Columns() ||
            algorithm.value.Values() != operation.result.matrix.Values())
            return {};
        result.presentationSteps.front().matrixSnapshot =
            algorithm.trace.initialMatrix;
        result.presentationSteps.front().augmentedSplitColumn =
            algorithm.trace.augmentedSplitColumn;
        for (const auto& algorithmStep : algorithm.trace.steps)
        {
            CalculationPresentationStep highlight;
            highlight.kind =
                CalculationPresentationStepKind::HighlightRowOperation;
            highlight.row = algorithmStep.operation.targetRow;
            highlight.targetRow = algorithmStep.operation.sourceRow;
            highlight.matrixBefore = algorithmStep.before;
            highlight.matrixSnapshot = algorithmStep.before;
            highlight.rowOperation = algorithmStep.operation;
            highlight.augmentedSplitColumn =
                algorithm.trace.augmentedSplitColumn;
            result.presentationSteps.push_back(highlight);
            auto apply = std::move(highlight);
            apply.kind = CalculationPresentationStepKind::ApplyRowOperation;
            apply.matrixSnapshot = algorithmStep.after;
            result.presentationSteps.push_back(std::move(apply));
        }
        CalculationPresentationStep assembled{
            CalculationPresentationStepKind::AssembleResult};
        assembled.matrixSnapshot = algorithm.trace.finalMatrix;
        assembled.augmentedSplitColumn = algorithm.trace.augmentedSplitColumn;
        result.presentationSteps.push_back(std::move(assembled));
    }
    else if (operation.type ==
        MatrixCalculationOperationType::ScalarMatrixMultiply)
    {
        const auto arithmetic = MultiplyScalarMatrix(operation.scalar,
            operation.matrix);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Matrix ||
            arithmetic.value.Values() != operation.result.matrix.Values())
            return {};
        for (std::size_t row = 0; row < operation.matrix.Rows(); ++row)
            for (std::size_t column = 0;
                column < operation.matrix.Columns(); ++column)
            {
                const double entry = *operation.matrix.ValueAt(row, column);
                const double value = *arithmetic.value.ValueAt(row, column);
                const std::vector<CalculationProductTerm> terms{{row, column,
                    operation.scalar, entry, value}};
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::PairTerms, row, column,
                    terms});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::MultiplyTerms, row,
                    column, terms});
                result.presentationSteps.push_back({
                    CalculationPresentationStepKind::ResolveComponent, row,
                    column, terms, value});
            }
    }
    else if (operation.type == MatrixCalculationOperationType::MatrixTrace)
    {
        const auto arithmetic = TraceMatrix(operation.matrix);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Scalar ||
            operation.result.scalar != arithmetic.value) return {};
        double partial = 0.0;
        std::vector<CalculationProductTerm> terms;
        for (std::size_t index = 0; index < operation.matrix.Rows(); ++index)
        {
            const double entry = *operation.matrix.ValueAt(index, index);
            partial += entry;
            terms.push_back({index, index, entry, 1.0, entry});
            result.presentationSteps.push_back({
                CalculationPresentationStepKind::IdentifyDiagonal, index,
                index, terms, partial});
        }
        result.presentationSteps.push_back({
            CalculationPresentationStepKind::CommitScalarResult,
            {}, {}, terms, arithmetic.value});
    }
    else if (operation.type ==
        MatrixCalculationOperationType::MatrixDeterminant)
    {
        const auto arithmetic = DeterminantMatrix(operation.matrix);
        if (!operation.result.IsValid() || !arithmetic.IsValid() ||
            operation.result.type != CalculationValueType::Scalar ||
            operation.result.scalar != arithmetic.value) return {};
        const auto size = operation.matrix.Rows();
        if (size == 1)
        {
            const double value = operation.matrix.Values().front();
            result.presentationSteps.push_back({
                CalculationPresentationStepKind::IdentifyDiagonal, 0, 0,
                {{0, 0, value, 1.0, value}}, value});
        }
        else if (size == 2)
        {
            const double ad = *operation.matrix.ValueAt(0,0) *
                *operation.matrix.ValueAt(1,1);
            const double bc = *operation.matrix.ValueAt(0,1) *
                *operation.matrix.ValueAt(1,0);
            result.presentationSteps.push_back({
                CalculationPresentationStepKind::MultiplyTerms, 0, 0,
                {{0,0,*operation.matrix.ValueAt(0,0),
                    *operation.matrix.ValueAt(1,1),ad}}, ad});
            result.presentationSteps.push_back({
                CalculationPresentationStepKind::MultiplyTerms, 0, 1,
                {{0,1,*operation.matrix.ValueAt(0,1),
                    *operation.matrix.ValueAt(1,0),bc}}, bc});
            result.presentationSteps.push_back({
                CalculationPresentationStepKind::SumTerms, 0, 0,
                {{0,0,ad,bc,arithmetic.value}}, arithmetic.value});
        }
        else
        {
            std::vector<double> working(operation.matrix.Values().begin(),
                operation.matrix.Values().end());
            int sign = 1;
            for (std::size_t pivot = 0; pivot < size; ++pivot)
            {
                std::size_t pivotRow = pivot;
                for (std::size_t row = pivot + 1; row < size; ++row)
                    if (std::abs(working[row*size+pivot]) >
                        std::abs(working[pivotRow*size+pivot])) pivotRow=row;
                if (working[pivotRow*size+pivot] == 0.0) break;
                if (pivotRow != pivot)
                {
                    for (std::size_t column=0;column<size;++column)
                        std::swap(working[pivot*size+column],
                            working[pivotRow*size+column]);
                    sign=-sign;
                }
                const double pivotValue=working[pivot*size+pivot];
                for(std::size_t row=pivot+1;row<size;++row)
                {
                    const double factor=working[row*size+pivot]/pivotValue;
                    for(std::size_t column=pivot+1;column<size;++column)
                        working[row*size+column]-=
                            factor*working[pivot*size+column];
                    working[row*size+pivot]=0.0;
                }
                CalculationPresentationStep stage{
                    CalculationPresentationStepKind::EliminatePivot,
                    pivot,pivot};
                stage.sum=static_cast<double>(sign);
                stage.targetRow=pivotRow;
                stage.matrixSnapshot=MatrixData(size,size,working);
                result.presentationSteps.push_back(std::move(stage));
            }
        }
        result.presentationSteps.push_back({
            CalculationPresentationStepKind::CommitScalarResult,
            {}, {}, {}, arithmetic.value});
    }
    else return {};
    result.presentationSteps.push_back({CalculationPresentationStepKind::AssembleResult});
    result.presentationSteps.push_back({CalculationPresentationStepKind::Complete});
    result.valid = true;
    return result;
}

EvaluatedMatrixCalculationFrame EvaluateMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence,
    Workflow::TemporalEvaluationContext context) noexcept
{
    EvaluatedMatrixCalculationFrame result;
    const auto resolved = ResolveMatrixCalculationSequence(sequence);
    if (!resolved.valid) return result;
    std::vector<Workflow::TemporalStepTiming> timing;
    timing.reserve(sequence.operations.size());
    for (const auto& operation : sequence.operations)
        timing.push_back({operation.id, operation.enabled,
            operation.durationSeconds, operation.easing});
    const auto active = Workflow::ResolveTemporalStep(timing, context);
    if (!active.valid) return result;
    result.valid = true;
    result.totalDuration = active.totalDuration;
    result.finalResult = resolved.finalResult;
    if (!active.hasActiveStep) return result;
    const auto found = std::find_if(resolved.operations.begin(),
        resolved.operations.end(), [&](const auto& item) { return item.id == active.id; });
    if (found == resolved.operations.end()) return {};
    result.hasActiveOperation = true;
    result.activeOperationId = active.id;
    result.activeSourceIndex = active.sourceIndex;
    result.activeResolvedIndex = static_cast<std::size_t>(found - resolved.operations.begin());
    result.linearProgress = active.linearProgress;
    result.presentationProgress = active.easedProgress;
    result.activePlan = BuildMatrixCalculationPlan(*found);
    if (!result.activePlan.valid) return {};
    const auto count = result.activePlan.presentationSteps.size();
    if (count != 0)
    {
        const double scaled = result.presentationProgress *
            static_cast<double>(count);
        result.activePresentationStepIndex = (std::min)(count - 1,
            static_cast<std::size_t>(scaled));
        result.activePresentationStepProgress = result.presentationProgress >= 1.0
            ? 1.0 : (std::clamp)(scaled - static_cast<double>(
                result.activePresentationStepIndex), 0.0, 1.0);
    }
    return result;
}

EvaluatedMathematicalGeometry BuildMatrixCalculationGeometry(
    const MatrixCalculationSequence& sequence,
    const EvaluatedMatrixCalculationFrame& frame)
{
    if (!frame.valid || !frame.hasActiveOperation || !frame.activePlan.valid)
        return {};
    const auto resolved = ResolveMatrixCalculationSequence(sequence);
    if (!resolved.valid) return {};
    const auto layout = CalculateStructuredLayout(sequence, resolved);
    if (layout.envelope.Width() <= 0.0 || layout.envelope.Height() <= 0.0)
        return {};
    return BuildStructuredGeometry(frame.activePlan, layout,
        frame.activePresentationStepIndex,
        frame.activePresentationStepProgress);
}

CalculationOperationId AddMatrixCalculationOperation(
    MatrixCalculationSequence& sequence, MatrixCalculationOperation operation)
{
    if (sequence.operations.size() >= kMaximumCalculationOperations) return 0;
    if (sequence.nextOperationId == 0) sequence.nextOperationId = 1;
    operation.id = sequence.nextOperationId++;
    sequence.operations.push_back(std::move(operation));
    return sequence.operations.back().id;
}

CalculationOperationId DuplicateMatrixCalculationOperation(
    MatrixCalculationSequence& sequence, CalculationOperationId id)
{
    const auto found = std::find_if(sequence.operations.begin(),
        sequence.operations.end(), [&](const auto& value) { return value.id == id; });
    if (found == sequence.operations.end() ||
        sequence.operations.size() >= kMaximumCalculationOperations) return 0;
    auto copy = *found;
    copy.id = sequence.nextOperationId++;
    sequence.operations.insert(found + 1, copy);
    return copy.id;
}

bool RemoveMatrixCalculationOperation(MatrixCalculationSequence& sequence,
    CalculationOperationId id)
{
    const auto found = std::find_if(sequence.operations.begin(),
        sequence.operations.end(), [&](const auto& value) { return value.id == id; });
    if (found == sequence.operations.end()) return false;
    sequence.operations.erase(found);
    return true;
}

bool MoveMatrixCalculationOperation(MatrixCalculationSequence& sequence,
    CalculationOperationId id, int offset)
{
    const auto found = std::find_if(sequence.operations.begin(),
        sequence.operations.end(), [&](const auto& value) { return value.id == id; });
    if (found == sequence.operations.end()) return false;
    const auto index = static_cast<std::ptrdiff_t>(found - sequence.operations.begin());
    const auto target = index + offset;
    if (target < 0 || target >= static_cast<std::ptrdiff_t>(sequence.operations.size()))
        return false;
    std::iter_swap(sequence.operations.begin() + index,
        sequence.operations.begin() + target);
    return true;
}

bool SwapManualMatrixCalculationOperands(
    MatrixCalculationOperation& operation) noexcept
{
    if (!IsBinaryMatrixCalculationOperation(operation.type) ||
        operation.matrixASource != CalculationOperandSource::Manual ||
        operation.matrixMatrix.matrixBSource !=
            CalculationOperandSource::Manual) return false;
    std::swap(operation.matrixMatrix.matrixA,
        operation.matrixMatrix.manualMatrixB);
    return true;
}

bool ToggleMatrixCalculationOperationEnabled(
    MatrixCalculationSequence& sequence, CalculationOperationId id) noexcept
{
    const auto found = std::find_if(sequence.operations.begin(),
        sequence.operations.end(), [&](const auto& value) { return value.id == id; });
    if (found == sequence.operations.end()) return false;
    found->enabled = !found->enabled;
    return true;
}

CalculationOperationId ReconcileMatrixCalculationSelection(
    const MatrixCalculationSequence& sequence,
    CalculationOperationId selectedId) noexcept
{
    if (std::any_of(sequence.operations.begin(), sequence.operations.end(),
            [&](const auto& operation) { return operation.id == selectedId; }))
        return selectedId;
    return sequence.operations.empty() ? 0 : sequence.operations.front().id;
}

std::wstring FormatCalculationNumber(double value)
{
    if (!std::isfinite(value)) return L"?";
    if (std::abs(value) < 1.0e-12) value = 0.0;
    std::wostringstream stream;
    stream << std::setprecision(8) << std::defaultfloat << value;
    return stream.str();
}
}
