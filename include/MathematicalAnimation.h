#pragma once

#include "MathPresentation.h"
#include "MatrixData.h"
#include "MatrixCalculationSequence.h"
#include "Workflow/TemporalEvaluationContext.h"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <optional>
#include <array>
#include <span>
#include <string>
#include <vector>

namespace Mathematics
{
enum class MathematicalAnimationMode : std::uint8_t
{
    None,
    FormulaConstruction,
    FormulaTransition,
    MatrixConstruction,
    LinearTransformation,
    MatrixTransformationSequence,
    MatrixCalculationSequence,
};

[[nodiscard]] constexpr bool IsValidMathematicalAnimationModeValue(
    int value) noexcept
{
    return value >= static_cast<int>(MathematicalAnimationMode::None) &&
        value <= static_cast<int>(
            MathematicalAnimationMode::MatrixCalculationSequence);
}

[[nodiscard]] constexpr std::optional<MathematicalAnimationMode>
MathematicalAnimationModeFromValue(int value) noexcept
{
    return IsValidMathematicalAnimationModeValue(value)
        ? std::optional{static_cast<MathematicalAnimationMode>(value)}
        : std::nullopt;
}

struct Matrix2x2
{
    double a = 1.0;
    double b = 0.0;
    double c = 0.0;
    double d = 1.0;
};

// Canonical authoring state for the advanced Custom Matrix path.  The
// transformation renderer never consumes these strings directly: they are
// parsed by the shared FunctionExpression engine and evaluated into Matrix2x2
// for the requested temporal context.
struct MatrixExpression2x2
{
    std::wstring a = L"1";
    std::wstring b = L"0";
    std::wstring c = L"0";
    std::wstring d = L"1";
};

struct Vector2
{
    double x = 0.0;
    double y = 0.0;
};

enum class MatrixTransformationSource : std::uint8_t
{
    Custom,
    Rotation,
    Scale,
    Shear,
    Reflection,
    ConnectedMatrix,
};

enum class MatrixShearAxis : std::uint8_t { X, Y };
enum class MatrixReflectionAxis : std::uint8_t { X, Y, Diagonal };
enum class LinearTransformShape : std::uint8_t { UnitSquare, Triangle };

enum class MatrixTransformObjectType : std::uint8_t
{
    BuiltInShape,
    Point,
    Vector,
    FunctionCurve,
    Image,
};

enum class VectorTransformationMode : std::uint8_t
{
    MatrixTransform,
    DirectTransition,
};

struct VectorTransitionConfiguration
{
    Vector2 source{1.0, 0.0};
    Vector2 target{0.0, 2.0};
};

// Canonical visibility authority for the three semantic scene layers.
// Reference geometry is fixed; basis and object geometry are transformed.
struct LinearTransformationViewConfiguration
{
    bool showReferenceAxes = true;
    bool showReferenceGrid = true;
    bool showBasisVectors = true;
    bool showBasisGrid = false;
    bool showObject = true;
    bool showSourceGhost = true;
};

// Canonical operand state.  The object supplies source-space geometry only;
// temporal matrix evaluation remains owned by the single/sequence evaluator.
struct MatrixTransformObjectConfiguration
{
    MatrixTransformObjectType type = MatrixTransformObjectType::BuiltInShape;
    Vector2 point{1.0, 1.0};
    Vector2 vector{2.0, 1.0};
    VectorTransformationMode vectorMode = VectorTransformationMode::MatrixTransform;
    VectorTransitionConfiguration vectorTransition;
    std::wstring functionExpression = L"x";
    double functionXMin = -4.0;
    double functionXMax = 4.0;
    std::wstring imagePath;
    Vector2 imageCenter{};
    double imageWidth = 2.0;
    double imageHeight = 2.0;
    double imageOpacity = 100.0;
};

struct TemporalMatrixTransformationConfiguration
{
    MatrixTransformationSource source = MatrixTransformationSource::Custom;
    Matrix2x2 customTarget{};
    double rotationDegrees = 90.0;
    double scaleX = 2.0;
    double scaleY = 0.5;
    MatrixShearAxis shearAxis = MatrixShearAxis::X;
    double shearFactor = 1.0;
    MatrixReflectionAxis reflectionAxis = MatrixReflectionAxis::X;
    LinearTransformationViewConfiguration view;
    LinearTransformShape shape = LinearTransformShape::UnitSquare;
    std::uint8_t gridExtent = 4;
    MatrixTransformObjectConfiguration object;
    bool customExpressionsEnabled = false;
    MatrixExpression2x2 customExpressions;
};

struct LinearTransformationPresentation
{
    LinearTransformationViewConfiguration view;
    LinearTransformShape shape = LinearTransformShape::UnitSquare;
    std::uint8_t gridExtent = 4;
};

struct MatrixTransformationOperator
{
    MatrixTransformationSource source = MatrixTransformationSource::Custom;
    Matrix2x2 customTarget{};
    double rotationDegrees = 90.0;
    double scaleX = 2.0;
    double scaleY = 0.5;
    MatrixShearAxis shearAxis = MatrixShearAxis::X;
    double shearFactor = 1.0;
    MatrixReflectionAxis reflectionAxis = MatrixReflectionAxis::X;
    bool customExpressionsEnabled = false;
    MatrixExpression2x2 customExpressions;
};

using MatrixTransformationStepId = std::uint64_t;
inline constexpr std::size_t kMaximumMatrixTransformationSteps = 16;

struct MatrixTransformationStep
{
    MatrixTransformationStepId id = 0;
    bool enabled = true;
    MatrixTransformationOperator operation;
    double durationSeconds = 1.0;
    std::int32_t easing = 0;
};

struct MatrixTransformationSequence
{
    MatrixTransformationStepId nextStepId = 1;
    std::vector<MatrixTransformationStep> steps;
    LinearTransformationPresentation presentation;
    MatrixTransformObjectConfiguration object;
};

struct EvaluatedLinearTransformFrame
{
    bool valid = false;
    Matrix2x2 matrix{};
    Matrix2x2 targetMatrix{};
    Vector2 basisX{};
    Vector2 basisY{};
    double progress = 0.0;
    double stableBound = 0.0;
};

struct EvaluatedMatrixSequenceFrame
{
    bool valid = false;
    bool hasActiveStep = false;
    MatrixTransformationStepId activeStepId = 0;
    std::size_t activeStepIndex = 0;
    double linearProgress = 0.0;
    double localProgress = 0.0;
    double totalDuration = 0.0;
    Matrix2x2 completedCumulative{};
    Matrix2x2 activeLocal{};
    Matrix2x2 currentCumulative{};
    Matrix2x2 finalCumulative{};
    double stableBound = 0.0;
};

struct EvaluatedMathematicalGeometry;

[[nodiscard]] Matrix2x2 Identity2x2() noexcept;
[[nodiscard]] bool ValidateMatrixExpression2x2(
    const MatrixExpression2x2& expressions) noexcept;
[[nodiscard]] std::optional<Matrix2x2> EvaluateMatrixExpression2x2(
    const MatrixExpression2x2& expressions, double normalizedTime) noexcept;
[[nodiscard]] Matrix2x2 MultiplyMatrix2x2(
    Matrix2x2 left, Matrix2x2 right) noexcept;
[[nodiscard]] inline bool IsFinite(Matrix2x2 value) noexcept
{
    return std::isfinite(value.a) && std::isfinite(value.b) &&
        std::isfinite(value.c) && std::isfinite(value.d);
}
[[nodiscard]] Vector2 TransformVector(Matrix2x2 matrix, Vector2 value) noexcept;
[[nodiscard]] std::optional<Matrix2x2> ResolveTargetMatrix(
    const TemporalMatrixTransformationConfiguration& configuration,
    const MatrixData* connectedMatrix = nullptr) noexcept;
[[nodiscard]] MatrixTransformationOperator MakeMatrixTransformationOperator(
    const TemporalMatrixTransformationConfiguration& configuration) noexcept;
[[nodiscard]] LinearTransformationPresentation MakeLinearTransformationPresentation(
    const TemporalMatrixTransformationConfiguration& configuration) noexcept;
[[nodiscard]] std::optional<Matrix2x2> ResolveTargetMatrix(
    const MatrixTransformationOperator& operation,
    const MatrixData* connectedMatrix = nullptr) noexcept;
[[nodiscard]] EvaluatedLinearTransformFrame EvaluateSingleMatrixTransformation(
    const MatrixTransformationOperator& operation,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept;
[[nodiscard]] EvaluatedLinearTransformFrame EvaluateTemporalMatrixTransformation(
    const TemporalMatrixTransformationConfiguration& configuration,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept;
[[nodiscard]] EvaluatedMathematicalGeometry BuildLinearTransformGeometry(
    const TemporalMatrixTransformationConfiguration& configuration,
    const EvaluatedLinearTransformFrame& frame) noexcept;
[[nodiscard]] bool ValidateMatrixTransformationSequence(
    const MatrixTransformationSequence& sequence) noexcept;
[[nodiscard]] EvaluatedMatrixSequenceFrame EvaluateMatrixTransformationSequence(
    const MatrixTransformationSequence& sequence,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept;
[[nodiscard]] EvaluatedMathematicalGeometry BuildMatrixTransformationSequenceGeometry(
    const MatrixTransformationSequence& sequence,
    const EvaluatedMatrixSequenceFrame& frame) noexcept;
[[nodiscard]] MatrixTransformationSequence MakeSingleTransformationSequence(
    const TemporalMatrixTransformationConfiguration& configuration,
    double durationSeconds, std::int32_t easing);
[[nodiscard]] MatrixTransformationStepId AddMatrixTransformationStep(
    MatrixTransformationSequence& sequence,
    MatrixTransformationStep step = {});
[[nodiscard]] MatrixTransformationStepId DuplicateMatrixTransformationStep(
    MatrixTransformationSequence& sequence, MatrixTransformationStepId id);
[[nodiscard]] bool RemoveMatrixTransformationStep(
    MatrixTransformationSequence& sequence, MatrixTransformationStepId id);
[[nodiscard]] bool MoveMatrixTransformationStep(
    MatrixTransformationSequence& sequence, MatrixTransformationStepId id,
    int offset);
[[nodiscard]] bool ToggleMatrixTransformationStepEnabled(
    MatrixTransformationSequence& sequence,
    MatrixTransformationStepId id) noexcept;
[[nodiscard]] bool ValidateMatrixTransformObject(
    const MatrixTransformObjectConfiguration& object) noexcept;

inline constexpr std::size_t kMaximumMathElements = 256;
inline constexpr std::size_t kMaximumConstructionActions = 512;
inline constexpr std::size_t kMaximumMatrixRows = 16;
inline constexpr std::size_t kMaximumMatrixColumns = 16;
inline constexpr std::size_t kMaximumMatrixCells = 256;
// Shared normalized text metrics used by layout and backend adapters.  The
// line box deliberately includes a descent allowance below the baseline.
inline constexpr double kMathematicalTextAscentEm = 0.92;
inline constexpr double kMathematicalTextDescentEm = 0.28;
inline constexpr double kMathematicalTextLineBoxEm =
    kMathematicalTextAscentEm + kMathematicalTextDescentEm;

struct MathSemanticKey
{
    std::uint64_t relationIdentity = 0;
    std::uint64_t branchIdentity = 0;
    MathPresentationKind kind = MathPresentationKind::Sequence;
    std::wstring symbol;
    std::vector<std::uint16_t> structuralPath;
    std::uint16_t occurrence = 0;
    std::uint64_t explicitRewriteIdentity = 0;

    [[nodiscard]] std::uint64_t StableId() const noexcept;
    bool operator==(const MathSemanticKey&) const = default;
};

struct MathRectD
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
    [[nodiscard]] double Width() const noexcept { return right - left; }
    [[nodiscard]] double Height() const noexcept { return bottom - top; }
};

enum class MathDrawableKind : std::uint8_t
{
    Group,
    Text,
    VectorPath,
};

struct MathLayoutElement
{
    MathSemanticKey key;
    MathDrawableKind drawable = MathDrawableKind::Group;
    std::optional<std::size_t> parent;
    MathRectD bounds;
    double baseline = 0.0;
    std::wstring text;
    std::vector<std::pair<double, double>> path;
    std::vector<std::size_t> children;
};

struct MathLayoutResult
{
    bool valid = false;
    MathRectD bounds;
    std::vector<MathLayoutElement> elements;

    [[nodiscard]] const MathLayoutElement* Find(std::uint64_t stableId) const noexcept;
};

struct MathLayoutOptions
{
    double fontSize = 32.0;
    double horizontalGap = 8.0;
    double verticalGap = 7.0;
    std::uint64_t relationIdentity = 1;
    std::uint64_t branchIdentity = 0;
};

[[nodiscard]] MathLayoutResult BuildMathLayout(
    const MathPresentationTree& presentation,
    const MathLayoutOptions& options = {});

struct MathematicalGeometryElement
{
    MathSemanticKey key;
    MathDrawableKind drawable = MathDrawableKind::Group;
    MathRectD finalBounds;
    double baseline = 0.0;
    std::wstring text;
    std::vector<std::pair<double, double>> path;
    std::vector<std::uint64_t> descendants;
};

struct MathematicalGeometry
{
    bool valid = false;
    MathRectD bounds;
    std::vector<MathematicalGeometryElement> elements;

    [[nodiscard]] const MathematicalGeometryElement* Find(
        std::uint64_t stableId) const noexcept;
};

[[nodiscard]] MathematicalGeometry BuildMathematicalGeometry(
    const MathLayoutResult& layout);

enum class MathConstructionNodeKind : std::uint8_t
{
    Sequence,
    Parallel,
    Offset,
    Action,
};

enum class MathConstructionActionKind : std::uint8_t
{
    Reveal,
    VectorPathDraw,
    Move,
    Fade,
    Appear,
    Disappear,
    Settle,
    Highlight,
};

struct MathConstructionAction
{
    MathConstructionActionKind kind = MathConstructionActionKind::Reveal;
    std::vector<std::uint64_t> targets;
    double duration = 0.25;
    double fromX = 0.0;
    double fromY = 0.0;
    double toX = 0.0;
    double toY = 0.0;
};

struct ConstructionPlanNode
{
    MathConstructionNodeKind kind = MathConstructionNodeKind::Sequence;
    double delayOrOffset = 0.0;
    std::optional<MathConstructionAction> action;
    std::vector<ConstructionPlanNode> children;
};

struct ScheduledConstructionAction
{
    MathConstructionAction action;
    double start = 0.0;
    double end = 0.0;
};

struct ConstructionPlan
{
    bool valid = false;
    ConstructionPlanNode root;
    std::vector<ScheduledConstructionAction> schedule;
    double duration = 0.0;
};

enum class FormulaConstructionStyle : std::uint8_t
{
    Semantic,
    ElementReveal,
    Fade,
};

struct FormulaConstructionSettings
{
    FormulaConstructionStyle style = FormulaConstructionStyle::Semantic;
    double actionDuration = 0.25;
    double stepDelay = 0.05;
};

[[nodiscard]] ConstructionPlan BuildFormulaConstructionPlan(
    const MathPresentationTree& presentation,
    const MathematicalGeometry& geometry,
    const FormulaConstructionSettings& settings = {});

struct EvaluatedMathematicalElement
{
    MathSemanticKey key;
    MathDrawableKind drawable = MathDrawableKind::Group;
    MathRectD bounds;
    double baseline = 0.0;
    std::wstring text;
    std::vector<std::pair<double, double>> path;
    double opacity = 0.0;
    double revealFraction = 0.0;
    double scale = 1.0;
    bool highlighted = false;
    enum class SceneLayer : std::uint8_t
    {
        Generic,
        Reference,
        Basis,
        Object,
        SourceGhost,
    } sceneLayer = SceneLayer::Generic;
};

struct EvaluatedMathematicalImage
{
    std::wstring resourcePath;
    // TL, TR, BR, BL in the same logical coordinate system as vector paths.
    std::array<std::pair<double, double>, 4> quad{};
    double opacity = 1.0;
    EvaluatedMathematicalElement::SceneLayer sceneLayer =
        EvaluatedMathematicalElement::SceneLayer::Generic;
};

struct EvaluatedMathematicalGeometry
{
    bool valid = false;
    MathRectD bounds;
    std::vector<EvaluatedMathematicalImage> images;
    std::vector<EvaluatedMathematicalElement> elements;
};

[[nodiscard]] EvaluatedMathematicalGeometry EvaluateConstruction(
    const MathematicalGeometry& geometry, const ConstructionPlan& plan,
    Workflow::TemporalEvaluationContext context) noexcept;

enum class MathCorrespondenceKind : std::uint8_t
{
    Preserve,
    Move,
    Replace,
    Duplicate,
    Split,
    Merge,
    Reorder,
    Appear,
    Disappear,
};

struct MathRewriteHint
{
    std::uint64_t rewriteIdentity = 0;
    std::vector<std::uint64_t> sourceIds;
    std::vector<std::uint64_t> targetIds;
};

struct MathCorrespondenceEdge
{
    MathCorrespondenceKind kind = MathCorrespondenceKind::Preserve;
    std::optional<std::uint64_t> sourceId;
    std::optional<std::uint64_t> targetId;
    bool operator==(const MathCorrespondenceEdge&) const = default;
};

struct MathematicalCorrespondence
{
    bool valid = false;
    std::vector<MathCorrespondenceEdge> edges;
};

[[nodiscard]] MathematicalCorrespondence BuildMathematicalCorrespondence(
    const MathematicalGeometry& source, const MathematicalGeometry& target,
    std::span<const MathRewriteHint> hints = {});

struct MathematicalMotionAction
{
    MathCorrespondenceEdge correspondence;
    double start = 0.0;
    double end = 1.0;
};

struct MathematicalMotionPlan
{
    bool valid = false;
    std::vector<MathematicalMotionAction> actions;
};

[[nodiscard]] MathematicalMotionPlan BuildMathematicalMotionPlan(
    const MathematicalCorrespondence& correspondence);
[[nodiscard]] EvaluatedMathematicalGeometry EvaluateMathematicalMotion(
    const MathematicalGeometry& source, const MathematicalGeometry& target,
    const MathematicalMotionPlan& plan,
    Workflow::TemporalEvaluationContext context) noexcept;

struct MatrixPresentationCell
{
    std::size_t row = 0;
    std::size_t column = 0;
    std::uint64_t semanticId = 0;
    MathPresentationTree presentation;
};

struct MatrixPresentation
{
    bool valid = false;
    std::uint64_t semanticIdentity = 1;
    std::size_t rows = 0;
    std::size_t columns = 0;
    std::vector<MatrixPresentationCell> cells;
};

[[nodiscard]] MatrixPresentation BuildMatrixPresentation(
    const MatrixData& matrix, std::uint64_t semanticIdentity = 1);
[[nodiscard]] MatrixPresentation BuildMatrixPresentation(
    std::size_t rows, std::size_t columns,
    std::span<const MathPresentationTree> cells,
    std::uint64_t semanticIdentity = 1);
[[nodiscard]] MathematicalGeometry BuildMatrixGeometry(
    const MatrixPresentation& presentation,
    const MathLayoutOptions& options = {});

enum class MatrixCellOrder : std::uint8_t { RowMajor, ColumnMajor };

struct MathematicalAnimationConfiguration
{
    MathematicalAnimationMode mode = MathematicalAnimationMode::None;
    FormulaConstructionStyle constructionStyle = FormulaConstructionStyle::Semantic;
    double durationSeconds = 3.0;
    double formulaStepDelay = 0.05;
    double matrixCellStepDelay = 0.05;
    double frameElementOffset = 0.0;
    MatrixCellOrder cellOrder = MatrixCellOrder::RowMajor;
    std::int32_t easing = 0;
    TemporalMatrixTransformationConfiguration linearTransformation;
    MatrixTransformationSequence matrixTransformationSequence;
    MatrixCalculationSequence matrixCalculationSequence;
};

struct MatrixConstructionSettings
{
    double actionDuration = 0.25;
    double cellStepDelay = 0.05;
    double frameElementOffset = 0.0;
    MatrixCellOrder cellOrder = MatrixCellOrder::RowMajor;
    FormulaConstructionSettings cellFormula;
};

[[nodiscard]] ConstructionPlan BuildMatrixConstructionPlan(
    const MatrixPresentation& presentation,
    const MathematicalGeometry& geometry,
    const MatrixConstructionSettings& settings = {});

// Shared production evaluator. Preview and Formal adapters provide only
// canonical inputs plus the single TemporalEvaluationContext; all semantic
// plan construction and easing are resolved here.
[[nodiscard]] EvaluatedMathematicalGeometry EvaluateMathematicalAnimation(
    const MathematicalAnimationConfiguration& configuration,
    const MathPresentationTree* formulaA,
    const MathPresentationTree* formulaB,
    const MatrixData* matrix,
    Workflow::TemporalEvaluationContext context);
}
