#pragma once

#include "MatrixData.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace MatrixOperations
{

enum class MatrixOperationType
{
    Multiply
};

enum class MatrixOperand
{
    A,
    B
};

enum class MatrixValidationCode
{
    Valid,
    MissingA,
    MissingB,
    DimensionMismatch,
    InvalidShape,
    NonFiniteInput,
    NonFiniteResult,
    InvalidOperation
};

struct MatrixDimensionMetadata
{
    std::size_t aRows = 0;
    std::size_t aColumns = 0;
    std::size_t bRows = 0;
    std::size_t bColumns = 0;
    std::size_t resultRows = 0;
    std::size_t resultColumns = 0;
};

struct MatrixValidation
{
    MatrixValidationCode code = MatrixValidationCode::MissingA;
    std::size_t aColumns = 0;
    std::size_t bRows = 0;

    [[nodiscard]] bool IsValid() const noexcept
    {
        return code == MatrixValidationCode::Valid;
    }
};

struct MatrixOperationStep
{
    MatrixData inputA;
    std::optional<MatrixData> inputB;
    MatrixOperationType operation = MatrixOperationType::Multiply;
    std::optional<MatrixData> result;
    MatrixValidation validation;
    MatrixDimensionMetadata dimensions;
};

inline constexpr std::uint32_t kMatrixOperationHistoryRecordVersion = 1;
struct MatrixOperationRecord
{
    MatrixOperationType operation = MatrixOperationType::Multiply;
    MatrixData inputA;
    std::optional<MatrixData> inputB;
};

struct MatrixOperationHistoryRecord
{
    std::uint32_t version = kMatrixOperationHistoryRecordVersion;
    std::vector<MatrixOperationRecord> entries;
    std::size_t currentIndex = 0;
    std::optional<MatrixData> latestAppliedMatrix;
};

// A self-contained, value-semantic transformation history. MatrixData inputs
// are copied into each step, so editing/reordering never mutates an upstream
// resource or an earlier step through shared mutable storage.
class MatrixOperationHistory
{
public:
    MatrixOperationHistory();

    void Reset();
    void SetInitialMatrix(const MatrixData& matrix);

    [[nodiscard]] const MatrixOperationStep& CurrentStep() const noexcept;
    [[nodiscard]] std::size_t CurrentIndex() const noexcept;
    [[nodiscard]] std::size_t StepCount() const noexcept;
    [[nodiscard]] bool CanGoPrevious() const noexcept;
    [[nodiscard]] bool CanGoNext() const noexcept;
    bool Previous() noexcept;
    bool Next() noexcept;

    void SetOperation(MatrixOperationType operation);
    void SetInputA(const MatrixData& matrix);
    void SetInputB(const MatrixData& matrix);
    void ClearInputB();
    bool SetCell(MatrixOperand operand, std::size_t row,
        std::size_t column, double value);
    bool ResizeInputB(std::size_t rows, std::size_t columns,
        double fillValue = 0.0);
    bool MoveRow(MatrixOperand operand, std::size_t from, std::size_t to);
    bool MoveColumn(MatrixOperand operand, std::size_t from, std::size_t to);
    void Recalculate();

    // Commits the current derived result and advances to a new step whose A is
    // that result. The next B is intentionally unconfigured: choosing an
    // identity or retaining an incompatible B would imply an operation the
    // user did not request.
    bool Apply();

    [[nodiscard]] std::optional<MatrixData> CurrentResult() const;
    [[nodiscard]] std::optional<MatrixData> LatestAppliedMatrix() const;
    [[nodiscard]] MatrixOperationHistoryRecord CapturePersistentRecord() const;
    [[nodiscard]] static std::optional<MatrixOperationHistory>
        FromPersistentRecord(const MatrixOperationHistoryRecord& record);

private:
    void BeginEdit();
    void RecalculateCurrent();
    void UpdateLatestAppliedAfterTruncation();

    std::vector<MatrixOperationStep> steps_;
    std::size_t currentIndex_ = 0;
    std::optional<MatrixData> latestAppliedMatrix_;
};

} // namespace MatrixOperations
