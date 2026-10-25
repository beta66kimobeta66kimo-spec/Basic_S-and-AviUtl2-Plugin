#include "MatrixCalculationSequence.h"
#include "MatrixCalculationEditorProjection.h"
#include "MathematicalAnimation.h"
#include "MatrixCalculationFormalTransport.h"
#include "WorkflowProjectionControlIds.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using namespace Mathematics;

void Require(bool value, const char* message)
{
    if (!value) { std::cerr << message << '\n'; std::exit(1); }
}

bool Near(double left, double right)
{ return std::abs(left - right) <= 1.0e-9; }

bool SameRect(const MathRectD& left, const MathRectD& right)
{
    return Near(left.left,right.left)&&Near(left.top,right.top)&&
        Near(left.right,right.right)&&Near(left.bottom,right.bottom);
}

const EvaluatedMathematicalElement* FindGeometryRole(
    const EvaluatedMathematicalGeometry& geometry,
    CalculationGeometryRole role, std::size_t row = 0,
    std::size_t column = 0)
{
    const auto semanticId = CalculationGeometrySemanticId(role, row, column);
    const auto found = std::find_if(geometry.elements.begin(),
        geometry.elements.end(), [semanticId](const auto& element) {
            return element.key.explicitRewriteIdentity == semanticId;
        });
    return found == geometry.elements.end() ? nullptr : &*found;
}

std::size_t CountGeometryRole(const EvaluatedMathematicalGeometry& geometry,
    CalculationGeometryRole role)
{
    const auto prefix = CalculationGeometrySemanticId(role) & 0xffff0000ull;
    return static_cast<std::size_t>(std::count_if(geometry.elements.begin(),
        geometry.elements.end(), [prefix](const auto& element) {
            return (element.key.explicitRewriteIdentity & 0xffff0000ull) ==
                prefix;
        }));
}

bool FiniteGeometry(const EvaluatedMathematicalGeometry& geometry)
{
    const auto finiteRect = [](const MathRectD& value) {
        return std::isfinite(value.left) && std::isfinite(value.top) &&
            std::isfinite(value.right) && std::isfinite(value.bottom) &&
            value.right >= value.left && value.bottom >= value.top;
    };
    if (!geometry.valid || !finiteRect(geometry.bounds)) return false;
    for (const auto& element : geometry.elements)
    {
        if (!finiteRect(element.bounds) || !std::isfinite(element.baseline) ||
            !std::isfinite(element.opacity) ||
            !std::isfinite(element.revealFraction)) return false;
        for (const auto& point : element.path)
            if (!std::isfinite(point.first) || !std::isfinite(point.second))
                return false;
    }
    return true;
}

MatrixCalculationOperation Operation(MatrixData matrix,
    std::vector<double> vector, double duration = 1.0)
{
    MatrixCalculationOperation result;
    result.matrixVector.matrix = std::move(matrix);
    result.matrixVector.manualVector = std::move(vector);
    result.durationSeconds = duration;
    return result;
}

MatrixCalculationOperation MatrixOperation(MatrixData left, MatrixData right,
    double duration = 1.0)
{
    MatrixCalculationOperation result;
    result.type = MatrixCalculationOperationType::MatrixMatrixMultiply;
    result.matrixMatrix.matrixA = std::move(left);
    result.matrixMatrix.manualMatrixB = std::move(right);
    result.durationSeconds = duration;
    return result;
}

MatrixCalculationOperation TypedMatrixOperation(
    MatrixCalculationOperationType type, MatrixData left,
    MatrixData right = MatrixData(2,2,{1,0,0,1}))
{
    auto result = MatrixOperation(std::move(left), std::move(right));
    result.type = type;
    return result;
}

void TestCompleteMatrixOperationFamily()
{
    const MatrixData a(2,2,{1,2,3,4});
    const MatrixData b(2,2,{5,6,7,8});
    Require(EvaluateMatrixElementwise(a,b,MatrixElementwiseOperation::Add).
            value.Values()==std::vector<double>({6,8,10,12}),
        "matrix addition arithmetic");
    Require(EvaluateMatrixElementwise(b,a,MatrixElementwiseOperation::Subtract).
            value.Values()==std::vector<double>({4,4,4,4}) &&
        EvaluateMatrixElementwise(a,b,
            MatrixElementwiseOperation::HadamardProduct).value.Values()==
                std::vector<double>({5,12,21,32}),
        "subtraction and Hadamard arithmetic remain distinct from multiply");
    Require(!EvaluateMatrixElementwise(a,MatrixData(1,4,{1,2,3,4}),
            MatrixElementwiseOperation::Add).IsValid() &&
        !EvaluateMatrixElementwise(a,MatrixData(2,2,{1,2,3,
            std::numeric_limits<double>::infinity()}),
            MatrixElementwiseOperation::Add).IsValid(),
        "element-wise mismatch and nonfinite values fail closed");
    Require(EvaluateMatrixElementwise(MatrixData(1,1,{-1.5}),
            MatrixData(1,1,{0.5}),MatrixElementwiseOperation::Add).
                value.Values()==std::vector<double>({-1.0}) &&
        EvaluateMatrixElementwise(MatrixData(2,3,{1,2,3,4,5,6}),
            MatrixData(2,3,{6,5,4,3,2,1}),
            MatrixElementwiseOperation::Add).value.Values()==
                std::vector<double>({7,7,7,7,7,7}) &&
        EvaluateMatrixElementwise(MatrixData(4,4,std::vector<double>(16,1.0)),
            MatrixData(4,4,std::vector<double>(16,2.0)),
            MatrixElementwiseOperation::Add).value.Values()==
                std::vector<double>(16,3.0),
        "element-wise family supports 1x1, rectangular, decimal and 4x4");
    const auto transpose=TransposeMatrix(MatrixData(2,3,{1,2,3,4,5,6}));
    Require(transpose.IsValid() && transpose.value.Rows()==3 &&
        transpose.value.Columns()==2 && transpose.value.Values()==
            std::vector<double>({1,4,2,5,3,6}) &&
        TransposeMatrix(transpose.value).value.Values()==
            std::vector<double>({1,2,3,4,5,6}),
        "rectangular transpose and double transpose");
    Require(PowerMatrix(a,0).value.Values()==std::vector<double>({1,0,0,1}) &&
        PowerMatrix(a,1).value.Values()==a.Values() &&
        PowerMatrix(a,2).value.Values()==std::vector<double>({7,10,15,22}) &&
        PowerMatrix(a,3).value.Values()==std::vector<double>({37,54,81,118}) &&
        PowerMatrix(a,8).IsValid() && !PowerMatrix(a,9).IsValid() &&
        !PowerMatrix(MatrixData(2,3,{1,2,3,4,5,6}),2).IsValid(),
        "bounded integer matrix power including identity");

    for(const auto type:{MatrixCalculationOperationType::MatrixAdd,
        MatrixCalculationOperationType::MatrixSubtract,
        MatrixCalculationOperationType::MatrixHadamardProduct,
        MatrixCalculationOperationType::MatrixTranspose,
        MatrixCalculationOperationType::MatrixPower})
    {
        const auto signature=GetCalculationOperationSignature(type);
        Require(signature && signature->outputType==CalculationValueType::Matrix &&
            signature->inputs[0].role==CalculationOperandRole::MatrixA &&
            signature->inputs[0].allowsPreviousResult &&
            signature->inputCount==(type==MatrixCalculationOperationType::
                MatrixTranspose||type==MatrixCalculationOperationType::MatrixPower
                    ?1u:2u),
            "complete matrix family is signature-driven");
    }

    MatrixCalculationSequence chain;
    auto add=TypedMatrixOperation(MatrixCalculationOperationType::MatrixAdd,a,b);
    auto transposeOperation=TypedMatrixOperation(
        MatrixCalculationOperationType::MatrixTranspose,a);
    transposeOperation.matrixASource=CalculationOperandSource::PreviousResult;
    auto power=TypedMatrixOperation(MatrixCalculationOperationType::MatrixPower,a);
    power.matrixASource=CalculationOperandSource::PreviousResult;
    power.matrixPowerExponent=2;
    Require(AddMatrixCalculationOperation(chain,add)!=0 &&
        AddMatrixCalculationOperation(chain,transposeOperation)!=0 &&
        AddMatrixCalculationOperation(chain,power)!=0,
        "typed chain construction");
    const auto resolved=ResolveMatrixCalculationSequence(chain);
    Require(resolved.valid && resolved.operations.size()==3 &&
        resolved.operations[1].result.matrix.Values()==
            std::vector<double>({6,10,8,12}) &&
        resolved.finalResult && resolved.finalResult->matrix.Values()==
            std::vector<double>({116,180,144,224}),
        "Add to Transpose to Power resolves the immediate typed result");
    MatrixCalculationSequence crossType;
    auto vector=Operation(a,{1,1});
    auto matrixConsumer=transposeOperation;
    Require(AddMatrixCalculationOperation(crossType,vector)!=0 &&
        AddMatrixCalculationOperation(crossType,matrixConsumer)!=0 &&
        ResolveMatrixCalculationSequence(crossType).error==
            CalculationResolutionError::PreviousResultTypeMismatch,
        "Vector result cannot satisfy a Matrix slot and no backward search occurs");

    for(std::size_t index=0;index<resolved.operations.size();++index)
    {
        const auto plan=BuildMatrixCalculationPlan(resolved.operations[index]);
        Require(plan.valid && plan.presentationSteps.front().kind==
            CalculationPresentationStepKind::ShowOperands &&
            plan.presentationSteps.back().kind==
                CalculationPresentationStepKind::Complete,
            "new presentation families produce deterministic plans");
    }
    const auto transposePlan=BuildMatrixCalculationPlan(resolved.operations[1]);
    const auto mapping=std::find_if(transposePlan.presentationSteps.begin(),
        transposePlan.presentationSteps.end(),[](const auto& step){
            return step.row==0 && step.column==1 && step.targetRow==1 &&
                step.targetColumn==0;
        });
    Require(mapping!=transposePlan.presentationSteps.end(),
        "transpose presentation maps source i,j to target j,i");
    const auto powerPlan=BuildMatrixCalculationPlan(resolved.operations[2]);
    Require(std::count_if(powerPlan.presentationSteps.begin(),
            powerPlan.presentationSteps.end(),[](const auto& step){
                return step.kind==CalculationPresentationStepKind::ResolveComponent;
            })==3,
        "power presentation exposes identity through exponent stages");
    auto swap=TypedMatrixOperation(MatrixCalculationOperationType::MatrixSubtract,
        MatrixData(1,2,{1,2}),MatrixData(2,1,{3,4}));
    Require(SwapManualMatrixCalculationOperands(swap) &&
        swap.matrixMatrix.matrixA.Rows()==2 &&
        swap.matrixMatrix.manualMatrixB.Rows()==1,
        "Swap exchanges complete manual A/B values including dimensions");
    swap.matrixASource=CalculationOperandSource::PreviousResult;
    Require(!SwapManualMatrixCalculationOperands(swap),
        "Swap fails closed when either source authority is PreviousResult");
}

void TestOperationSignaturesAndTypedInputResolution()
{
    const auto vectorSignature=GetCalculationOperationSignature(
        MatrixCalculationOperationType::MatrixVectorMultiply);
    Require(vectorSignature && vectorSignature->inputCount==2 &&
        vectorSignature->inputs[0].role==CalculationOperandRole::MatrixA &&
        vectorSignature->inputs[0].requiredType==CalculationValueType::Matrix &&
        !vectorSignature->inputs[0].allowsPreviousResult &&
        vectorSignature->inputs[1].role==CalculationOperandRole::Vector &&
        vectorSignature->inputs[1].requiredType==CalculationValueType::Vector &&
        vectorSignature->inputs[1].allowsPreviousResult &&
        vectorSignature->outputType==CalculationValueType::Vector,
        "Matrix-by-Vector signature owns its typed input/output contract");
    const auto matrixSignature=GetCalculationOperationSignature(
        MatrixCalculationOperationType::MatrixMatrixMultiply);
    Require(matrixSignature && matrixSignature->inputCount==2 &&
        matrixSignature->inputs[0].role==CalculationOperandRole::MatrixA &&
        matrixSignature->inputs[1].role==CalculationOperandRole::MatrixB &&
        matrixSignature->inputs[1].requiredType==CalculationValueType::Matrix &&
        matrixSignature->inputs[1].allowsPreviousResult &&
        matrixSignature->outputType==CalculationValueType::Matrix,
        "Matrix-by-Matrix signature owns its typed input/output contract");
    Require(!GetCalculationOperationSignature(
        static_cast<MatrixCalculationOperationType>(99)),
        "invalid operation type has no signature");

    auto vectorOperation=Operation(MatrixData(2,2,{1,0,0,1}),{2,3});
    auto inputs=ResolveCalculationInputs(vectorOperation,std::nullopt);
    Require(inputs.valid && inputs.valueCount==2 &&
        inputs.values[0].type==CalculationValueType::Matrix &&
        inputs.values[1].type==CalculationValueType::Vector &&
        inputs.values[1].vector==std::vector<double>({2,3}),
        "generic resolver supplies manual Matrix and Vector inputs");
    vectorOperation.matrixVector.vectorSource=
        CalculationOperandSource::PreviousResult;
    inputs=ResolveCalculationInputs(vectorOperation,
        CalculationValue::Vector({5,7}));
    Require(inputs.valid && inputs.values[1].vector==
        std::vector<double>({5,7}),
        "generic resolver accepts Vector PreviousResult for Vector slot");
    inputs=ResolveCalculationInputs(vectorOperation,
        CalculationValue::Matrix(MatrixData(2,2,{1,0,0,1})));
    Require(!inputs.valid && inputs.error==CalculationInputResolutionError::
        PreviousResultTypeMismatch,
        "generic resolver rejects Matrix PreviousResult for Vector slot");

    auto matrixOperation=MatrixOperation(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{2,3,4,5}));
    inputs=ResolveCalculationInputs(matrixOperation,std::nullopt);
    Require(inputs.valid && inputs.values[1].type==CalculationValueType::Matrix &&
        inputs.values[1].matrix.Values()==std::vector<double>({2,3,4,5}),
        "generic resolver supplies manual Matrix B");
    matrixOperation.matrixMatrix.matrixBSource=
        CalculationOperandSource::PreviousResult;
    inputs=ResolveCalculationInputs(matrixOperation,
        CalculationValue::Matrix(MatrixData(2,2,{6,7,8,9})));
    Require(inputs.valid && inputs.values[1].matrix.Values()==
        std::vector<double>({6,7,8,9}),
        "generic resolver accepts Matrix PreviousResult for Matrix slot");
    inputs=ResolveCalculationInputs(matrixOperation,
        CalculationValue::Vector({6,7}));
    Require(!inputs.valid && inputs.error==CalculationInputResolutionError::
        PreviousResultTypeMismatch,
        "generic resolver rejects Vector PreviousResult for Matrix slot");

    MatrixCalculationSequence incompatible;
    auto seed=MatrixOperation(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{1,0,0,1}));
    auto consumer=MatrixOperation(MatrixData(2,3,{1,0,0,0,1,0}),
        MatrixData(3,1,{1,1,1}));
    consumer.matrixMatrix.matrixBSource=CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(incompatible,seed)!=0 &&
        AddMatrixCalculationOperation(incompatible,consumer)!=0 &&
        !ResolveMatrixCalculationSequence(incompatible).valid,
        "correct typed input still requires operation-specific dimensions");
}

void TestArithmetic()
{
    const MatrixData a(2, 2, {1, 2, 3, 4});
    auto result = MultiplyMatrixVector(a, std::array{5.0, 6.0});
    Require(result.IsValid() && result.values == std::vector<double>({17, 39}),
        "2x2 arithmetic");
    result = MultiplyMatrixVector(MatrixData(2, 3, {1,2,3,4,5,6}),
        std::array{1.0,2.0,3.0});
    Require(result.IsValid() && result.values == std::vector<double>({14,32}),
        "general dimensions");
    Require(!MultiplyMatrixVector(a, std::array{1.0}).IsValid(),
        "dimension mismatch");
    Require(!MultiplyMatrixVector(a,
        std::array{1.0, std::numeric_limits<double>::infinity()}).IsValid(),
        "nonfinite input");
    result = MultiplyMatrixVector(MatrixData(2,2,{1,-2,0.5,0}),
        std::array{-3.0, 0.25});
    Require(result.IsValid() && Near(result.values[0], -3.5) &&
        Near(result.values[1], -1.5), "negative decimal zero arithmetic");
    result = MultiplyMatrixVector(MatrixData(3,3,{1,0,0,0,1,0,0,0,1}),
        std::array{-2.0, 0.0, 3.25});
    Require(result.IsValid() && result.values ==
        std::vector<double>({-2.0,0.0,3.25}), "identity and zero arithmetic");
}

void TestMatrixMatrixArithmeticAndPlan()
{
    auto result = MultiplyMatrixMatrix(MatrixData(1,1,{2}),
        MatrixData(1,1,{3}));
    Require(result.IsValid() && result.value.Values()==std::vector<double>({6}),
        "1x1 matrix multiplication");
    result = MultiplyMatrixMatrix(MatrixData(2,2,{1,2,3,4}),
        MatrixData(2,2,{5,6,7,8}));
    Require(result.IsValid() && result.value.Rows()==2 &&
        result.value.Columns()==2 &&
        result.value.Values()==std::vector<double>({19,22,43,50}),
        "2x2 matrix multiplication");
    Require(MultiplyMatrixMatrix(MatrixData(2,3,{1,2,3,4,5,6}),
        MatrixData(3,2,{7,8,9,10,11,12})).value.Values()==
            std::vector<double>({58,64,139,154}),
        "2x3 by 3x2 matrix multiplication");
    Require(MultiplyMatrixMatrix(MatrixData(3,2,{1,2,3,4,5,6}),
        MatrixData(2,4,{1,0,2,0,0,1,0,2})).value.Values()==
            std::vector<double>({1,2,2,4,3,4,6,8,5,6,10,12}),
        "3x2 by 2x4 matrix multiplication");
    Require(!MultiplyMatrixMatrix(MatrixData(2,3,{1,2,3,4,5,6}),
        MatrixData(2,2,{1,2,3,4})).IsValid(),
        "matrix dimension mismatch fails closed");
    Require(!MultiplyMatrixMatrix(MatrixData(1,1,{1}),
        MatrixData(1,1,{std::numeric_limits<double>::infinity()})).IsValid(),
        "matrix nonfinite input rejected");
    result=MultiplyMatrixMatrix(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{-2.5,0,3.25,-4}));
    Require(result.IsValid() && result.value.Values()==
        std::vector<double>({-2.5,0,3.25,-4}),
        "identity zero negative decimal matrix arithmetic");
    const MatrixData identity4(4,4,{
        1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1});
    const MatrixData bounded4(4,4,{
        1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16});
    result=MultiplyMatrixMatrix(identity4,bounded4);
    Require(result.IsValid() && result.value.Values()==bounded4.Values(),
        "bounded 4x4 matrix multiplication");

    MatrixCalculationSequence sequence;
    Require(AddMatrixCalculationOperation(sequence,MatrixOperation(
        MatrixData(2,2,{1,2,3,4}),MatrixData(2,2,{5,6,7,8})))!=0,
        "add matrix operation");
    const auto resolved=ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid && resolved.finalResult &&
        resolved.finalResult->type==CalculationValueType::Matrix &&
        resolved.finalResult->matrix.Values()==std::vector<double>({19,22,43,50}),
        "typed matrix result");
    const auto plan=BuildMatrixCalculationPlan(resolved.operations.front());
    Require(plan.valid && plan.presentationSteps.size()==23,
        "matrix plan has row-major cell stages");
    const std::size_t pairC12=7;
    Require(plan.presentationSteps[pairC12].row==0 &&
        plan.presentationSteps[pairC12].column==1 &&
        plan.presentationSteps[pairC12].terms.size()==2 &&
        Near(plan.presentationSteps[pairC12].terms[0].matrixValue,1) &&
        Near(plan.presentationSteps[pairC12].terms[0].vectorValue,6) &&
        Near(plan.presentationSteps[pairC12].terms[1].product,16),
        "C12 typed row-column pair plan");
    Require(plan.presentationSteps[10].row==0 &&
        plan.presentationSteps[10].column==1 &&
        Near(plan.presentationSteps[10].sum,22) &&
        plan.presentationSteps[12].row==1 &&
        plan.presentationSteps[12].column==0,
        "result cells traverse deterministically in row-major order");
}

void TestWorkflowProjectionControlIdOwnership()
{
    using namespace Workflow::ProjectionControlIds;
    static_assert(CalculationControlIdsAreCollisionFree());
    Require(CalculationControlIdsAreCollisionFree(),
        "calculation controls own collision-free interactive and label blocks");
    Require(kCalculationSequenceListId != 24840 &&
        kCalculationEasingId != 24849 && kCalculationSummaryId != 24850,
        "historical Matrix label collisions cannot recur");
    Require(kCalculationControlIdBase > kLegacyProjectionControlIdCeiling,
        "calculation control block follows the reserved projection-page range");
}

void TestPlan()
{
    ResolvedMatrixCalculationOperation operation;
    operation.id = 7;
    operation.matrix = MatrixData(2,3,{1,2,3,4,5,6});
    operation.vector = {1,2,3};
    operation.result = CalculationValue::Vector({14,32});
    const auto plan = BuildMatrixCalculationPlan(operation);
    Require(plan.valid && plan.result.vector == std::vector<double>({14,32}),
        "plan result");
    Require(plan.presentationSteps.size() == 13, "plan semantic step count");
    Require(plan.presentationSteps[2].terms.size() == 3 &&
        plan.presentationSteps[7].terms.size() == 3,
        "plan generic term count");
    Require(plan.presentationSteps[2].terms[2].column == 2 &&
        Near(plan.presentationSteps[2].terms[2].product, 9.0),
        "plan typed term");
    const auto repeat = BuildMatrixCalculationPlan(operation);
    Require(repeat.valid && repeat.presentationSteps.size() ==
        plan.presentationSteps.size() &&
        repeat.presentationSteps[2].terms[2].product ==
            plan.presentationSteps[2].terms[2].product,
        "plan generation is deterministic");
    operation.vector[2] = 4.0;
    operation.result = CalculationValue::Vector({17,38});
    const auto changed = BuildMatrixCalculationPlan(operation);
    Require(changed.valid && Near(changed.presentationSteps[2].terms[2].product,
        12.0) && changed.result.vector == std::vector<double>({17,38}),
        "changed operand regenerates typed plan");
}

void TestDependencyAndEditing()
{
    MatrixCalculationSequence sequence;
    const auto first = AddMatrixCalculationOperation(sequence,
        Operation(MatrixData(2,2,{1,2,3,4}), {5,6}));
    auto secondOperation = Operation(MatrixData(2,2,{1,0,0,2}), {0,0});
    secondOperation.matrixVector.vectorSource =
        CalculationOperandSource::PreviousResult;
    const auto second = AddMatrixCalculationOperation(sequence, secondOperation);
    auto resolved = ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid && resolved.operations.size() == 2 &&
        resolved.operations[0].result.vector == std::vector<double>({17,39}) &&
        resolved.operations[1].vector == std::vector<double>({17,39}) &&
        resolved.finalResult->vector == std::vector<double>({17,78}),
        "previous result chain");

    auto disabled = Operation(MatrixData(2,2,{9,0,0,9}), {1,1});
    const auto disabledId = AddMatrixCalculationOperation(sequence, disabled);
    Require(ToggleMatrixCalculationOperationEnabled(sequence, disabledId),
        "disable operation");
    auto third = secondOperation;
    const auto thirdId = AddMatrixCalculationOperation(sequence, third);
    resolved = ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid && resolved.operations.size() == 3 &&
        resolved.operations.back().vector == std::vector<double>({17,78}),
        "disabled operation excluded from dependency");

    MatrixCalculationSequence independent;
    Require(AddMatrixCalculationOperation(independent,
        Operation(MatrixData(2,2,{1,0,0,1}), {2,3})) != 0 &&
        AddMatrixCalculationOperation(independent,
        Operation(MatrixData(2,2,{2,0,0,3}), {4,5})) != 0,
        "two independent manual operations");
    const auto independentResolved = ResolveMatrixCalculationSequence(independent);
    Require(independentResolved.valid &&
        independentResolved.finalResult->vector == std::vector<double>({8,15}),
        "sequence order does not imply dependency");

    MatrixCalculationSequence threeChain;
    Require(AddMatrixCalculationOperation(threeChain,
        Operation(MatrixData(2,2,{1,2,3,4}), {5,6})) != 0,
        "add three-chain seed");
    auto chained = Operation(MatrixData(2,2,{1,1,0,1}), {0,0});
    chained.matrixVector.vectorSource = CalculationOperandSource::PreviousResult;
    auto chainedThird = Operation(MatrixData(2,2,{1,0,1,1}), {0,0});
    chainedThird.matrixVector.vectorSource =
        CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(threeChain, chained) != 0 &&
        AddMatrixCalculationOperation(threeChain, chainedThird) != 0,
        "add three chained operations");
    const auto threeResolved = ResolveMatrixCalculationSequence(threeChain);
    Require(threeResolved.valid &&
        threeResolved.finalResult->vector == std::vector<double>({56,95}),
        "three previous-result operations resolve directly");

    MatrixCalculationSequence reordered = threeChain;
    const auto movedId = reordered.operations.back().id;
    Require(MoveMatrixCalculationOperation(reordered, movedId, -1),
        "reorder dependent operation");
    const auto reorderedResolved = ResolveMatrixCalculationSequence(reordered);
    Require(reorderedResolved.valid &&
        reorderedResolved.finalResult->vector == std::vector<double>({73,56}),
        "reorder recomputes dependency chain without cached results");
    const MatrixCalculationSequence cloned = threeChain;
    Require(cloned.operations[0].id == threeChain.operations[0].id &&
        cloned.operations[2].id == threeChain.operations[2].id,
        "value-semantic clone preserves operation ids");

    const auto duplicate = DuplicateMatrixCalculationOperation(sequence, first);
    Require(duplicate != 0 && duplicate != first && duplicate != second &&
        duplicate != thirdId, "duplicate fresh id");
    Require(MoveMatrixCalculationOperation(sequence, duplicate, -1),
        "move preserves id");
    Require(RemoveMatrixCalculationOperation(sequence, duplicate), "delete");

    MatrixCalculationSequence invalid;
    auto previous = secondOperation;
    const auto invalidId = AddMatrixCalculationOperation(invalid, previous);
    Require(invalidId != 0, "add invalid dependency operation");
    Require(!ResolveMatrixCalculationSequence(invalid).valid,
        "first previous result fails closed");
    MatrixCalculationSequence allDisabled;
    auto only = Operation(MatrixData(2,2,{1,0,0,1}), {1,2});
    only.enabled = false;
    Require(AddMatrixCalculationOperation(allDisabled, only) != 0,
        "add disabled operation");
    const auto empty = ResolveMatrixCalculationSequence(allDisabled);
    Require(empty.valid && !empty.finalResult, "all disabled no result");
}

void TestMatrixMatrixDependencies()
{
    MatrixCalculationSequence sequence;
    auto first=MatrixOperation(MatrixData(2,2,{1,2,3,4}),
        MatrixData(2,2,{5,6,7,8}));
    const auto firstId=AddMatrixCalculationOperation(sequence,first);
    auto second=MatrixOperation(MatrixData(2,2,{1,0,0,2}),
        MatrixData(2,2,{0,0,0,0}));
    second.matrixMatrix.matrixBSource=CalculationOperandSource::PreviousResult;
    second.matrixASource=CalculationOperandSource::Manual;
    second.matrixPowerExponent=7;
    const auto secondId=AddMatrixCalculationOperation(sequence,second);
    auto resolved=ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid && resolved.operations.size()==2 &&
        resolved.operations[1].rightMatrix.Values()==
            std::vector<double>({19,22,43,50}) &&
        resolved.finalResult->matrix.Values()==
            std::vector<double>({19,22,86,100}),
        "matrix PreviousResult chain preserves matrix type");
    const auto duplicate=DuplicateMatrixCalculationOperation(sequence,secondId);
    Require(duplicate!=0 && duplicate!=secondId &&
        sequence.operations.back().matrixMatrix.matrixBSource==
            CalculationOperandSource::PreviousResult &&
        sequence.operations.back().matrixASource==
            CalculationOperandSource::Manual &&
        sequence.operations.back().matrixPowerExponent==7,
        "matrix operation duplicate preserves state with fresh identity");
    Require(MoveMatrixCalculationOperation(sequence,duplicate,-1) &&
        sequence.operations[1].id==duplicate,
        "mixed matrix reorder preserves operation identity");
    Require(ToggleMatrixCalculationOperationEnabled(sequence,duplicate),
        "matrix disabled operation mutation");
    (void)firstId;

    MatrixCalculationSequence wrongVectorToMatrix;
    Require(AddMatrixCalculationOperation(wrongVectorToMatrix,
        Operation(MatrixData(2,2,{1,0,0,1}),{1,2}))!=0,
        "add vector producer for type mismatch");
    auto consumeMatrix=MatrixOperation(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{1,0,0,1}));
    consumeMatrix.matrixMatrix.matrixBSource=
        CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(wrongVectorToMatrix,consumeMatrix)!=0,
        "add matrix consumer for type mismatch");
    Require(!ResolveMatrixCalculationSequence(wrongVectorToMatrix).valid,
        "vector-to-matrix PreviousResult fails closed");

    MatrixCalculationSequence wrongMatrixToVector;
    Require(AddMatrixCalculationOperation(wrongMatrixToVector,first)!=0,
        "add matrix producer for type mismatch");
    auto consumeVector=Operation(MatrixData(2,2,{1,0,0,1}),{1,2});
    consumeVector.matrixVector.vectorSource=CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(wrongMatrixToVector,consumeVector)!=0,
        "add vector consumer for type mismatch");
    Require(!ResolveMatrixCalculationSequence(wrongMatrixToVector).valid,
        "matrix-to-vector PreviousResult fails closed");

    MatrixCalculationSequence disabledMiddle;
    Require(AddMatrixCalculationOperation(disabledMiddle,first)!=0,
        "add disabled-chain seed");
    auto disabled=MatrixOperation(MatrixData(2,2,{9,0,0,9}),
        MatrixData(2,2,{1,0,0,1}));
    disabled.enabled=false;
    Require(AddMatrixCalculationOperation(disabledMiddle,disabled)!=0 &&
        AddMatrixCalculationOperation(disabledMiddle,second)!=0,
        "add disabled middle and dependent matrix operation");
    Require(ResolveMatrixCalculationSequence(disabledMiddle).valid,
        "disabled middle matrix operation is absent from dependency chain");
}

void TestEditorProjectionAndModeIsolation()
{
    for (int value = static_cast<int>(MathematicalAnimationMode::None);
         value <= static_cast<int>(
            MathematicalAnimationMode::MatrixCalculationSequence); ++value)
    {
        const auto mode = MathematicalAnimationModeFromValue(value);
        Require(mode && static_cast<int>(*mode) == value,
            "every typed Mathematical Animation item round-trips");
    }
    Require(!MathematicalAnimationModeFromValue(-1) &&
        !MathematicalAnimationModeFromValue(7),
        "out-of-range mode fails closed without clamp fallback");

    MatrixCalculationSequence emptySequence;
    auto emptyProjection = BuildMatrixCalculationEditorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        emptySequence, 0);
    Require(emptyProjection.outerEditor && emptyProjection.emptyState &&
        emptyProjection.addEnabled && !emptyProjection.duplicateEnabled &&
        !emptyProjection.deleteEnabled && !emptyProjection.moveUpEnabled &&
        !emptyProjection.moveDownEnabled &&
        !emptyProjection.inspector.selectedOperation,
        "empty sequence keeps outer editor and Add available while hiding "
        "the selected-operation inspector");
    Require(!BuildMatrixCalculationEditorProjection(
            MathematicalAnimationMode::MatrixTransformationSequence,
            emptySequence, 0).outerEditor,
        "transformation mode does not project calculation outer editor");

    const auto firstAdded = AddMatrixCalculationOperation(emptySequence);
    Require(firstAdded != 0, "first Add uses canonical default operation");
    auto firstProjection = BuildMatrixCalculationEditorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        emptySequence, firstAdded);
    Require(emptySequence.operations.size() == 1 &&
        emptySequence.operations.front().id == firstAdded &&
        emptySequence.operations.front().type ==
            MatrixCalculationOperationType::MatrixVectorMultiply &&
        firstProjection.outerEditor && !firstProjection.emptyState &&
        firstProjection.inspector.operationType &&
        firstProjection.inspector.matrix &&
        firstProjection.inspector.manualVector &&
        ResolveMatrixCalculationSequence(emptySequence).valid,
        "first Add selects a valid default Matrix-by-Vector inspector");
    Require(RemoveMatrixCalculationOperation(emptySequence, firstAdded),
        "delete sole operation");
    const auto afterDeleteSelection = ReconcileMatrixCalculationSelection(
        emptySequence, firstAdded);
    emptyProjection = BuildMatrixCalculationEditorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        emptySequence, afterDeleteSelection);
    Require(afterDeleteSelection == 0 && emptyProjection.outerEditor &&
        emptyProjection.emptyState && emptyProjection.addEnabled &&
        !emptyProjection.inspector.selectedOperation,
        "delete-last returns to accessible empty state without implicit data");
    Require(BuildMatrixCalculationEditorProjection(
            MathematicalAnimationMode::MatrixTransformationSequence,
            emptySequence, 0).outerEditor == false &&
        BuildMatrixCalculationEditorProjection(
            MathematicalAnimationMode::MatrixCalculationSequence,
            emptySequence, 0).outerEditor,
        "empty calculation editor returns after mode switch away and back");

    MatrixCalculationOperation manual;
    const auto manualProjection = BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence, &manual);
    Require(manualProjection.sequence && manualProjection.selectedOperation &&
        manualProjection.enabled && manualProjection.operationType &&
        manualProjection.matrix &&
        manualProjection.vectorSource && manualProjection.manualVector &&
        manualProjection.duration && manualProjection.easing &&
        manualProjection.summary,
        "manual Matrix-by-Vector projects complete inspector");
    manual.matrixVector.vectorSource = CalculationOperandSource::PreviousResult;
    const auto previousProjection = BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence, &manual);
    Require(previousProjection.operationType && previousProjection.matrix &&
        previousProjection.vectorSource &&
        !previousProjection.manualVector && previousProjection.duration &&
        previousProjection.easing,
        "PreviousResult hides only manual vector controls");
    auto matrixOperation=MatrixOperation(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{1,2,3,4}));
    const auto matrixProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,&matrixOperation);
    Require(matrixProjection.operationType && matrixProjection.matrix &&
        matrixProjection.vectorSource && matrixProjection.manualMatrix &&
        !matrixProjection.manualVector,
        "Matrix-by-Matrix projects typed manual Matrix B inspector");
    const auto* matrixAProjection=FindCalculationOperandProjection(
        matrixProjection,CalculationOperandRole::MatrixA);
    const auto* matrixBProjection=FindCalculationOperandProjection(
        matrixProjection,CalculationOperandRole::MatrixB);
    Require(matrixProjection.operandCount==2 && matrixAProjection &&
        matrixAProjection->valueType==CalculationValueType::Matrix &&
        matrixAProjection->sourceSelector && matrixAProjection->manualEditor &&
        matrixBProjection && matrixBProjection->sourceSelector &&
        matrixBProjection->manualEditor &&
        matrixProjection.matrixASource && matrixProjection.manualMatrixA &&
        matrixProjection.swapOperands && matrixProjection.swapOperandsEnabled &&
        !FindCalculationOperandProjection(matrixProjection,
            CalculationOperandRole::Vector),
        "inspector derives typed operand editors from the operation signature");
    matrixOperation.matrixMatrix.matrixBSource=
        CalculationOperandSource::PreviousResult;
    Require(!BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        &matrixOperation).manualMatrix,
        "Matrix PreviousResult hides only manual Matrix B controls");
    auto transposeOperation=TypedMatrixOperation(
        MatrixCalculationOperationType::MatrixTranspose,
        MatrixData(2,3,{1,2,3,4,5,6}));
    auto transposeProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        &transposeOperation);
    Require(transposeProjection.operandCount==1 &&
        transposeProjection.matrixASource && transposeProjection.manualMatrixA &&
        !transposeProjection.vectorSource && !transposeProjection.manualMatrix &&
        !transposeProjection.powerExponent && !transposeProjection.swapOperands,
        "unary Transpose projection naturally omits Matrix B");
    transposeOperation.type=MatrixCalculationOperationType::MatrixPower;
    const auto powerProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        &transposeOperation);
    Require(powerProjection.operandCount==1 && powerProjection.powerExponent &&
        !powerProjection.swapOperands,
        "Power projection adds only its bounded exponent parameter");
    MatrixCalculationOperation scalarOperation;
    scalarOperation.type=MatrixCalculationOperationType::ScalarMatrixMultiply;
    auto scalarProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,&scalarOperation);
    Require(scalarProjection.operandCount==2&&scalarProjection.scalarSource&&
        scalarProjection.manualScalar&&scalarProjection.matrixASource&&
        scalarProjection.manualMatrixA&&!scalarProjection.manualMatrix&&
        !scalarProjection.manualVector,
        "Scalar by Matrix projection is signature-driven");
    scalarOperation.scalarSource=CalculationOperandSource::PreviousResult;
    scalarProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,&scalarOperation);
    Require(scalarProjection.scalarSource&&!scalarProjection.manualScalar,
        "Scalar PreviousResult hides only manual Scalar editor");
    scalarOperation.type=MatrixCalculationOperationType::MatrixDeterminant;
    const auto determinantProjection=BuildMatrixCalculationInspectorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,&scalarOperation);
    Require(determinantProjection.operandCount==1&&
        determinantProjection.matrixASource&&
        determinantProjection.manualMatrixA&&!determinantProjection.scalarSource&&
        !determinantProjection.manualScalar,
        "Determinant projection exposes only Matrix A");
    matrixOperation.matrixVector.matrix=MatrixData(2,2,{2,0,0,3});
    matrixOperation.matrixVector.manualVector={7,11};
    matrixOperation.type=MatrixCalculationOperationType::MatrixVectorMultiply;
    matrixOperation.type=MatrixCalculationOperationType::MatrixMatrixMultiply;
    Require(matrixOperation.matrixMatrix.manualMatrixB.Values()==
            std::vector<double>({1,2,3,4}) &&
        matrixOperation.matrixVector.matrix.Values()==
            std::vector<double>({2,0,0,3}) &&
        matrixOperation.matrixVector.manualVector==std::vector<double>({7,11}),
        "typed operation switching preserves isolated Vector and Matrix operands");
    const auto transformationProjection =
        BuildMatrixCalculationInspectorProjection(
            MathematicalAnimationMode::MatrixTransformationSequence, &manual);
    Require(!transformationProjection.sequence &&
        !transformationProjection.matrix &&
        !transformationProjection.summary,
        "transformation mode cannot project calculation inspector");

    MatrixCalculationSequence calculations;
    const auto first = AddMatrixCalculationOperation(calculations);
    const auto second = AddMatrixCalculationOperation(calculations);
    const auto firstButtons = BuildMatrixCalculationEditorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        calculations, first);
    const auto secondButtons = BuildMatrixCalculationEditorProjection(
        MathematicalAnimationMode::MatrixCalculationSequence,
        calculations, second);
    Require(!firstButtons.moveUpEnabled && firstButtons.moveDownEnabled &&
        secondButtons.moveUpEnabled && !secondButtons.moveDownEnabled &&
        firstButtons.duplicateEnabled && firstButtons.deleteEnabled,
        "management enablement follows selected OperationId position");
    Require(ReconcileMatrixCalculationSelection(calculations, second) == second,
        "existing OperationId selection survives refresh and mode switch");
    Require(ReconcileMatrixCalculationSelection(calculations, 99999) == first,
        "missing selection deterministically reconciles to first operation");
    Require(RemoveMatrixCalculationOperation(calculations, second) &&
        ReconcileMatrixCalculationSelection(calculations, second) == first,
        "delete reconciles to deterministic surviving operation");

    const auto duplicate = DuplicateMatrixCalculationOperation(
        calculations, first);
    Require(duplicate != 0 &&
        ReconcileMatrixCalculationSelection(calculations, duplicate) ==
            duplicate,
        "duplicate receives and preserves a stable OperationId selection");
    Require(MoveMatrixCalculationOperation(calculations, duplicate, -1) &&
        calculations.operations.front().id == duplicate &&
        ReconcileMatrixCalculationSelection(calculations, duplicate) ==
            duplicate,
        "reorder preserves selection by OperationId rather than list index");
    Require(ToggleMatrixCalculationOperationEnabled(calculations, duplicate) &&
        !calculations.operations.front().enabled &&
        ReconcileMatrixCalculationSelection(calculations, duplicate) ==
            duplicate,
        "enabled mutation preserves selected OperationId");

    MathematicalAnimationConfiguration canonical;
    canonical.mode = MathematicalAnimationMode::MatrixCalculationSequence;
    canonical.matrixCalculationSequence = calculations;
    canonical.matrixCalculationSequence.operations.front().durationSeconds =
        7.25;
    canonical.matrixCalculationSequence.operations.front().matrixVector.matrix =
        MatrixData(2, 2, {2, 3, 5, 7});
    MatrixTransformationStep transformA;
    transformA.durationSeconds = 1.5;
    transformA.enabled = true;
    transformA.operation.customTarget = {11, 12, 13, 14};
    MatrixTransformationStep transformB;
    transformB.durationSeconds = 4.5;
    transformB.enabled = false;
    transformB.operation.customTarget = {21, 22, 23, 24};
    const auto transformAId = AddMatrixTransformationStep(
        canonical.matrixTransformationSequence, transformA);
    const auto transformBId = AddMatrixTransformationStep(
        canonical.matrixTransformationSequence, transformB);
    Require(transformAId != 0 && transformBId != 0,
        "create intentionally distinct transformation sequence state");
    for (const auto mode : {
        MathematicalAnimationMode::MatrixTransformationSequence,
        MathematicalAnimationMode::MatrixCalculationSequence,
        MathematicalAnimationMode::MatrixTransformationSequence,
        MathematicalAnimationMode::MatrixCalculationSequence})
        canonical.mode = mode;
    Require(canonical.matrixCalculationSequence.operations.size() == 2 &&
        canonical.matrixCalculationSequence.operations.front().id ==
            duplicate &&
        !canonical.matrixCalculationSequence.operations.front().enabled &&
        Near(canonical.matrixCalculationSequence.operations.front().
            durationSeconds, 7.25) &&
        canonical.matrixCalculationSequence.operations.front().
            matrixVector.matrix.Values() == std::vector<double>({2,3,5,7}) &&
        canonical.matrixTransformationSequence.steps.size() == 2 &&
        canonical.matrixTransformationSequence.steps[0].id == transformAId &&
        canonical.matrixTransformationSequence.steps[1].id == transformBId &&
        canonical.matrixTransformationSequence.steps[0].enabled &&
        !canonical.matrixTransformationSequence.steps[1].enabled &&
        Near(canonical.matrixTransformationSequence.steps[1].durationSeconds,
            4.5) &&
        Near(canonical.matrixTransformationSequence.steps[1].operation.
            customTarget.d, 24.0),
        "repeated mode switching preserves independent counts, values, timing, "
        "enabled state, and typed identities");
}

void TestTemporalAndGeometry()
{
    MatrixCalculationSequence sequence;
    auto first = Operation(MatrixData(2,2,{1,2,3,4}), {5,6}, 1.0);
    first.easing = Animation::AnimationCurve::Linear;
    Require(AddMatrixCalculationOperation(sequence, first) != 0,
        "add first timed operation");
    auto second = Operation(MatrixData(2,2,{1,0,0,2}), {0,0}, 3.0);
    second.matrixVector.vectorSource = CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(sequence, second) != 0,
        "add second timed operation");
    auto disabled = Operation(MatrixData(2,2,{1,0,0,1}), {1,1}, 100.0);
    disabled.enabled = false;
    Require(AddMatrixCalculationOperation(sequence, disabled) != 0,
        "add disabled timed operation");

    const auto at0 = EvaluateMatrixCalculationSequence(sequence, {0.0});
    const auto boundary = EvaluateMatrixCalculationSequence(sequence, {0.25});
    const auto at1 = EvaluateMatrixCalculationSequence(sequence, {1.0});
    Require(at0.valid && at0.activeResolvedIndex == 0 && Near(at0.linearProgress,0),
        "t0 policy");
    Require(boundary.activeResolvedIndex == 1 && Near(boundary.linearProgress,0),
        "exact boundary selects next");
    Require(at1.activeResolvedIndex == 1 && Near(at1.linearProgress,1) &&
        Near(at1.totalDuration,4), "t1 and duration");
    const auto seekA = EvaluateMatrixCalculationSequence(sequence, {0.8});
    (void)EvaluateMatrixCalculationSequence(sequence, {0.2});
    const auto seekB = EvaluateMatrixCalculationSequence(sequence, {0.8});
    Require(seekA.activeOperationId == seekB.activeOperationId &&
        Near(seekA.presentationProgress,seekB.presentationProgress),
        "random seek stateless");
    const auto seekReverse = EvaluateMatrixCalculationSequence(sequence, {0.2});
    const auto seekReverseAgain = EvaluateMatrixCalculationSequence(sequence, {0.2});
    Require(seekReverse.activeOperationId == seekReverseAgain.activeOperationId &&
        Near(seekReverse.presentationProgress,
            seekReverseAgain.presentationProgress), "reverse scrub deterministic");
    const auto geometryA = BuildMatrixCalculationGeometry(sequence, at0);
    const auto geometryB = BuildMatrixCalculationGeometry(sequence, at1);
    Require(geometryA.valid && geometryB.valid &&
        Near(geometryA.bounds.Width(), geometryB.bounds.Width()) &&
        Near(geometryA.bounds.Height(), geometryB.bounds.Height()),
        "stable sequence viewport envelope");
    Require(FindGeometryRole(geometryA, CalculationGeometryRole::ResultValue,
            0, 1) &&
        FindGeometryRole(geometryB, CalculationGeometryRole::ResultValue,
            0, 0),
        "result vector progresses from reserved placeholders to values");
}

void TestStructuredPresentation()
{
    MatrixCalculationSequence sequence;
    Require(AddMatrixCalculationOperation(sequence,
        Operation(MatrixData(2,2,{1,2,3,4}), {5,6})) != 0,
        "add structured presentation operation");
    const auto resolved = ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid, "resolve structured presentation operation");
    const auto plan = BuildMatrixCalculationPlan(resolved.operations.front());
    Require(plan.valid && plan.presentationSteps.size() == 13,
        "structured plan stage count");

    std::vector<EvaluatedMathematicalGeometry> stages;
    stages.reserve(plan.presentationSteps.size());
    for (std::size_t index = 0; index < plan.presentationSteps.size(); ++index)
    {
        const double progress = (static_cast<double>(index) + 0.5) /
            static_cast<double>(plan.presentationSteps.size());
        const auto frame = EvaluateMatrixCalculationSequence(sequence,
            {progress});
        Require(frame.valid && frame.activePresentationStepIndex == index &&
            std::abs(frame.activePresentationStepProgress - 0.5) <= 1.0e-6,
            "typed presentation stage and local progress");
        stages.push_back(BuildMatrixCalculationGeometry(sequence, frame));
        Require(FiniteGeometry(stages.back()),
            "every structured stage produces finite geometry");
        if (index != 0)
            Require(stages[index].bounds.left == stages[0].bounds.left &&
                stages[index].bounds.top == stages[0].bounds.top &&
                stages[index].bounds.right == stages[0].bounds.right &&
                stages[index].bounds.bottom == stages[0].bounds.bottom,
                "operation envelope remains exact across stages");
    }

    const auto& operands = stages[0];
    Require(CountGeometryRole(operands,
            CalculationGeometryRole::MatrixValue) >= 4 &&
        CountGeometryRole(operands, CalculationGeometryRole::InputValue) == 2 &&
        FindGeometryRole(operands, CalculationGeometryRole::ResultValue,0,1) &&
        FindGeometryRole(operands, CalculationGeometryRole::ResultValue,1,1),
        "show operands reserves matrix vector and result slots");
    const auto* selected = FindGeometryRole(stages[1],
        CalculationGeometryRole::MatrixValue, 0, 0);
    Require(selected && selected->highlighted,
        "select row highlights the active matrix row");
    Require(CountGeometryRole(stages[2], CalculationGeometryRole::PairTerm) == 2 &&
        CountGeometryRole(stages[2],
            CalculationGeometryRole::PairConnector) == 2,
        "pair terms exposes aligned row/vector pairing");
    Require(CountGeometryRole(stages[3],
            CalculationGeometryRole::ProductTerm) == 2,
        "multiply terms exposes per-column products");
    const auto* sum = FindGeometryRole(stages[4],
        CalculationGeometryRole::SumExpression, 0, 0);
    Require(sum && sum->text == L"5 + 12",
        "sum terms preserves readable signed arithmetic");
    Require(FindGeometryRole(stages[5],
            CalculationGeometryRole::ResolvedExpression, 0, 0) &&
        FindGeometryRole(stages[5],
            CalculationGeometryRole::ResultValue, 0, 0),
        "resolve component commits the active result slot");
    Require(FindGeometryRole(stages[11],
            CalculationGeometryRole::ResultValue, 0, 0) &&
        FindGeometryRole(stages[11],
            CalculationGeometryRole::ResultValue, 1, 0) &&
        FindGeometryRole(stages[12],
            CalculationGeometryRole::ResultValue, 1, 0),
        "assemble and complete retain the full result vector");

    MatrixCalculationSequence signedSequence;
    Require(AddMatrixCalculationOperation(signedSequence,
        Operation(MatrixData(1,2,{2,-3}), {-4,0.5})) != 0,
        "add signed decimal presentation operation");
    const auto signedFrame = EvaluateMatrixCalculationSequence(signedSequence,
        {(4.5 / 8.0)});
    const auto signedGeometry = BuildMatrixCalculationGeometry(signedSequence,
        signedFrame);
    const auto* signedSum = FindGeometryRole(signedGeometry,
        CalculationGeometryRole::SumExpression, 0, 0);
    Require(signedSum && signedSum->text.find(L"+ -") == std::wstring::npos &&
        signedSum->text.find(L"\u2212") != std::wstring::npos,
        "negative and decimal products never format as plus-negative");

    const auto verifyDimensions = [](std::size_t rows, std::size_t columns)
    {
        std::vector<double> matrix(rows * columns);
        std::vector<double> vector(columns);
        for (std::size_t index = 0; index < matrix.size(); ++index)
            matrix[index] = static_cast<double>(index + 1) * 0.25;
        for (std::size_t index = 0; index < vector.size(); ++index)
            vector[index] = static_cast<double>(index);
        MatrixCalculationSequence candidate;
        if (!AddMatrixCalculationOperation(candidate,
            Operation(MatrixData(rows, columns, std::move(matrix)),
                std::move(vector)))) return false;
        const auto frame = EvaluateMatrixCalculationSequence(candidate,{0.5});
        const auto geometry = BuildMatrixCalculationGeometry(candidate,frame);
        return FiniteGeometry(geometry) &&
            CountGeometryRole(geometry,
                CalculationGeometryRole::MatrixValue) >= rows * columns &&
            CountGeometryRole(geometry,
                CalculationGeometryRole::InputValue) == columns;
    };
    Require(verifyDimensions(1,1) && verifyDimensions(2,3) &&
        verifyDimensions(3,2) && verifyDimensions(4,4),
        "structured layout supports every bounded m-by-n shape");
}

void TestStructuredMatrixPresentation()
{
    MatrixCalculationSequence sequence;
    Require(AddMatrixCalculationOperation(sequence,MatrixOperation(
        MatrixData(2,2,{1,2,3,4}),MatrixData(2,2,{5,6,7,8})))!=0,
        "add structured matrix multiplication");
    const auto resolved=ResolveMatrixCalculationSequence(sequence);
    const auto plan=BuildMatrixCalculationPlan(resolved.operations.front());
    Require(plan.valid && plan.presentationSteps.size()==23,
        "structured matrix plan");
    std::vector<EvaluatedMathematicalGeometry> stages;
    for(std::size_t index=0;index<plan.presentationSteps.size();++index)
    {
        const auto frame=EvaluateMatrixCalculationSequence(sequence,
            {(static_cast<double>(index)+0.5)/plan.presentationSteps.size()});
        auto geometry=BuildMatrixCalculationGeometry(sequence,frame);
        Require(frame.valid && frame.activePresentationStepIndex==index &&
            FiniteGeometry(geometry),"finite matrix presentation stage");
        if(!stages.empty())
            Require(geometry.bounds.left==stages.front().bounds.left &&
                geometry.bounds.top==stages.front().bounds.top &&
                geometry.bounds.right==stages.front().bounds.right &&
                geometry.bounds.bottom==stages.front().bounds.bottom,
                "matrix operation envelope remains stable");
        stages.push_back(std::move(geometry));
    }
    Require(CountGeometryRole(stages[0],CalculationGeometryRole::MatrixValue)>=4 &&
        CountGeometryRole(stages[0],CalculationGeometryRole::InputValue)==4 &&
        FindGeometryRole(stages[0],CalculationGeometryRole::ResultValue,0,128) &&
        FindGeometryRole(stages[0],CalculationGeometryRole::ResultValue,1,129),
        "operands reserve complete result matrix");
    Require(FindGeometryRole(stages[6],CalculationGeometryRole::MatrixValue,0,0)->highlighted &&
        !FindGeometryRole(stages[6],CalculationGeometryRole::InputValue,0,1)->highlighted &&
        FindGeometryRole(stages[7],CalculationGeometryRole::InputValue,0,1)->highlighted &&
        FindGeometryRole(stages[7],CalculationGeometryRole::InputValue,1,1)->highlighted &&
        FindGeometryRole(stages[7],CalculationGeometryRole::ActiveColumnLabel,0,1),
        "C12 visibly highlights row and column without moving cells");
    Require(CountGeometryRole(stages[7],CalculationGeometryRole::PairTerm)==2 &&
        CountGeometryRole(stages[8],CalculationGeometryRole::ProductTerm)==2,
        "matrix cell pair and product stages");
    const auto* sum=FindGeometryRole(stages[9],
        CalculationGeometryRole::SumExpression,0,1);
    Require(sum && sum->text==L"6 + 16",
        "C12 sum is derived from typed products");
    Require(FindGeometryRole(stages[10],CalculationGeometryRole::ResultValue,0,0) &&
        FindGeometryRole(stages[10],CalculationGeometryRole::ResultValue,0,1) &&
        FindGeometryRole(stages[10],CalculationGeometryRole::ResultValue,1,128),
        "resolved matrix cells persist while unresolved cells remain reserved");
    Require(FindGeometryRole(stages[21],CalculationGeometryRole::ResultValue,1,1) &&
        FindGeometryRole(stages[22],CalculationGeometryRole::ResultValue,1,1),
        "assemble and complete retain full result matrix");

    const auto verify=[](std::size_t ar,std::size_t ac,std::size_t bc)
    {
        std::vector<double> a(ar*ac,1.0),b(ac*bc,1.0);
        MatrixCalculationSequence candidate;
        if(!AddMatrixCalculationOperation(candidate,MatrixOperation(
            MatrixData(ar,ac,std::move(a)),MatrixData(ac,bc,std::move(b)))))
            return false;
        const auto frame=EvaluateMatrixCalculationSequence(candidate,{0.5});
        return FiniteGeometry(BuildMatrixCalculationGeometry(candidate,frame));
    };
    Require(verify(1,1,1)&&verify(2,2,2)&&verify(2,3,2)&&
        verify(3,2,4)&&verify(4,4,4),
        "structured matrix presentation supports bounded rectangular shapes");
}

void TestFormalTransport()
{
    MatrixCalculationSequence sequence;
    for (int index = 0; index < 5; ++index)
    {
        auto operation = Operation(MatrixData(2,2,{1.0 + index,2,3,4}),
            {5,6}, 1.0 + index);
        if (index != 0) operation.matrixVector.vectorSource =
            CalculationOperandSource::PreviousResult;
        Require(AddMatrixCalculationOperation(sequence, operation) != 0,
            "add transport operation");
    }
    CalculationFormalTransport::TransportSet encoded;
    Require(CalculationFormalTransport::Encode(sequence, 79, encoded),
        "encode bounded transport");
    Require(encoded.header.chunkCount == 2 &&
        encoded.chunks[0].operationCount == 4 &&
        encoded.chunks[1].operationCount == 1, "transport chunk bounds");
    MatrixCalculationSequence decoded;
    Require(CalculationFormalTransport::Decode(encoded, decoded) &&
        decoded.operations.size() == 5 &&
        decoded.operations[4].id == sequence.operations[4].id &&
        decoded.operations[4].matrixVector.vectorSource ==
            CalculationOperandSource::PreviousResult,
        "transport round trip");
    const auto resolved = ResolveMatrixCalculationSequence(decoded);
    Require(resolved.valid && resolved.finalResult &&
        resolved.finalResult->type == CalculationValueType::Vector,
        "production reconstruction dependency");
    const auto frame = EvaluateMatrixCalculationSequence(decoded, {0.55});
    const auto geometry = BuildMatrixCalculationGeometry(decoded, frame);
    Require(frame.valid && frame.hasActiveOperation && geometry.valid,
        "decoded production state evaluates to mathematical geometry");
    auto corrupt = encoded;
    corrupt.chunks[1].generation = 78;
    Require(!CalculationFormalTransport::Decode(corrupt, decoded),
        "generation mismatch fails closed");
    corrupt = encoded;
    corrupt.chunks[0].operationCount = 3;
    Require(!CalculationFormalTransport::Decode(corrupt, decoded),
        "missing record fails closed");
    MatrixCalculationSequence oversized;
    for (std::size_t index = 0; index <= kMaximumCalculationOperations; ++index)
        oversized.operations.push_back(Operation(
            MatrixData(2,2,{1,0,0,1}), {1,1}));
    Require(!CalculationFormalTransport::Encode(oversized, 80, encoded),
        "oversized sequence rejected without truncation");

    MatrixCalculationSequence matrixSequence;
    auto matrixFirst=MatrixOperation(MatrixData(2,2,{1,2,3,4}),
        MatrixData(2,2,{5,6,7,8}));
    Require(AddMatrixCalculationOperation(matrixSequence,matrixFirst)!=0,
        "add matrix transport operation");
    auto matrixSecond=MatrixOperation(MatrixData(2,2,{1,0,0,1}),
        MatrixData(2,2,{0,0,0,0}));
    matrixSecond.matrixMatrix.matrixBSource=
        CalculationOperandSource::PreviousResult;
    Require(AddMatrixCalculationOperation(matrixSequence,matrixSecond)!=0,
        "add PreviousResult matrix transport operation");
    Require(CalculationFormalTransport::Encode(matrixSequence,80,encoded) &&
        encoded.header.version==CalculationFormalTransport::kVersion &&
        encoded.matrixOperandChunks[0].operationCount==2,
        "encode versioned matrix companion transport");
    Require(CalculationFormalTransport::Decode(encoded,decoded) &&
        decoded.operations[0].type==
            MatrixCalculationOperationType::MatrixMatrixMultiply &&
        decoded.operations[0].matrixMatrix.manualMatrixB.Values()==
            std::vector<double>({5,6,7,8}) &&
        decoded.operations[1].matrixMatrix.matrixBSource==
            CalculationOperandSource::PreviousResult,
        "matrix operation transport round trip");
    auto version2=encoded;
    version2.header.version=CalculationFormalTransport::kMatrixOperandVersion;
    for(auto& chunk:version2.chunks)
        chunk.version=CalculationFormalTransport::kMatrixOperandVersion;
    for(auto& chunk:version2.matrixOperandChunks)
        chunk.version=CalculationFormalTransport::kMatrixOperandVersion;
    Require(CalculationFormalTransport::Decode(version2,decoded) &&
        decoded.operations.size()==2 &&
        decoded.operations[0].matrixASource==CalculationOperandSource::Manual &&
        decoded.operations[0].matrixPowerExponent==2,
        "v2 Matrix-B transport remains backward compatible with defaults");
    const auto matrixResolved=ResolveMatrixCalculationSequence(decoded);
    Require(matrixResolved.valid && matrixResolved.finalResult &&
        matrixResolved.finalResult->type==CalculationValueType::Matrix,
        "formal matrix transport reconstructs typed calculation");
    const auto previewFrame=EvaluateMatrixCalculationSequence(matrixSequence,{0.6});
    const auto formalFrame=EvaluateMatrixCalculationSequence(decoded,{0.6});
    const auto previewGeometry=BuildMatrixCalculationGeometry(
        matrixSequence,previewFrame);
    const auto formalGeometry=BuildMatrixCalculationGeometry(decoded,formalFrame);
    Require(previewFrame.activeOperationId==formalFrame.activeOperationId &&
        previewFrame.activePresentationStepIndex==
            formalFrame.activePresentationStepIndex &&
        previewGeometry.valid && formalGeometry.valid &&
        previewGeometry.elements.size()==formalGeometry.elements.size() &&
        previewGeometry.bounds.left==formalGeometry.bounds.left &&
        previewGeometry.bounds.top==formalGeometry.bounds.top &&
        previewGeometry.bounds.right==formalGeometry.bounds.right &&
        previewGeometry.bounds.bottom==formalGeometry.bounds.bottom,
        "decoded Formal state shares Preview temporal geometry authority");

    MatrixCalculationSequence mixedSequence;
    Require(AddMatrixCalculationOperation(mixedSequence,Operation(
            MatrixData(2,2,{1,0,0,1}),{2,3}))!=0 &&
        AddMatrixCalculationOperation(mixedSequence,MatrixOperation(
            MatrixData(2,2,{1,2,3,4}),MatrixData(2,2,{5,6,7,8})))!=0 &&
        CalculationFormalTransport::Encode(mixedSequence,81,encoded) &&
        CalculationFormalTransport::Decode(encoded,decoded) &&
        decoded.operations.size()==2 &&
        decoded.operations[0].type==
            MatrixCalculationOperationType::MatrixVectorMultiply &&
        decoded.operations[1].type==
            MatrixCalculationOperationType::MatrixMatrixMultiply &&
        decoded.operations[1].matrixMatrix.manualMatrixB.Values()==
            std::vector<double>({5,6,7,8}),
        "mixed Vector/Matrix operation transport preserves typed operands");
    Require(ResolveMatrixCalculationSequence(decoded).valid,
        "mixed independent Formal operations reconstruct without conversion");

    MatrixCalculationSequence completeFamily;
    for(const auto type:{MatrixCalculationOperationType::MatrixAdd,
        MatrixCalculationOperationType::MatrixSubtract,
        MatrixCalculationOperationType::MatrixHadamardProduct,
        MatrixCalculationOperationType::MatrixTranspose,
        MatrixCalculationOperationType::MatrixPower})
    {
        auto operation=TypedMatrixOperation(type,
            MatrixData(2,2,{1,2,3,4}),MatrixData(2,2,{5,6,7,8}));
        if(type==MatrixCalculationOperationType::MatrixTranspose)
            operation.matrixASource=CalculationOperandSource::PreviousResult;
        if(type==MatrixCalculationOperationType::MatrixPower)
        {
            operation.matrixASource=CalculationOperandSource::PreviousResult;
            operation.matrixPowerExponent=3;
        }
        Require(AddMatrixCalculationOperation(completeFamily,operation)!=0,
            "add complete family transport operation");
    }
    // The first three operations are independent; the unary operations then
    // consume their immediate Matrix predecessor.
    Require(CalculationFormalTransport::Encode(completeFamily,83,encoded) &&
        encoded.parameterChunks[0].operationCount==4 &&
        encoded.parameterChunks[1].operationCount==1 &&
        CalculationFormalTransport::Decode(encoded,decoded) &&
        decoded.operations.size()==5 &&
        decoded.operations[3].matrixASource==
            CalculationOperandSource::PreviousResult &&
        decoded.operations[4].matrixPowerExponent==3 &&
        ResolveMatrixCalculationSequence(decoded).valid,
        "v3 transport round-trips every new operation and companion state");
    auto version3=encoded;
    version3.header.version=CalculationFormalTransport::kParameterVersion;
    for(auto& chunk:version3.chunks)
        chunk.version=CalculationFormalTransport::kParameterVersion;
    for(auto& chunk:version3.matrixOperandChunks)
        chunk.version=CalculationFormalTransport::kParameterVersion;
    for(auto& chunk:version3.parameterChunks)
        chunk.version=CalculationFormalTransport::kParameterVersion;
    Require(CalculationFormalTransport::Decode(version3,decoded)&&
        decoded.operations.size()==5&&
        decoded.operations.back().type==
            MatrixCalculationOperationType::MatrixPower,
        "v3 parameter transport remains backward compatible");
    corrupt=encoded;
    corrupt.parameterChunks[0].operations[0].operationId++;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "parameter companion OperationId mismatch fails closed");
    corrupt=encoded;
    corrupt.parameterChunks[1].operations[0].matrixPowerExponent=9;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "out-of-range transported exponent fails closed");
    corrupt=encoded;
    corrupt.parameterChunks[0].operations[0].matrixASource=99;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "malformed Matrix-A source fails closed");

    Require(CalculationFormalTransport::Encode(matrixSequence,82,encoded),
        "restore matrix transport corruption fixture");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].generation=79;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "matrix companion generation mismatch fails closed");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].operationCount=0;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "missing matrix companion records fail closed");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].operations[0].rows=0;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "invalid matrix companion dimensions fail closed");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].operations[0].operationId++;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "Matrix-B companion cannot bind to another OperationId");
    corrupt=encoded;
    corrupt.chunks[0].operations[0].type=99;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "malformed operation enum fails closed");
    corrupt=encoded;
    corrupt.chunks[0].operations[0].vectorSource=99;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "malformed operand-source enum fails closed");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].magic=0;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "malformed matrix companion payload fails closed");
    corrupt=encoded;
    corrupt.matrixOperandChunks[0].operations[0].values[0]=
        std::numeric_limits<double>::infinity();
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "nonfinite matrix companion fails closed");
    static_assert(sizeof(CalculationFormalTransport::Header)<=1024);
    static_assert(sizeof(CalculationFormalTransport::Chunk)<=1024);
    static_assert(sizeof(CalculationFormalTransport::MatrixOperandChunk)<=1024);
    static_assert(sizeof(CalculationFormalTransport::OperationParameterChunk)<=1024);
    std::cout << "Calculation transport sizes: Header="
        << sizeof(CalculationFormalTransport::Header) << " OperationRecord="
        << sizeof(CalculationFormalTransport::OperationRecord) << " Chunk="
        << sizeof(CalculationFormalTransport::Chunk) << " MatrixOperandChunk="
        << sizeof(CalculationFormalTransport::MatrixOperandChunk)
        << " MatrixOperandRecord="
        << sizeof(CalculationFormalTransport::MatrixOperandRecord) << '\n';
    std::cout << "Calculation parameter transport sizes: Record="
        << sizeof(CalculationFormalTransport::OperationParameterRecord)
        << " Chunk="
        << sizeof(CalculationFormalTransport::OperationParameterChunk)
        << " ScalarRecord="
        << sizeof(CalculationFormalTransport::ScalarOperandRecord)
        << " ScalarChunk="
        << sizeof(CalculationFormalTransport::ScalarOperandChunk) << '\n';
}

void TestScalarCalculationFoundation()
{
    Require(CalculationValue::Scalar(2.0).IsValid() &&
        !CalculationValue::Scalar(std::numeric_limits<double>::infinity()).IsValid() &&
        CalculationValue::Scalar(2.0).type == CalculationValueType::Scalar,
        "Scalar is a distinct finite CalculationValue");
    const MatrixData matrix(2,2,{1,2,3,4});
    const auto scaled=MultiplyScalarMatrix(2.0,matrix);
    Require(scaled.IsValid() && scaled.value.Values()==
        std::vector<double>({2,4,6,8}),"Scalar times Matrix arithmetic");
    Require(!MultiplyScalarMatrix(std::numeric_limits<double>::quiet_NaN(),
        matrix).IsValid(),"nonfinite Scalar fails closed");
    Require(TraceMatrix(matrix).IsValid()&&TraceMatrix(matrix).value==5.0,
        "Trace arithmetic");
    Require(DeterminantMatrix(matrix).IsValid()&&
        DeterminantMatrix(matrix).value==-2.0,"2x2 determinant arithmetic");
    Require(std::abs(DeterminantMatrix(
        MatrixData(3,3,{1,2,3,0,1,4,5,6,0})).value-1.0)<1e-12,
        "3x3 determinant arithmetic");
    Require(DeterminantMatrix(MatrixData(2,2,{0,1,1,0})).value==-1.0,
        "determinant pivot row swap changes sign");
    Require(DeterminantMatrix(MatrixData(2,2,{1,2,2,4})).value==0.0,
        "singular determinant is zero");
    Require(!TraceMatrix(MatrixData(2,3,{1,2,3,4,5,6})).IsValid() &&
        !DeterminantMatrix(MatrixData(2,3,{1,2,3,4,5,6})).IsValid(),
        "Scalar matrix functions reject rectangular input");
    const auto rectangular=MultiplyScalarMatrix(-0.5,
        MatrixData(2,3,{2,4,6,8,10,12}));
    Require(rectangular.IsValid()&&rectangular.value.Values()==
        std::vector<double>({-1,-2,-3,-4,-5,-6}),
        "Scalar multiplication preserves rectangular shape");
    Require(TraceMatrix(MatrixData(4,4,{1,0,0,0,0,2,0,0,
        0,0,3,0,0,0,0,4})).value==10.0,
        "4x4 Trace");
    Require(std::abs(DeterminantMatrix(MatrixData(4,4,{2,1,0,0,
        0,3,1,0,0,0,4,1,0,0,0,5})).value-120.0)<1e-12,
        "4x4 determinant known result");

    MatrixCalculationSequence sequence;
    MatrixCalculationOperation determinant;
    determinant.type=MatrixCalculationOperationType::MatrixDeterminant;
    determinant.matrixMatrix.matrixA=matrix;
    Require(AddMatrixCalculationOperation(sequence,determinant)!=0,
        "add determinant operation");
    MatrixCalculationOperation scalarMatrix;
    scalarMatrix.type=MatrixCalculationOperationType::ScalarMatrixMultiply;
    scalarMatrix.scalarSource=CalculationOperandSource::PreviousResult;
    scalarMatrix.matrixMatrix.matrixA=MatrixData(2,2,{5,6,7,8});
    Require(AddMatrixCalculationOperation(sequence,scalarMatrix)!=0,
        "add Scalar times Matrix operation");
    const auto resolved=ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid&&resolved.operations.size()==2&&
        resolved.operations[0].result.type==CalculationValueType::Scalar&&
        resolved.finalResult&&resolved.finalResult->type==CalculationValueType::Matrix&&
        resolved.finalResult->matrix.Values()==
            std::vector<double>({-10,-12,-14,-16}),
        "Matrix to Scalar to Matrix typed chain");
    const auto determinantPlan=BuildMatrixCalculationPlan(
        resolved.operations.front());
    Require(determinantPlan.valid&&std::any_of(
        determinantPlan.presentationSteps.begin(),
        determinantPlan.presentationSteps.end(),[](const auto& step){
            return step.kind==CalculationPresentationStepKind::MultiplyTerms;
        })&&std::any_of(determinantPlan.presentationSteps.begin(),
        determinantPlan.presentationSteps.end(),[](const auto& step){
            return step.kind==CalculationPresentationStepKind::CommitScalarResult;
        }),"2x2 determinant plan exposes products and Scalar commit");
    MatrixCalculationSequence traceSequence;
    MatrixCalculationOperation trace;
    trace.type=MatrixCalculationOperationType::MatrixTrace;
    trace.matrixMatrix.matrixA=MatrixData(3,3,{1,2,3,4,5,6,7,8,9});
    Require(AddMatrixCalculationOperation(traceSequence,trace)!=0,
        "add Trace operation");
    const auto traceResolved=ResolveMatrixCalculationSequence(traceSequence);
    const auto tracePlan=BuildMatrixCalculationPlan(traceResolved.operations[0]);
    Require(traceResolved.valid&&traceResolved.finalResult->scalar==15.0&&
        std::count_if(tracePlan.presentationSteps.begin(),
            tracePlan.presentationSteps.end(),[](const auto& step){
                return step.kind==CalculationPresentationStepKind::IdentifyDiagonal;
            })==3,"Trace plan visits diagonal in order");
    std::optional<MathRectD> stableBounds;
    for(const double progress:{0.0,0.75,0.25,1.0,0.5})
    {
        const auto frame=EvaluateMatrixCalculationSequence(traceSequence,
            {progress});
        const auto geometry=BuildMatrixCalculationGeometry(traceSequence,frame);
        Require(geometry.valid,"Scalar result geometry remains drawable");
        if(stableBounds)
            Require(geometry.bounds.left==stableBounds->left&&
                geometry.bounds.top==stableBounds->top&&
                geometry.bounds.right==stableBounds->right&&
                geometry.bounds.bottom==stableBounds->bottom,
                "Scalar random seek preserves stable viewport");
        else stableBounds=geometry.bounds;
    }
    const auto requireOrderedScalarExpression=[](
        MatrixCalculationOperationType type, MatrixData matrix,
        std::wstring_view expectedFunction, std::wstring_view expectedValue)
    {
        MatrixCalculationSequence scalarSequence;
        MatrixCalculationOperation scalarOperation;
        scalarOperation.type=type;
        scalarOperation.matrixMatrix.matrixA=std::move(matrix);
        Require(AddMatrixCalculationOperation(scalarSequence,
            std::move(scalarOperation))!=0,"add scalar layout operation");
        const auto frame=EvaluateMatrixCalculationSequence(scalarSequence,
            {1.0});
        const auto geometry=BuildMatrixCalculationGeometry(scalarSequence,
            frame);
        const auto* function=FindGeometryRole(geometry,
            CalculationGeometryRole::ResultLabel);
        const auto* equals=FindGeometryRole(geometry,
            CalculationGeometryRole::EqualsOperator);
        const auto* value=FindGeometryRole(geometry,
            CalculationGeometryRole::ScalarResult);
        Require(geometry.valid&&function&&equals&&value&&
            function->text==expectedFunction&&equals->text==L"="&&
            value->text==expectedValue,
            "Scalar expression emits function, equals, and value tokens");
        Require(CountGeometryRole(geometry,
                CalculationGeometryRole::ResultLabel)==1&&
            CountGeometryRole(geometry,
                CalculationGeometryRole::EqualsOperator)==1&&
            CountGeometryRole(geometry,
                CalculationGeometryRole::ScalarResult)==1,
            "Scalar expression has one coherent token group");
        Require(function->bounds.right<=equals->bounds.left&&
            equals->bounds.right<=value->bounds.left,
            "Scalar expression tokens are ordered and non-overlapping");
        Require(function->bounds.left>=geometry.bounds.left&&
            value->bounds.right<=geometry.bounds.right,
            "Scalar expression complete bounds contain every token");
    };
    requireOrderedScalarExpression(MatrixCalculationOperationType::MatrixTrace,
        MatrixData(1,1,{0}),L"tr(A)",L"0");
    requireOrderedScalarExpression(
        MatrixCalculationOperationType::MatrixDeterminant,
        MatrixData(2,2,{1,2,3,4}),L"det(A)",L"-2");
    requireOrderedScalarExpression(MatrixCalculationOperationType::MatrixTrace,
        MatrixData(2,2,{7,0,0,8}),L"tr(A)",L"15");
    requireOrderedScalarExpression(MatrixCalculationOperationType::MatrixTrace,
        MatrixData(1,1,{123.456}),L"tr(A)",L"123.456");
    auto cloneSequence=sequence;
    const auto cloneId=DuplicateMatrixCalculationOperation(cloneSequence,
        cloneSequence.operations[1].id);
    Require(cloneId!=0&&cloneId!=cloneSequence.operations[1].id&&
        cloneSequence.operations.back().scalarSource==
            CalculationOperandSource::PreviousResult&&
        cloneSequence.operations.back().manualScalar==1.0,
        "duplicate preserves Scalar state with fresh OperationId");
    scalarMatrix.scalarSource=CalculationOperandSource::PreviousResult;
    const auto mismatch=ResolveCalculationInputs(scalarMatrix,
        CalculationValue::Matrix(matrix));
    Require(!mismatch.valid&&mismatch.error==
        CalculationInputResolutionError::PreviousResultTypeMismatch,
        "Matrix cannot implicitly satisfy Scalar slot");

    CalculationFormalTransport::TransportSet encoded;
    MatrixCalculationSequence decoded;
    Require(CalculationFormalTransport::Encode(sequence,830,encoded)&&
        CalculationFormalTransport::Decode(encoded,decoded)&&
        decoded.operations[1].scalarSource==
            CalculationOperandSource::PreviousResult&&
        decoded.operations[1].manualScalar==1.0,
        "v4 Scalar companion round trip");
    auto version4=encoded;
    version4.header.version=CalculationFormalTransport::kScalarOperandVersion;
    for(auto& chunk:version4.chunks)
        chunk.version=CalculationFormalTransport::kScalarOperandVersion;
    for(auto& chunk:version4.matrixOperandChunks)
        chunk.version=CalculationFormalTransport::kScalarOperandVersion;
    for(auto& chunk:version4.parameterChunks)
        chunk.version=CalculationFormalTransport::kScalarOperandVersion;
    for(auto& chunk:version4.scalarOperandChunks)
        chunk.version=CalculationFormalTransport::kScalarOperandVersion;
    Require(CalculationFormalTransport::Decode(version4,decoded)&&
        decoded.operations.size()==2,
        "legacy v4 Scalar transport remains decodable");
    const auto previewFrame=EvaluateMatrixCalculationSequence(sequence,{0.2});
    const auto formalFrame=EvaluateMatrixCalculationSequence(decoded,{0.2});
    const auto previewGeometry=BuildMatrixCalculationGeometry(sequence,
        previewFrame);
    const auto formalGeometry=BuildMatrixCalculationGeometry(decoded,
        formalFrame);
    Require(previewGeometry.valid&&formalGeometry.valid&&
        previewGeometry.bounds.left==formalGeometry.bounds.left&&
        previewGeometry.bounds.right==formalGeometry.bounds.right&&
        previewGeometry.elements.size()==formalGeometry.elements.size(),
        "Scalar Preview and Formal share temporal geometry");
    for(std::size_t index=0;index<previewGeometry.elements.size();++index)
        Require(previewGeometry.elements[index].key.explicitRewriteIdentity==
                formalGeometry.elements[index].key.explicitRewriteIdentity&&
            previewGeometry.elements[index].text==
                formalGeometry.elements[index].text&&
            SameRect(previewGeometry.elements[index].bounds,
                formalGeometry.elements[index].bounds),
            "Scalar Preview and Formal share exact token layout");
    auto corrupt=encoded;
    corrupt.scalarOperandChunks[0].operations[1].scalarSource=99;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "malformed Scalar source fails closed");
    corrupt=encoded;
    corrupt.scalarOperandChunks[0].operations[1].manualScalar=
        std::numeric_limits<double>::infinity();
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "nonfinite Scalar payload fails closed");
    corrupt=encoded;
    corrupt.scalarOperandChunks[0].generation++;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "stale Scalar generation fails closed");
    corrupt=encoded;
    corrupt.scalarOperandChunks[0].operations[1].operationId++;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "Scalar companion cannot bind to another OperationId");
    corrupt=encoded;
    corrupt.scalarOperandChunks[0].operationCount=0;
    Require(!CalculationFormalTransport::Decode(corrupt,decoded),
        "missing Scalar companion records fail closed");
    static_assert(sizeof(CalculationFormalTransport::ScalarOperandChunk)<=1024);
}

bool MatrixNear(const MatrixData& value, std::span<const double> expected,
    double tolerance=1.0e-9)
{
    if(!value.IsValid()||value.ValueCount()!=expected.size()) return false;
    for(std::size_t index=0;index<expected.size();++index)
        if(std::abs(value.Values()[index]-expected[index])>tolerance)
            return false;
    return true;
}

void TestExpressionLayoutAndRowAlgorithms()
{
    using Token=MathematicalExpressionToken;
    using Type=MathematicalExpressionTokenType;
    const auto verify=[](std::vector<Token> tokens){
        const auto layout=LayoutMathematicalExpression(tokens,12.0,30.0);
        Require(layout.valid&&layout.tokens.size()==tokens.size()&&
            layout.left==12.0&&layout.right>layout.left,
            "bounded mathematical expression layout");
        for(std::size_t index=1;index<layout.tokens.size();++index)
            Require(layout.tokens[index-1].right<=layout.tokens[index].left,
                "expression tokens advance from measured prior bounds");
    };
    for(const wchar_t* value:{L"0",L"1",L"-2",L"23",L"123.456",
        L"-123.456"})
        verify({{Type::Number,value},{Type::Operator,L"×"},
            {Type::Number,L"1"},{Type::Equals,L"="},
            {Type::Number,value}});
    verify({{Type::RowIdentifier,L"R2"},{Type::Arrow,L"←"},
        {Type::RowIdentifier,L"R2"},{Type::Operator,L"−"},
        {Type::Number,L"23"},{Type::RowIdentifier,L"R1"}});
    verify({{Type::RowIdentifier,L"R4"},{Type::Arrow,L"←"},
        {Type::Number,L"-123.456"},{Type::RowIdentifier,L"R4"}});

    const MatrixData base(2,2,{1,2,3,4});
    Require(MatrixNear(ApplyElementaryRowOperation(base,
            {ElementaryRowOperationType::Swap,0,1,1}).value,
            std::array<double,4>{3,4,1,2}),"row swap evaluator");
    Require(MatrixNear(ApplyElementaryRowOperation(base,
            {ElementaryRowOperationType::Scale,1,0,2}).value,
            std::array<double,4>{1,2,6,8})&&
        !ApplyElementaryRowOperation(base,
            {ElementaryRowOperationType::Scale,1,0,0}).IsValid(),
        "row scale evaluator and zero rejection");
    Require(MatrixNear(ApplyElementaryRowOperation(base,
            {ElementaryRowOperationType::Replace,1,0,-3}).value,
            std::array<double,4>{1,2,0,-2})&&
        !ApplyElementaryRowOperation(base,
            {ElementaryRowOperationType::Replace,1,0,0}).IsValid(),
        "row replacement evaluator and no-op rejection");

    const auto ref=RowEchelonForm(base);
    const auto rref=ReducedRowEchelonForm(base);
    Require(ref.IsValid()&&std::abs(ref.value.Values()[2])<1e-9,
        "REF evaluator produces echelon form");
    Require(rref.IsValid()&&MatrixNear(rref.value,
        std::array<double,4>{1,0,0,1}),"RREF evaluator");
    Require(MatrixNear(ReducedRowEchelonForm(
        MatrixData(2,2,{1,2,2,4})).value,
        std::array<double,4>{1,2,0,0}),"rank-deficient RREF");
    Require(RowEchelonForm(MatrixData(2,3,{1,2,3,2,4,6})).IsValid()&&
        ReducedRowEchelonForm(MatrixData(3,2,{1,2,2,4,3,6})).IsValid()&&
        ReducedRowEchelonForm(MatrixData(4,4,{1,0,0,0,0,1,0,0,
            0,0,1,0,0,0,0,1})).IsValid(),
        "row reduction supports rectangular and bounded 4x4 matrices");

    const auto inverse=InvertMatrix(base);
    Require(inverse.IsValid()&&MatrixNear(inverse.value,
        std::array<double,4>{-2,1,1.5,-0.5}),"2x2 inverse");
    Require(MatrixNear(InvertMatrix(MatrixData(1,1,{4})).value,
            std::array<double,1>{0.25})&&
        MatrixNear(InvertMatrix(MatrixData(2,2,{0,1,1,0})).value,
            std::array<double,4>{0,1,1,0})&&
        !InvertMatrix(MatrixData(2,2,{1,2,2,4})).IsValid()&&
        !InvertMatrix(MatrixData(2,3,{1,2,3,4,5,6})).IsValid()&&
        !InvertMatrix(MatrixData(2,2,{1,2,3,
            std::numeric_limits<double>::infinity()})).IsValid(),
        "1x1/pivot-swap inverse and singular/rectangular/nonfinite failure");
    const auto inverse3=InvertMatrix(MatrixData(3,3,
        {1,2,3,0,1,4,5,6,0}));
    Require(inverse3.IsValid()&&MultiplyMatrixMatrix(
        MatrixData(3,3,{1,2,3,0,1,4,5,6,0}),inverse3.value).IsValid(),
        "known 3x3 inverse");
    const MatrixData diagonal4(4,4,{2,0,0,0,0,3,0,0,
        0,0,4,0,0,0,0,5});
    const auto inverse4=InvertMatrix(diagonal4);
    Require(inverse4.IsValid()&&MatrixNear(inverse4.value,
        std::array<double,16>{0.5,0,0,0,0,1.0/3.0,0,0,
            0,0,0.25,0,0,0,0,0.2}),"known 4x4 inverse");
    Require(RowEchelonForm(MatrixData(2,2,{0,0,0,0})).IsValid()&&
        MatrixNear(ReducedRowEchelonForm(MatrixData(2,2,{1,0,0,1})).value,
            std::array<double,4>{1,0,0,1}),
        "zero REF and already-reduced identity remain valid");

    MatrixData augmentedReplay=inverse.trace.initialMatrix;
    for(const auto& step:inverse.trace.steps)
    {
        Require(step.before.Values()==augmentedReplay.Values(),
            "inverse augmented trace before-state");
        augmentedReplay=ApplyElementaryRowOperation(augmentedReplay,
            step.operation).value;
        Require(augmentedReplay.Values()==step.after.Values(),
            "inverse row operation applies identically to both halves");
    }
    Require(augmentedReplay.Values()==inverse.trace.finalMatrix.Values(),
        "inverse augmented replay reaches [I|A^-1]");

    const auto repeat=ReducedRowEchelonForm(base);
    Require(repeat.trace.steps.size()==rref.trace.steps.size()&&
        repeat.trace.finalMatrix.Values()==rref.trace.finalMatrix.Values(),
        "elimination trace is deterministic");
    MatrixData replay=rref.trace.initialMatrix;
    for(const auto& step:rref.trace.steps)
    {
        Require(step.before.Values()==replay.Values()&&
            ValidateElementaryRowOperation(step.before,step.operation),
            "trace step before-state and typed operation valid");
        replay=ApplyElementaryRowOperation(replay,step.operation).value;
        Require(replay.Values()==step.after.Values(),
            "trace replay reproduces recorded after-state");
    }
    Require(replay.Values()==rref.trace.finalMatrix.Values(),
        "trace replay reaches evaluator result");

    MatrixCalculationSequence sequence;
    for(const auto type:{MatrixCalculationOperationType::MatrixRowEchelonForm,
        MatrixCalculationOperationType::MatrixReducedRowEchelonForm,
        MatrixCalculationOperationType::MatrixInverse})
    {
        MatrixCalculationOperation operation;
        operation.type=type;
        operation.matrixMatrix.matrixA=base;
        Require(AddMatrixCalculationOperation(sequence,operation)!=0,
            "add row algorithm operation");
        const auto projection=BuildMatrixCalculationInspectorProjection(
            MathematicalAnimationMode::MatrixCalculationSequence,
            &sequence.operations.back());
        Require(projection.matrixASource&&projection.manualMatrixA&&
            !projection.manualMatrix&&!projection.manualScalar&&
            !projection.manualVector&&!projection.powerExponent&&
            !projection.swapOperands&&projection.duration&&projection.easing,
            "row algorithms expose only signature-driven Matrix A controls");
    }
    sequence.operations[1].matrixASource=
        CalculationOperandSource::PreviousResult;
    sequence.operations[2].matrixASource=
        CalculationOperandSource::PreviousResult;
    MatrixCalculationOperation multiplyAfterInverse;
    multiplyAfterInverse.type=
        MatrixCalculationOperationType::MatrixMatrixMultiply;
    multiplyAfterInverse.matrixASource=
        CalculationOperandSource::PreviousResult;
    multiplyAfterInverse.matrixMatrix.manualMatrixB=base;
    Require(AddMatrixCalculationOperation(sequence,multiplyAfterInverse)!=0,
        "add Matrix multiply after inverse");
    const auto resolved=ResolveMatrixCalculationSequence(sequence);
    Require(resolved.valid&&resolved.operations.size()==4&&
        resolved.finalResult&&resolved.finalResult->type==
            CalculationValueType::Matrix&&
        MatrixNear(resolved.finalResult->matrix,
            std::array<double,4>{1,2,3,4}),
        "REF/RREF/Inverse use typed Matrix PreviousResult chain");
    CalculationFormalTransport::TransportSet transport;
    MatrixCalculationSequence decoded;
    Require(CalculationFormalTransport::Encode(sequence,840,transport)&&
        CalculationFormalTransport::Decode(transport,decoded)&&
        decoded.operations.size()==4&&
        decoded.operations[0].type==
            MatrixCalculationOperationType::MatrixRowEchelonForm&&
        decoded.operations[2].type==
            MatrixCalculationOperationType::MatrixInverse,
        "canonical row algorithms round trip without generated trace payload");
    auto invalidTransport=transport;
    invalidTransport.chunks[0].operations[0].type=255;
    Require(!CalculationFormalTransport::Decode(invalidTransport,decoded),
        "Formal transport rejects invalid row algorithm enum");
    Require(CalculationFormalTransport::Decode(transport,decoded),
        "restore valid row algorithm Formal state");
    const auto previewFrame=EvaluateMatrixCalculationSequence(sequence,{0.4});
    const auto formalFrame=EvaluateMatrixCalculationSequence(decoded,{0.4});
    const auto previewGeometry=BuildMatrixCalculationGeometry(sequence,
        previewFrame);
    const auto formalGeometry=BuildMatrixCalculationGeometry(decoded,
        formalFrame);
    Require(previewGeometry.valid&&formalGeometry.valid&&
        SameRect(previewGeometry.bounds,formalGeometry.bounds)&&
        previewGeometry.elements.size()==formalGeometry.elements.size(),
        "row algorithm Preview and Formal share geometry authority");
    for(std::size_t index=0;index<previewGeometry.elements.size();++index)
        Require(previewGeometry.elements[index].text==
                formalGeometry.elements[index].text&&
            SameRect(previewGeometry.elements[index].bounds,
                formalGeometry.elements[index].bounds),
            "row algorithm Preview/Formal token parity");
    static_assert(sizeof(CalculationFormalTransport::Header)==48);
    static_assert(sizeof(CalculationFormalTransport::OperationRecord)==208);
    static_assert(sizeof(CalculationFormalTransport::Chunk)==856);
    static_assert(sizeof(CalculationFormalTransport::MatrixOperandRecord)==152);
    static_assert(sizeof(CalculationFormalTransport::MatrixOperandChunk)==632);
    static_assert(sizeof(CalculationFormalTransport::OperationParameterRecord)==16);
    static_assert(sizeof(CalculationFormalTransport::OperationParameterChunk)==88);
    static_assert(sizeof(CalculationFormalTransport::ScalarOperandRecord)==24);
    static_assert(sizeof(CalculationFormalTransport::ScalarOperandChunk)==120);
    std::optional<MathRectD> bounds;
    for(double progress:{0.0,0.75,0.25,1.0,0.5})
    {
        const auto frame=EvaluateMatrixCalculationSequence(sequence,{progress});
        const auto geometry=BuildMatrixCalculationGeometry(sequence,frame);
        Require(geometry.valid&&FiniteGeometry(geometry),
            "row algorithm geometry is finite at random seek");
        if(bounds) Require(SameRect(*bounds,geometry.bounds),
            "row algorithm stable viewport"); else bounds=geometry.bounds;
    }
    MatrixCalculationSequence rrefSequence;
    MatrixCalculationOperation rrefOperation;
    rrefOperation.type=
        MatrixCalculationOperationType::MatrixReducedRowEchelonForm;
    rrefOperation.matrixMatrix.matrixA=base;
    Require(AddMatrixCalculationOperation(rrefSequence,rrefOperation)!=0,
        "add RREF presentation operation");
    bool foundRowExpression=false;
    for(int tick=0;tick<=100&&!foundRowExpression;++tick)
    {
        const auto geometry=BuildMatrixCalculationGeometry(rrefSequence,
            EvaluateMatrixCalculationSequence(rrefSequence,
                {tick/100.0}));
        std::vector<const EvaluatedMathematicalElement*> tokens;
        for(const auto& element:geometry.elements)
            if((element.key.explicitRewriteIdentity&0xffff0000ull)==
                (CalculationGeometrySemanticId(
                    CalculationGeometryRole::RowOperation)&0xffff0000ull))
                tokens.push_back(&element);
        if(tokens.empty()) continue;
        foundRowExpression=true;
        for(std::size_t index=1;index<tokens.size();++index)
            Require(tokens[index-1]->bounds.right<=tokens[index]->bounds.left,
                "row-operation geometry uses ordered token bounds");
    }
    Require(foundRowExpression,"RREF presentation exposes row-operation notation");
    MatrixCalculationSequence inverseSequence;
    MatrixCalculationOperation inverseOperation;
    inverseOperation.type=MatrixCalculationOperationType::MatrixInverse;
    inverseOperation.matrixMatrix.matrixA=base;
    Require(AddMatrixCalculationOperation(inverseSequence,inverseOperation)!=0,
        "add inverse presentation operation");
    bool foundSeparator=false;
    for(int tick=0;tick<=100&&!foundSeparator;++tick)
        foundSeparator=CountGeometryRole(BuildMatrixCalculationGeometry(
            inverseSequence,EvaluateMatrixCalculationSequence(inverseSequence,
                {tick/100.0})),CalculationGeometryRole::AugmentedSeparator)==1;
    Require(foundSeparator,"inverse presentation exposes augmented separator");

    MatrixCalculationSequence scalarSequence;
    MatrixCalculationOperation scalar;
    scalar.type=MatrixCalculationOperationType::ScalarMatrixMultiply;
    scalar.manualScalar=23;
    scalar.matrixMatrix.matrixA=MatrixData(2,2,{1,0,0,1});
    Require(AddMatrixCalculationOperation(scalarSequence,scalar)!=0,
        "add multi-digit Scalar multiply regression");
    const auto scalarGeometry=BuildMatrixCalculationGeometry(scalarSequence,
        EvaluateMatrixCalculationSequence(scalarSequence,{0.2}));
    Require(CountGeometryRole(scalarGeometry,
            CalculationGeometryRole::ScalarOperand)==1&&
        CountGeometryRole(scalarGeometry,
            CalculationGeometryRole::InputValue)==0,
        "multi-digit Scalar operand has one presentation authority");
}
}

int main()
{
    TestWorkflowProjectionControlIdOwnership();
    TestOperationSignaturesAndTypedInputResolution();
    TestArithmetic();
    TestCompleteMatrixOperationFamily();
    TestMatrixMatrixArithmeticAndPlan();
    TestPlan();
    TestDependencyAndEditing();
    TestMatrixMatrixDependencies();
    TestEditorProjectionAndModeIsolation();
    TestTemporalAndGeometry();
    TestStructuredPresentation();
    TestStructuredMatrixPresentation();
    TestFormalTransport();
    TestScalarCalculationFoundation();
    TestExpressionLayoutAndRowAlgorithms();
    std::cout << "MatrixCalculationSequenceTests passed\n";
}
