#pragma once

#include "MathematicalAnimation.h"

namespace Mathematics
{
struct CalculationOperandEditorProjection
{
    CalculationOperandRole role = CalculationOperandRole::MatrixA;
    CalculationValueType valueType = CalculationValueType::None;
    bool sourceSelector = false;
    bool manualEditor = false;
};

struct MatrixCalculationInspectorProjection
{
    bool sequence = false;
    bool selectedOperation = false;
    bool enabled = false;
    bool operationType = false;
    bool matrix = false;
    bool matrixASource = false;
    bool manualMatrixA = false;
    bool vectorSource = false;
    bool manualVector = false;
    bool manualMatrix = false;
    bool scalarSource = false;
    bool manualScalar = false;
    bool powerExponent = false;
    bool swapOperands = false;
    bool swapOperandsEnabled = false;
    bool duration = false;
    bool easing = false;
    bool summary = false;
    std::array<CalculationOperandEditorProjection, 2> operands{};
    std::size_t operandCount = 0;
};

struct MatrixCalculationEditorProjection
{
    bool outerEditor = false;
    bool addEnabled = false;
    bool duplicateEnabled = false;
    bool deleteEnabled = false;
    bool moveUpEnabled = false;
    bool moveDownEnabled = false;
    bool emptyState = false;
    MatrixCalculationInspectorProjection inspector;
};

[[nodiscard]] inline const CalculationOperandEditorProjection*
FindCalculationOperandProjection(
    const MatrixCalculationInspectorProjection& projection,
    CalculationOperandRole role) noexcept
{
    for (std::size_t index = 0; index < projection.operandCount; ++index)
        if (projection.operands[index].role == role)
            return &projection.operands[index];
    return nullptr;
}

[[nodiscard]] inline MatrixCalculationInspectorProjection
BuildMatrixCalculationInspectorProjection(MathematicalAnimationMode mode,
    const MatrixCalculationOperation* operation) noexcept
{
    MatrixCalculationInspectorProjection result;
    result.sequence = mode ==
        MathematicalAnimationMode::MatrixCalculationSequence;
    result.summary = result.sequence;
    result.selectedOperation = result.sequence && operation != nullptr;
    if (!result.selectedOperation)
        return result;
    result.enabled = true;
    result.operationType = true;
    const auto signature = GetCalculationOperationSignature(operation->type);
    if (!signature) return result;
    result.operandCount = signature->inputCount;
    for (std::size_t index = 0; index < signature->inputCount; ++index)
    {
        const auto& slot = signature->inputs[index];
        auto& operand = result.operands[index];
        operand.role = slot.role;
        operand.valueType = slot.requiredType;
        operand.sourceSelector = slot.allowsPreviousResult;
        const auto source = GetCalculationOperandSource(*operation, slot.role);
        operand.manualEditor = source &&
            *source == CalculationOperandSource::Manual;
        result.matrix = result.matrix ||
            slot.role == CalculationOperandRole::MatrixA;
        result.matrixASource = result.matrixASource ||
            (slot.role == CalculationOperandRole::MatrixA &&
                operand.sourceSelector);
        result.manualMatrixA = result.manualMatrixA ||
            (slot.role == CalculationOperandRole::MatrixA &&
                operand.manualEditor);
        result.vectorSource = result.vectorSource ||
            (operand.sourceSelector && (slot.role ==
                CalculationOperandRole::Vector || slot.role ==
                CalculationOperandRole::MatrixB));
        result.manualVector = result.manualVector ||
            (slot.role == CalculationOperandRole::Vector &&
                operand.manualEditor);
        result.manualMatrix = result.manualMatrix ||
            (slot.role == CalculationOperandRole::MatrixB &&
                operand.manualEditor);
        result.scalarSource = result.scalarSource ||
            (slot.role == CalculationOperandRole::ScalarK &&
                operand.sourceSelector);
        result.manualScalar = result.manualScalar ||
            (slot.role == CalculationOperandRole::ScalarK &&
                operand.manualEditor);
    }
    result.powerExponent = operation->type ==
        MatrixCalculationOperationType::MatrixPower;
    result.swapOperands = IsBinaryMatrixCalculationOperation(operation->type);
    const auto a = GetCalculationOperandSource(*operation,
        CalculationOperandRole::MatrixA);
    const auto b = GetCalculationOperandSource(*operation,
        CalculationOperandRole::MatrixB);
    result.swapOperandsEnabled = result.swapOperands && a && b &&
        *a == CalculationOperandSource::Manual &&
        *b == CalculationOperandSource::Manual;
    result.duration = true;
    result.easing = true;
    return result;
}

[[nodiscard]] inline MatrixCalculationEditorProjection
BuildMatrixCalculationEditorProjection(MathematicalAnimationMode mode,
    const MatrixCalculationSequence& sequence,
    CalculationOperationId selectedId) noexcept
{
    MatrixCalculationEditorProjection result;
    result.outerEditor = mode ==
        MathematicalAnimationMode::MatrixCalculationSequence;
    if (!result.outerEditor) return result;
    result.emptyState = sequence.operations.empty();
    result.addEnabled =
        sequence.operations.size() < kMaximumCalculationOperations;
    for (std::size_t index = 0; index < sequence.operations.size(); ++index)
    {
        const auto& operation = sequence.operations[index];
        if (operation.id != selectedId) continue;
        result.duplicateEnabled = result.addEnabled;
        result.deleteEnabled = true;
        result.moveUpEnabled = index > 0;
        result.moveDownEnabled = index + 1 < sequence.operations.size();
        result.inspector = BuildMatrixCalculationInspectorProjection(
            mode, &operation);
        return result;
    }
    result.inspector = BuildMatrixCalculationInspectorProjection(mode, nullptr);
    return result;
}
}
