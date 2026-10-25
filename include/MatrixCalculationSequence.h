#pragma once

#include "Animation/AnimationTypes.h"
#include "MatrixData.h"
#include "Workflow/TemporalEvaluationContext.h"

#include <cstddef>
#include <cstdint>
#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Mathematics
{
struct EvaluatedMathematicalGeometry;
using CalculationOperationId = std::uint64_t;

inline constexpr std::size_t kMaximumCalculationOperations = 8;
inline constexpr std::size_t kMaximumCalculationMatrixRows = 4;
inline constexpr std::size_t kMaximumCalculationMatrixColumns = 4;
inline constexpr std::size_t kMaximumCalculationVectorLength = 4;

enum class MatrixCalculationOperationType : std::uint8_t
{
    MatrixVectorMultiply,
    MatrixMatrixMultiply,
    MatrixAdd,
    MatrixSubtract,
    MatrixHadamardProduct,
    MatrixTranspose,
    MatrixPower,
    ScalarMatrixMultiply,
    MatrixDeterminant,
    MatrixTrace,
    MatrixRowEchelonForm,
    MatrixReducedRowEchelonForm,
    MatrixInverse,
};

enum class CalculationOperandSource : std::uint8_t
{
    Manual,
    PreviousResult,
};

enum class CalculationValueType : std::uint8_t
{
    None,
    Scalar,
    Vector,
    Matrix,
};

enum class CalculationOperandRole : std::uint8_t
{
    MatrixA,
    Vector,
    MatrixB,
    ScalarK,
};

struct CalculationInputSlotSignature
{
    CalculationOperandRole role = CalculationOperandRole::MatrixA;
    CalculationValueType requiredType = CalculationValueType::None;
    bool allowsPreviousResult = false;
};

struct CalculationOperationSignature
{
    MatrixCalculationOperationType operationType =
        MatrixCalculationOperationType::MatrixVectorMultiply;
    std::array<CalculationInputSlotSignature, 2> inputs{};
    std::size_t inputCount = 0;
    CalculationValueType outputType = CalculationValueType::None;
};

[[nodiscard]] constexpr std::optional<CalculationOperationSignature>
GetCalculationOperationSignature(MatrixCalculationOperationType type) noexcept
{
    switch (type)
    {
    case MatrixCalculationOperationType::MatrixVectorMultiply:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                false},
            {CalculationOperandRole::Vector, CalculationValueType::Vector,
                true}}}, 2, CalculationValueType::Vector};
    case MatrixCalculationOperationType::MatrixMatrixMultiply:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                true},
            {CalculationOperandRole::MatrixB, CalculationValueType::Matrix,
                true}}}, 2, CalculationValueType::Matrix};
    case MatrixCalculationOperationType::MatrixAdd:
    case MatrixCalculationOperationType::MatrixSubtract:
    case MatrixCalculationOperationType::MatrixHadamardProduct:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                true},
            {CalculationOperandRole::MatrixB, CalculationValueType::Matrix,
                true}}}, 2, CalculationValueType::Matrix};
    case MatrixCalculationOperationType::MatrixTranspose:
    case MatrixCalculationOperationType::MatrixPower:
    case MatrixCalculationOperationType::MatrixRowEchelonForm:
    case MatrixCalculationOperationType::MatrixReducedRowEchelonForm:
    case MatrixCalculationOperationType::MatrixInverse:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                true}, {}}}, 1, CalculationValueType::Matrix};
    case MatrixCalculationOperationType::ScalarMatrixMultiply:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::ScalarK, CalculationValueType::Scalar,
                true},
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                true}}}, 2, CalculationValueType::Matrix};
    case MatrixCalculationOperationType::MatrixDeterminant:
    case MatrixCalculationOperationType::MatrixTrace:
        return CalculationOperationSignature{type, {{
            {CalculationOperandRole::MatrixA, CalculationValueType::Matrix,
                true}, {}}}, 1, CalculationValueType::Scalar};
    default: return std::nullopt;
    }
}

[[nodiscard]] constexpr bool IsBinaryMatrixCalculationOperation(
    MatrixCalculationOperationType type) noexcept
{
    return type == MatrixCalculationOperationType::MatrixMatrixMultiply ||
        type == MatrixCalculationOperationType::MatrixAdd ||
        type == MatrixCalculationOperationType::MatrixSubtract ||
        type == MatrixCalculationOperationType::MatrixHadamardProduct;
}

[[nodiscard]] constexpr bool IsMatrixResultCalculationOperation(
    MatrixCalculationOperationType type) noexcept
{
    const auto signature = GetCalculationOperationSignature(type);
    return signature && signature->outputType == CalculationValueType::Matrix;
}

struct CalculationValue
{
    CalculationValueType type = CalculationValueType::None;
    double scalar = 0.0;
    std::vector<double> vector;
    MatrixData matrix;

    [[nodiscard]] static CalculationValue Vector(std::vector<double> value);
    [[nodiscard]] static CalculationValue Matrix(MatrixData value);
    [[nodiscard]] static CalculationValue Scalar(double value);
    [[nodiscard]] bool IsValid() const noexcept;
};

struct MatrixVectorMultiplyConfiguration
{
    MatrixData matrix{2, 2, {1.0, 0.0, 0.0, 1.0}};
    CalculationOperandSource vectorSource = CalculationOperandSource::Manual;
    std::vector<double> manualVector{1.0, 1.0};
};

struct MatrixMatrixMultiplyConfiguration
{
    MatrixData matrixA{2, 2, {1.0, 0.0, 0.0, 1.0}};
    CalculationOperandSource matrixBSource = CalculationOperandSource::Manual;
    MatrixData manualMatrixB{2, 2, {1.0, 0.0, 0.0, 1.0}};
};

struct MatrixCalculationOperation
{
    CalculationOperationId id = 0;
    bool enabled = true;
    MatrixCalculationOperationType type =
        MatrixCalculationOperationType::MatrixVectorMultiply;
    double durationSeconds = 2.0;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
    CalculationOperandSource matrixASource = CalculationOperandSource::Manual;
    CalculationOperandSource scalarSource = CalculationOperandSource::Manual;
    double manualScalar = 1.0;
    std::uint32_t matrixPowerExponent = 2;
    MatrixVectorMultiplyConfiguration matrixVector;
    MatrixMatrixMultiplyConfiguration matrixMatrix;
};

[[nodiscard]] std::optional<CalculationOperandSource>
GetCalculationOperandSource(const MatrixCalculationOperation& operation,
    CalculationOperandRole role) noexcept;
[[nodiscard]] std::optional<CalculationValue>
GetManualCalculationOperand(const MatrixCalculationOperation& operation,
    CalculationOperandRole role);

enum class CalculationInputResolutionError : std::uint8_t
{
    None,
    InvalidOperation,
    InvalidManualValue,
    MissingPreviousResult,
    PreviousResultTypeMismatch,
};

struct ResolvedCalculationInputs
{
    bool valid = false;
    CalculationInputResolutionError error =
        CalculationInputResolutionError::InvalidOperation;
    std::array<CalculationValue, 2> values{};
    std::size_t valueCount = 0;
};

[[nodiscard]] ResolvedCalculationInputs ResolveCalculationInputs(
    const MatrixCalculationOperation& operation,
    const std::optional<CalculationValue>& previousResult) noexcept;

struct CalculationPresentationConfiguration
{
    double fontSize = 30.0;
};

struct MatrixCalculationSequence
{
    CalculationOperationId nextOperationId = 1;
    std::vector<MatrixCalculationOperation> operations;
    CalculationPresentationConfiguration presentation;
};

enum class MatrixVectorMultiplyError : std::uint8_t
{
    None,
    InvalidMatrix,
    DimensionMismatch,
    NonFiniteValue,
};

struct MatrixVectorMultiplyResult
{
    MatrixVectorMultiplyError error = MatrixVectorMultiplyError::InvalidMatrix;
    std::vector<double> values;
    [[nodiscard]] bool IsValid() const noexcept
    { return error == MatrixVectorMultiplyError::None; }
};

[[nodiscard]] MatrixVectorMultiplyResult MultiplyMatrixVector(
    const MatrixData& matrix, std::span<const double> vector) noexcept;

enum class MatrixMatrixMultiplyError : std::uint8_t
{
    None,
    InvalidMatrix,
    DimensionMismatch,
    NonFiniteValue,
};

struct MatrixMatrixMultiplyResult
{
    MatrixMatrixMultiplyError error = MatrixMatrixMultiplyError::InvalidMatrix;
    MatrixData value;
    [[nodiscard]] bool IsValid() const noexcept
    { return error == MatrixMatrixMultiplyError::None; }
};

[[nodiscard]] MatrixMatrixMultiplyResult MultiplyMatrixMatrix(
    const MatrixData& left, const MatrixData& right) noexcept;

enum class MatrixElementwiseOperation : std::uint8_t
{
    Add,
    Subtract,
    HadamardProduct,
};

struct MatrixOperationResult
{
    MatrixMatrixMultiplyError error = MatrixMatrixMultiplyError::InvalidMatrix;
    MatrixData value;
    [[nodiscard]] bool IsValid() const noexcept
    { return error == MatrixMatrixMultiplyError::None; }
};

[[nodiscard]] MatrixOperationResult EvaluateMatrixElementwise(
    const MatrixData& left, const MatrixData& right,
    MatrixElementwiseOperation operation) noexcept;
[[nodiscard]] MatrixOperationResult TransposeMatrix(
    const MatrixData& value) noexcept;
[[nodiscard]] MatrixOperationResult PowerMatrix(
    const MatrixData& value, std::uint32_t exponent) noexcept;
[[nodiscard]] MatrixOperationResult MultiplyScalarMatrix(
    double scalar, const MatrixData& value) noexcept;

struct ScalarCalculationResult
{
    MatrixMatrixMultiplyError error = MatrixMatrixMultiplyError::InvalidMatrix;
    double value = 0.0;
    [[nodiscard]] bool IsValid() const noexcept
    { return error == MatrixMatrixMultiplyError::None; }
};

[[nodiscard]] ScalarCalculationResult TraceMatrix(
    const MatrixData& value) noexcept;
[[nodiscard]] ScalarCalculationResult DeterminantMatrix(
    const MatrixData& value) noexcept;

inline constexpr double kMatrixEliminationTolerance = 1.0e-10;

enum class ElementaryRowOperationType : std::uint8_t
{
    Swap,
    Scale,
    Replace,
};

struct ElementaryRowOperation
{
    ElementaryRowOperationType type = ElementaryRowOperationType::Swap;
    std::size_t targetRow = 0;
    std::size_t sourceRow = 0;
    double scalar = 1.0;
};

enum class MatrixAlgorithmStatus : std::uint8_t
{
    Invalid,
    Complete,
    Singular,
};

struct MatrixAlgorithmStep
{
    MatrixData before;
    ElementaryRowOperation operation;
    MatrixData after;
};

struct MatrixAlgorithmTrace
{
    MatrixAlgorithmStatus status = MatrixAlgorithmStatus::Invalid;
    MatrixData initialMatrix;
    std::vector<MatrixAlgorithmStep> steps;
    MatrixData finalMatrix;
    std::size_t augmentedSplitColumn = 0;
};

struct MatrixAlgorithmResult
{
    MatrixAlgorithmStatus status = MatrixAlgorithmStatus::Invalid;
    MatrixData value;
    MatrixAlgorithmTrace trace;
    [[nodiscard]] bool IsValid() const noexcept
    { return status == MatrixAlgorithmStatus::Complete && value.IsValid(); }
};

[[nodiscard]] bool ValidateElementaryRowOperation(
    const MatrixData& matrix, const ElementaryRowOperation& operation) noexcept;
[[nodiscard]] MatrixOperationResult ApplyElementaryRowOperation(
    const MatrixData& matrix, const ElementaryRowOperation& operation) noexcept;
[[nodiscard]] MatrixAlgorithmResult RowEchelonForm(
    const MatrixData& value) noexcept;
[[nodiscard]] MatrixAlgorithmResult ReducedRowEchelonForm(
    const MatrixData& value) noexcept;
[[nodiscard]] MatrixAlgorithmResult InvertMatrix(
    const MatrixData& value) noexcept;
[[nodiscard]] std::wstring FormatElementaryRowOperation(
    const ElementaryRowOperation& operation);

enum class MathematicalExpressionTokenType : std::uint8_t
{
    Identifier,
    Number,
    Operator,
    Equals,
    Arrow,
    MatrixReference,
    RowIdentifier,
};

struct MathematicalExpressionToken
{
    MathematicalExpressionTokenType type =
        MathematicalExpressionTokenType::Identifier;
    std::wstring text;
};

struct MathematicalExpressionTokenLayout
{
    MathematicalExpressionToken token;
    double left = 0.0;
    double right = 0.0;
};

struct MathematicalExpressionLayout
{
    bool valid = false;
    double left = 0.0;
    double right = 0.0;
    std::vector<MathematicalExpressionTokenLayout> tokens;
};

[[nodiscard]] MathematicalExpressionLayout LayoutMathematicalExpression(
    std::span<const MathematicalExpressionToken> tokens, double left,
    double fontSize, double gapEm = 0.35) noexcept;

struct ResolvedMatrixCalculationOperation
{
    CalculationOperationId id = 0;
    MatrixCalculationOperationType type =
        MatrixCalculationOperationType::MatrixVectorMultiply;
    MatrixData matrix;
    std::vector<double> vector;
    MatrixData rightMatrix;
    double scalar = 0.0;
    std::uint32_t matrixPowerExponent = 0;
    CalculationValue result;
};

enum class CalculationPresentationStepKind : std::uint8_t
{
    ShowOperands,
    SelectRow,
    PairTerms,
    MultiplyTerms,
    SumTerms,
    ResolveComponent,
    AssembleResult,
    Complete,
    IdentifyDiagonal,
    EliminatePivot,
    CommitScalarResult,
    HighlightRowOperation,
    ApplyRowOperation,
};

// Stable semantic roles emitted by the shared structured calculation geometry.
// Preview and Formal consume these same elements; tests use the role identity
// to verify layout invariants without depending on exact pixels.
enum class CalculationGeometryRole : std::uint8_t
{
    MatrixValue = 1,
    MatrixBracket,
    InputValue,
    InputBracket,
    ActiveColumnLabel,
    MultiplyOperator,
    EqualsOperator,
    ResultLabel,
    ResultValue,
    ResultBracket,
    ActiveRowLabel,
    PairTerm,
    PairConnector,
    ProductTerm,
    SumExpression,
    ResolvedExpression,
    ScalarOperand,
    ScalarResult,
    WorkingMatrix,
    RowOperation,
    AugmentedSeparator,
};

[[nodiscard]] constexpr std::uint64_t CalculationGeometrySemanticId(
    CalculationGeometryRole role, std::size_t row = 0,
    std::size_t column = 0) noexcept
{
    return 0x79000000ull |
        (static_cast<std::uint64_t>(role) << 16) |
        ((static_cast<std::uint64_t>(row) & 0xffull) << 8) |
        (static_cast<std::uint64_t>(column) & 0xffull);
}

struct CalculationProductTerm
{
    std::size_t row = 0;
    std::size_t column = 0;
    double matrixValue = 0.0;
    double vectorValue = 0.0;
    double product = 0.0;
};

struct CalculationPresentationStep
{
    CalculationPresentationStepKind kind =
        CalculationPresentationStepKind::ShowOperands;
    std::optional<std::size_t> row;
    std::optional<std::size_t> column;
    std::vector<CalculationProductTerm> terms;
    double sum = 0.0;
    std::optional<std::size_t> targetRow;
    std::optional<std::size_t> targetColumn;
    std::uint32_t exponentStage = 0;
    MatrixData matrixSnapshot;
    std::optional<ElementaryRowOperation> rowOperation;
    MatrixData matrixBefore;
    std::size_t augmentedSplitColumn = 0;
};

struct MatrixCalculationPlan
{
    bool valid = false;
    ResolvedMatrixCalculationOperation operation;
    std::vector<CalculationPresentationStep> presentationSteps;
    CalculationValue result;
};

enum class CalculationResolutionError : std::uint8_t
{
    None,
    InvalidSequence,
    DuplicateId,
    InvalidOperation,
    MissingPreviousResult,
    PreviousResultTypeMismatch,
    InvalidDimensions,
    NonFiniteValue,
};

struct ResolvedCalculationSequence
{
    bool valid = false;
    CalculationResolutionError error =
        CalculationResolutionError::InvalidSequence;
    std::vector<ResolvedMatrixCalculationOperation> operations;
    std::optional<CalculationValue> finalResult;
};

struct EvaluatedMatrixCalculationFrame
{
    bool valid = false;
    bool hasActiveOperation = false;
    CalculationOperationId activeOperationId = 0;
    std::size_t activeSourceIndex = 0;
    std::size_t activeResolvedIndex = 0;
    double totalDuration = 0.0;
    double linearProgress = 0.0;
    double presentationProgress = 0.0;
    std::size_t activePresentationStepIndex = 0;
    double activePresentationStepProgress = 0.0;
    MatrixCalculationPlan activePlan;
    std::optional<CalculationValue> finalResult;
};

[[nodiscard]] bool ValidateMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence) noexcept;
[[nodiscard]] ResolvedCalculationSequence ResolveMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence) noexcept;
[[nodiscard]] MatrixCalculationPlan BuildMatrixCalculationPlan(
    const ResolvedMatrixCalculationOperation& operation) noexcept;
[[nodiscard]] EvaluatedMatrixCalculationFrame EvaluateMatrixCalculationSequence(
    const MatrixCalculationSequence& sequence,
    Workflow::TemporalEvaluationContext context) noexcept;
[[nodiscard]] EvaluatedMathematicalGeometry BuildMatrixCalculationGeometry(
    const MatrixCalculationSequence& sequence,
    const EvaluatedMatrixCalculationFrame& frame);

[[nodiscard]] CalculationOperationId AddMatrixCalculationOperation(
    MatrixCalculationSequence& sequence,
    MatrixCalculationOperation operation = {});
[[nodiscard]] CalculationOperationId DuplicateMatrixCalculationOperation(
    MatrixCalculationSequence& sequence, CalculationOperationId id);
[[nodiscard]] bool RemoveMatrixCalculationOperation(
    MatrixCalculationSequence& sequence, CalculationOperationId id);
[[nodiscard]] bool MoveMatrixCalculationOperation(
    MatrixCalculationSequence& sequence, CalculationOperationId id, int offset);
[[nodiscard]] bool ToggleMatrixCalculationOperationEnabled(
    MatrixCalculationSequence& sequence, CalculationOperationId id) noexcept;
[[nodiscard]] bool SwapManualMatrixCalculationOperands(
    MatrixCalculationOperation& operation) noexcept;
[[nodiscard]] CalculationOperationId ReconcileMatrixCalculationSelection(
    const MatrixCalculationSequence& sequence,
    CalculationOperationId selectedId) noexcept;

[[nodiscard]] std::wstring FormatCalculationNumber(double value);
}
