#include "MatrixOperation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace MatrixOperations
{
namespace
{

bool IsMissing(const MatrixData& matrix) noexcept
{
    return matrix.Rows() == 0 && matrix.Columns() == 0 &&
        matrix.ValueCount() == 0;
}

bool ContainsNonFinite(const MatrixData& matrix) noexcept
{
    return std::any_of(matrix.Values().begin(), matrix.Values().end(),
        [](double value) { return !std::isfinite(value); });
}

MatrixDimensionMetadata DimensionsOf(const MatrixOperationStep& step) noexcept
{
    MatrixDimensionMetadata dimensions;
    dimensions.aRows = step.inputA.Rows();
    dimensions.aColumns = step.inputA.Columns();
    if (step.inputB)
    {
        dimensions.bRows = step.inputB->Rows();
        dimensions.bColumns = step.inputB->Columns();
    }
    return dimensions;
}

MatrixValidation ValidateMultiply(const MatrixOperationStep& step) noexcept
{
    MatrixValidation validation;
    validation.aColumns = step.inputA.Columns();
    validation.bRows = step.inputB ? step.inputB->Rows() : 0;

    if (IsMissing(step.inputA))
    {
        validation.code = MatrixValidationCode::MissingA;
    }
    else if (!step.inputA.IsValid())
    {
        validation.code = MatrixValidationCode::InvalidShape;
    }
    else if (!step.inputB || IsMissing(*step.inputB))
    {
        validation.code = MatrixValidationCode::MissingB;
    }
    else if (!step.inputB->IsValid())
    {
        validation.code = MatrixValidationCode::InvalidShape;
    }
    else if (ContainsNonFinite(step.inputA) || ContainsNonFinite(*step.inputB))
    {
        validation.code = MatrixValidationCode::NonFiniteInput;
    }
    else if (step.inputA.Columns() != step.inputB->Rows())
    {
        validation.code = MatrixValidationCode::DimensionMismatch;
    }
    else if (step.inputA.Rows() >
        (std::numeric_limits<std::size_t>::max)() / step.inputB->Columns())
    {
        validation.code = MatrixValidationCode::InvalidShape;
    }
    else
    {
        validation.code = MatrixValidationCode::Valid;
    }
    return validation;
}

std::optional<MatrixData> Multiply(const MatrixData& a, const MatrixData& b,
    MatrixValidation& validation)
{
    std::vector<double> values(a.Rows() * b.Columns(), 0.0);
    for (std::size_t row = 0; row < a.Rows(); ++row)
    {
        for (std::size_t column = 0; column < b.Columns(); ++column)
        {
            double sum = 0.0;
            for (std::size_t inner = 0; inner < a.Columns(); ++inner)
            {
                sum += a.Values()[row * a.Columns() + inner] *
                    b.Values()[inner * b.Columns() + column];
            }
            if (!std::isfinite(sum))
            {
                validation.code = MatrixValidationCode::NonFiniteResult;
                return std::nullopt;
            }
            values[row * b.Columns() + column] = sum;
        }
    }
    return MatrixData(a.Rows(), b.Columns(), std::move(values));
}

bool MoveMatrixRow(MatrixData& matrix, std::size_t from, std::size_t to)
{
    if (!matrix.IsValid() || from >= matrix.Rows() || to >= matrix.Rows())
    {
        return false;
    }
    if (from == to)
    {
        return true;
    }

    std::vector<double> values = matrix.Values();
    const auto columns = matrix.Columns();
    std::vector<double> row(values.begin() + from * columns,
        values.begin() + (from + 1) * columns);
    values.erase(values.begin() + from * columns,
        values.begin() + (from + 1) * columns);
    values.insert(values.begin() + to * columns, row.begin(), row.end());
    matrix = MatrixData(matrix.Rows(), columns, std::move(values));
    return true;
}

bool MoveMatrixColumn(MatrixData& matrix, std::size_t from, std::size_t to)
{
    if (!matrix.IsValid() || from >= matrix.Columns() ||
        to >= matrix.Columns())
    {
        return false;
    }
    if (from == to)
    {
        return true;
    }

    std::vector<double> values;
    values.reserve(matrix.ValueCount());
    for (std::size_t row = 0; row < matrix.Rows(); ++row)
    {
        std::vector<double> rowValues(
            matrix.Values().begin() + row * matrix.Columns(),
            matrix.Values().begin() + (row + 1) * matrix.Columns());
        const double moved = rowValues[from];
        rowValues.erase(rowValues.begin() + from);
        rowValues.insert(rowValues.begin() + to, moved);
        values.insert(values.end(), rowValues.begin(), rowValues.end());
    }
    matrix = MatrixData(matrix.Rows(), matrix.Columns(), std::move(values));
    return true;
}

} // namespace

MatrixOperationHistory::MatrixOperationHistory()
{
    Reset();
}

void MatrixOperationHistory::Reset()
{
    steps_.assign(1, MatrixOperationStep{});
    currentIndex_ = 0;
    latestAppliedMatrix_.reset();
    RecalculateCurrent();
}

void MatrixOperationHistory::SetInitialMatrix(const MatrixData& matrix)
{
    steps_.assign(1, MatrixOperationStep{});
    steps_.front().inputA = matrix;
    currentIndex_ = 0;
    latestAppliedMatrix_.reset();
    RecalculateCurrent();
}

const MatrixOperationStep& MatrixOperationHistory::CurrentStep() const noexcept
{
    return steps_[currentIndex_];
}

std::size_t MatrixOperationHistory::CurrentIndex() const noexcept
{
    return currentIndex_;
}

std::size_t MatrixOperationHistory::StepCount() const noexcept
{
    return steps_.size();
}

bool MatrixOperationHistory::CanGoPrevious() const noexcept
{
    return currentIndex_ > 0;
}

bool MatrixOperationHistory::CanGoNext() const noexcept
{
    return currentIndex_ + 1 < steps_.size();
}

bool MatrixOperationHistory::Previous() noexcept
{
    if (!CanGoPrevious()) return false;
    --currentIndex_;
    return true;
}

bool MatrixOperationHistory::Next() noexcept
{
    if (!CanGoNext()) return false;
    ++currentIndex_;
    return true;
}

void MatrixOperationHistory::SetOperation(MatrixOperationType operation)
{
    BeginEdit();
    steps_[currentIndex_].operation = operation;
    RecalculateCurrent();
}

void MatrixOperationHistory::SetInputA(const MatrixData& matrix)
{
    BeginEdit();
    steps_[currentIndex_].inputA = matrix;
    RecalculateCurrent();
}

void MatrixOperationHistory::SetInputB(const MatrixData& matrix)
{
    BeginEdit();
    steps_[currentIndex_].inputB = matrix;
    RecalculateCurrent();
}

void MatrixOperationHistory::ClearInputB()
{
    BeginEdit();
    steps_[currentIndex_].inputB.reset();
    RecalculateCurrent();
}

bool MatrixOperationHistory::SetCell(MatrixOperand operand, std::size_t row,
    std::size_t column, double value)
{
    if (!std::isfinite(value)) return false;
    MatrixData* matrix = operand == MatrixOperand::A
        ? &steps_[currentIndex_].inputA
        : (steps_[currentIndex_].inputB ? &*steps_[currentIndex_].inputB : nullptr);
    if (!matrix || !matrix->IsValid() || row >= matrix->Rows() ||
        column >= matrix->Columns()) return false;
    const std::size_t rows = matrix->Rows();
    const std::size_t columns = matrix->Columns();
    std::vector<double> values = matrix->Values();
    values[row * columns + column] = value;
    BeginEdit();
    MatrixData replacement(rows, columns, std::move(values));
    if (operand == MatrixOperand::A) steps_[currentIndex_].inputA = std::move(replacement);
    else steps_[currentIndex_].inputB = std::move(replacement);
    RecalculateCurrent();
    return true;
}

bool MatrixOperationHistory::ResizeInputB(std::size_t rows,
    std::size_t columns, double fillValue)
{
    constexpr std::size_t kMaximumEditorCells = 65536;
    if (rows == 0 || columns == 0 || !std::isfinite(fillValue) ||
        rows > kMaximumEditorCells / columns) return false;
    std::vector<double> values(rows * columns, fillValue);
    if (steps_[currentIndex_].inputB)
    {
        const MatrixData& old = *steps_[currentIndex_].inputB;
        for (std::size_t row = 0; row < (std::min)(rows, old.Rows()); ++row)
            for (std::size_t column = 0;
                column < (std::min)(columns, old.Columns()); ++column)
                values[row * columns + column] =
                    old.Values()[row * old.Columns() + column];
    }
    BeginEdit();
    steps_[currentIndex_].inputB = MatrixData(rows, columns, std::move(values));
    RecalculateCurrent();
    return true;
}

bool MatrixOperationHistory::MoveRow(
    MatrixOperand operand, std::size_t from, std::size_t to)
{
    MatrixData* matrix = operand == MatrixOperand::A
        ? &steps_[currentIndex_].inputA
        : (steps_[currentIndex_].inputB ? &*steps_[currentIndex_].inputB : nullptr);
    if (!matrix || !matrix->IsValid() || from >= matrix->Rows() ||
        to >= matrix->Rows())
    {
        return false;
    }
    BeginEdit();
    matrix = operand == MatrixOperand::A
        ? &steps_[currentIndex_].inputA : &*steps_[currentIndex_].inputB;
    const bool moved = MoveMatrixRow(*matrix, from, to);
    if (moved) RecalculateCurrent();
    return moved;
}

bool MatrixOperationHistory::MoveColumn(
    MatrixOperand operand, std::size_t from, std::size_t to)
{
    MatrixData* matrix = operand == MatrixOperand::A
        ? &steps_[currentIndex_].inputA
        : (steps_[currentIndex_].inputB ? &*steps_[currentIndex_].inputB : nullptr);
    if (!matrix || !matrix->IsValid() || from >= matrix->Columns() ||
        to >= matrix->Columns())
    {
        return false;
    }
    BeginEdit();
    matrix = operand == MatrixOperand::A
        ? &steps_[currentIndex_].inputA : &*steps_[currentIndex_].inputB;
    const bool moved = MoveMatrixColumn(*matrix, from, to);
    if (moved) RecalculateCurrent();
    return moved;
}

void MatrixOperationHistory::Recalculate()
{
    RecalculateCurrent();
}

bool MatrixOperationHistory::Apply()
{
    RecalculateCurrent();
    const auto& current = steps_[currentIndex_];
    if (!current.validation.IsValid() || !current.result)
    {
        return false;
    }

    if (currentIndex_ + 1 < steps_.size())
    {
        steps_.erase(steps_.begin() + currentIndex_ + 1, steps_.end());
    }
    latestAppliedMatrix_ = *current.result;

    MatrixOperationStep next;
    next.inputA = *current.result;
    next.operation = current.operation;
    steps_.push_back(std::move(next));
    currentIndex_ = steps_.size() - 1;
    RecalculateCurrent();
    return true;
}

std::optional<MatrixData> MatrixOperationHistory::CurrentResult() const
{
    return steps_[currentIndex_].result;
}

std::optional<MatrixData> MatrixOperationHistory::LatestAppliedMatrix() const
{
    return latestAppliedMatrix_;
}

MatrixOperationHistoryRecord
MatrixOperationHistory::CapturePersistentRecord() const
{
    MatrixOperationHistoryRecord record;
    record.currentIndex = currentIndex_;
    record.latestAppliedMatrix = latestAppliedMatrix_;
    record.entries.reserve(steps_.size());
    for (const auto& step : steps_)
        record.entries.push_back({step.operation, step.inputA, step.inputB});
    return record;
}

std::optional<MatrixOperationHistory>
MatrixOperationHistory::FromPersistentRecord(
    const MatrixOperationHistoryRecord& record)
{
    constexpr std::size_t kMaximumPersistedSteps = 4096;
    if (record.version != kMatrixOperationHistoryRecordVersion ||
        record.entries.empty() || record.entries.size() > kMaximumPersistedSteps ||
        record.currentIndex >= record.entries.size() ||
        (record.latestAppliedMatrix && !record.latestAppliedMatrix->IsValid()))
        return std::nullopt;
    const auto validMatrix = [](const MatrixData& matrix)
    {
        return IsMissing(matrix) || matrix.IsValid();
    };
    for (const auto& step : record.entries)
    {
        if (!validMatrix(step.inputA) ||
            (step.inputB && !step.inputB->IsValid()) ||
            step.operation != MatrixOperationType::Multiply)
            return std::nullopt;
    }
    MatrixOperationHistory result;
    result.steps_.clear();
    result.steps_.reserve(record.entries.size());
    for (const auto& entry : record.entries)
    {
        MatrixOperationStep step;
        step.operation = entry.operation;
        step.inputA = entry.inputA;
        step.inputB = entry.inputB;
        result.steps_.push_back(std::move(step));
    }
    result.currentIndex_ = record.currentIndex;
    result.latestAppliedMatrix_ = record.latestAppliedMatrix;
    // Validation/result/dimension fields are derived, never trusted from disk.
    for (auto& step : result.steps_)
    {
        step.result.reset();
        step.dimensions = DimensionsOf(step);
        step.validation = ValidateMultiply(step);
        if (step.validation.IsValid())
        {
            step.result = Multiply(step.inputA, *step.inputB, step.validation);
            if (step.result)
            {
                step.dimensions.resultRows = step.result->Rows();
                step.dimensions.resultColumns = step.result->Columns();
            }
        }
    }
    return result;
}

void MatrixOperationHistory::BeginEdit()
{
    if (currentIndex_ + 1 < steps_.size())
    {
        steps_.erase(steps_.begin() + currentIndex_ + 1, steps_.end());
        UpdateLatestAppliedAfterTruncation();
    }
}

void MatrixOperationHistory::RecalculateCurrent()
{
    auto& step = steps_[currentIndex_];
    step.result.reset();
    step.dimensions = DimensionsOf(step);

    switch (step.operation)
    {
    case MatrixOperationType::Multiply:
        step.validation = ValidateMultiply(step);
        if (step.validation.IsValid())
        {
            step.result = Multiply(step.inputA, *step.inputB, step.validation);
            if (step.result)
            {
                step.dimensions.resultRows = step.result->Rows();
                step.dimensions.resultColumns = step.result->Columns();
            }
        }
        break;
    default:
        step.validation.code = MatrixValidationCode::InvalidOperation;
        break;
    }
}

void MatrixOperationHistory::UpdateLatestAppliedAfterTruncation()
{
    if (currentIndex_ == 0)
    {
        latestAppliedMatrix_.reset();
    }
    else
    {
        latestAppliedMatrix_ = steps_[currentIndex_].inputA;
    }
}

} // namespace MatrixOperations
