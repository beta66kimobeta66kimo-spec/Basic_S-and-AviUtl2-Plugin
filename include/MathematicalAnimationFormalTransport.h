#pragma once

#include "MathematicalAnimation.h"

#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Mathematics::FormalTransport
{
inline constexpr std::uint32_t kHeaderMagic = 0x48414d42u;
inline constexpr std::uint32_t kMatrixMagic = 0x4d414d42u;
inline constexpr std::uint32_t kVersion = 2;
inline constexpr std::uint32_t kCommit = 0x54414d42u;
inline constexpr std::uint32_t kSequenceHeaderMagic = 0x53414d42u;
inline constexpr std::uint32_t kSequenceChunkMagic = 0x43414d42u;
inline constexpr std::uint32_t kSequenceVersion = 3;
inline constexpr std::uint32_t kObjectMagic = 0x4f414d42u;
inline constexpr std::uint32_t kObjectVersion = 1;
inline constexpr std::uint32_t kExpressionMagic = 0x45414d42u;
inline constexpr std::uint32_t kExpressionVersion = 1;
inline constexpr std::uint32_t kSequenceExpressionMagic = 0x58414d42u;
inline constexpr std::uint32_t kSequenceExpressionVersion = 1;
inline constexpr std::uint32_t kSemanticMagic = 0x56414d42u;
inline constexpr std::uint32_t kSemanticVersion = 1;
inline constexpr std::size_t kSequenceChunkCount = 2;
inline constexpr std::size_t kStepsPerSequenceChunk = 8;
inline constexpr std::size_t kSequenceExpressionChunkCount = 4;
inline constexpr std::size_t kStepsPerSequenceExpressionChunk = 4;
inline constexpr std::size_t kMatrixExpressionCharacters = 112;
inline constexpr std::size_t kSequenceMatrixExpressionCharacters = 26;
inline constexpr std::size_t kFormulaCharacters = 192;
inline constexpr std::size_t kMatrixValues = 64;
inline constexpr const wchar_t* kHeaderItemName = L"Workflow Math Animation Header";
inline constexpr const wchar_t* kMatrixItemName = L"Workflow Math Animation Matrix";
inline constexpr const wchar_t* kObjectItemName =
    L"Workflow Matrix Transform Object";
inline constexpr const wchar_t* kExpressionItemName =
    L"Workflow Matrix Expressions";
inline constexpr const wchar_t* kSemanticItemName =
    L"Workflow Linear Transform View";
inline constexpr const wchar_t* kSequenceHeaderItemName =
    L"Workflow Matrix Sequence Header";
inline constexpr std::array<const wchar_t*, kSequenceChunkCount>
    kSequenceChunkItemNames{L"Workflow Matrix Sequence Steps 1",
        L"Workflow Matrix Sequence Steps 2"};
inline constexpr std::array<const wchar_t*, kSequenceExpressionChunkCount>
    kSequenceExpressionChunkItemNames{
        L"Workflow Matrix Sequence Expressions 1",
        L"Workflow Matrix Sequence Expressions 2",
        L"Workflow Matrix Sequence Expressions 3",
        L"Workflow Matrix Sequence Expressions 4"};

struct Header
{
    std::uint32_t magic = kHeaderMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, commit = 0;
    std::int32_t mode = 0, constructionStyle = 0, easing = 0, cellOrder = 0;
    double duration = 3.0, formulaStepDelay = 0.05;
    double matrixCellStepDelay = 0.05, frameElementOffset = 0.0;
    std::int32_t transformSource = 0, shearAxis = 0, reflectionAxis = 0,
        transformShape = 0;
    double matrixA = 1.0, matrixB = 0.0, matrixC = 0.0, matrixD = 1.0;
    double rotationDegrees = 90.0, scaleX = 2.0, scaleY = 0.5,
        shearFactor = 1.0;
    std::uint32_t transformFlags = 0;
    std::uint32_t gridExtent = 4;
    std::uint32_t formulaALength = 0, formulaBLength = 0;
    std::array<wchar_t, kFormulaCharacters> formulaA{};
    std::array<wchar_t, kFormulaCharacters> formulaB{};
};

struct Matrix
{
    std::uint32_t magic = kMatrixMagic, version = kVersion;
    std::uint64_t generation = 0;
    std::uint32_t rows = 0, columns = 0, valueCount = 0;
    std::array<double, kMatrixValues> values{};
};

struct TransformObject
{
    std::uint32_t magic = kObjectMagic, version = kObjectVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, type = 0;
    double valueX = 0.0, valueY = 0.0;
    double functionXMin = -4.0, functionXMax = 4.0;
    double imageCenterX = 0.0, imageCenterY = 0.0;
    double imageWidth = 2.0, imageHeight = 2.0, imageOpacity = 100.0;
    std::uint32_t expressionLength = 0, pathLength = 0;
    std::array<wchar_t, 128> expression{};
    std::array<wchar_t, 320> path{};
};

struct MatrixExpressions
{
    std::uint32_t magic = kExpressionMagic, version = kExpressionVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0;
    std::array<std::uint32_t, 4> lengths{};
    std::array<std::array<wchar_t, kMatrixExpressionCharacters>, 4> values{};
};

// Append-only descriptor.  Keeping it separate preserves the already-full
// TransformObject descriptor and allows legacy records to decode explicitly.
struct LinearTransformationSemanticState
{
    std::uint32_t magic = kSemanticMagic, version = kSemanticVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, viewFlags = 0, vectorMode = 0;
    double sourceX = 1.0, sourceY = 0.0;
    double targetX = 0.0, targetY = 2.0;
};

struct TransportSet
{
    Header header{};
    Matrix matrix{};
    TransformObject object{};
    MatrixExpressions expressions{};
    LinearTransformationSemanticState semantic{};
};
struct SequenceHeader
{
    std::uint32_t magic = kSequenceHeaderMagic, version = kSequenceVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, commit = 0, stepCount = 0,
        chunkCount = 0, presentationFlags = 0, shape = 0, gridExtent = 4;
    std::uint64_t nextStepId = 1;
};

struct SequenceStepRecord
{
    std::uint64_t id = 0;
    std::uint32_t enabled = 0, source = 0, easing = 0,
        shearAxis = 0, reflectionAxis = 0;
    double duration = 1.0;
    double matrixA = 1.0, matrixB = 0.0, matrixC = 0.0, matrixD = 1.0;
    double rotationDegrees = 90.0, scaleX = 2.0, scaleY = 0.5,
        shearFactor = 1.0;
};

struct SequenceStepChunk
{
    std::uint32_t magic = kSequenceChunkMagic, version = kSequenceVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0, stepCount = 0;
    std::array<SequenceStepRecord, kStepsPerSequenceChunk> steps{};
};

struct SequenceExpressionRecord
{
    std::uint64_t id = 0;
    std::uint32_t enabled = 0;
    std::array<std::uint32_t, 4> lengths{};
    std::array<std::array<wchar_t, kSequenceMatrixExpressionCharacters>, 4>
        values{};
};

struct SequenceExpressionChunk
{
    std::uint32_t magic = kSequenceExpressionMagic,
        version = kSequenceExpressionVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0, chunkIndex = 0, stepCount = 0;
    std::array<SequenceExpressionRecord,
        kStepsPerSequenceExpressionChunk> steps{};
};

struct SequenceTransportSet
{
    SequenceHeader header{};
    std::array<SequenceStepChunk, kSequenceChunkCount> chunks{};
    std::array<SequenceExpressionChunk, kSequenceExpressionChunkCount>
        expressionChunks{};
    Matrix matrix{};
    TransformObject object{};
    LinearTransformationSemanticState semantic{};
};
struct Decoded
{
    bool available = false;
    MathematicalAnimationConfiguration configuration;
    std::wstring formulaA, formulaB;
    MatrixData matrix;
};

// The single and sequence transports share Host items for Matrix, Object and
// PR #78 semantic state. Both writers run in one Apply transaction, so the
// inactive transport must mirror those shared payloads instead of overwriting
// the active transport with an unavailable/default descriptor.
inline void MirrorSingleSharedPayloadToSequence(const TransportSet& single,
    SequenceTransportSet& sequence) noexcept
{
    sequence.matrix = single.matrix;
    sequence.object = single.object;
    sequence.semantic = single.semantic;
}

inline void MirrorSequenceSharedPayloadToSingle(
    const SequenceTransportSet& sequence, TransportSet& single) noexcept
{
    single.matrix = sequence.matrix;
    single.object = sequence.object;
    single.semantic = sequence.semantic;
}

static_assert(std::is_trivially_copyable_v<Header> && sizeof(Header) <= 1024);
static_assert(std::is_trivially_copyable_v<Matrix> && sizeof(Matrix) <= 1024);
static_assert(std::is_trivially_copyable_v<TransformObject> &&
    sizeof(TransformObject) <= 1024);
static_assert(std::is_trivially_copyable_v<MatrixExpressions> &&
    sizeof(MatrixExpressions) <= 1024);
static_assert(std::is_trivially_copyable_v<SequenceHeader> &&
    sizeof(SequenceHeader) <= 1024);
static_assert(std::is_trivially_copyable_v<SequenceStepChunk> &&
    sizeof(SequenceStepChunk) <= 1024);
static_assert(std::is_trivially_copyable_v<SequenceExpressionChunk> &&
    sizeof(SequenceExpressionChunk) <= 1024);
static_assert(std::is_trivially_copyable_v<LinearTransformationSemanticState> &&
    sizeof(LinearTransformationSemanticState) <= 1024);

[[nodiscard]] inline std::uint32_t EncodeViewFlags(
    const LinearTransformationViewConfiguration& view) noexcept
{
    return (view.showBasisGrid ? 1u : 0u) |
        (view.showReferenceGrid ? 2u : 0u) |
        (view.showReferenceAxes ? 4u : 0u) |
        (view.showBasisVectors ? 8u : 0u) |
        (view.showObject ? 16u : 0u) |
        (view.showSourceGhost ? 32u : 0u);
}

[[nodiscard]] inline LinearTransformationViewConfiguration DecodeViewFlags(
    std::uint32_t flags) noexcept
{
    LinearTransformationViewConfiguration result;
    result.showBasisGrid = (flags & 1u) != 0;
    result.showReferenceGrid = (flags & 2u) != 0;
    result.showReferenceAxes = (flags & 4u) != 0;
    result.showBasisVectors = (flags & 8u) != 0;
    result.showObject = (flags & 16u) != 0;
    result.showSourceGhost = (flags & 32u) != 0;
    return result;
}

[[nodiscard]] inline bool EncodeSemantic(
    const LinearTransformationViewConfiguration& view,
    const MatrixTransformObjectConfiguration& object,
    std::uint64_t generation, LinearTransformationSemanticState& result)
{
    if (!ValidateMatrixTransformObject(object)) return false;
    result = {};
    result.generation = generation;
    result.viewFlags = EncodeViewFlags(view);
    result.vectorMode = static_cast<std::uint32_t>(object.vectorMode);
    result.sourceX = object.vectorTransition.source.x;
    result.sourceY = object.vectorTransition.source.y;
    result.targetX = object.vectorTransition.target.x;
    result.targetY = object.vectorTransition.target.y;
    result.valid = 1;
    return true;
}

[[nodiscard]] inline bool DecodeSemantic(
    const LinearTransformationSemanticState& source,
    std::uint64_t generation, std::uint32_t legacyFlags,
    LinearTransformationViewConfiguration& view,
    MatrixTransformObjectConfiguration& object)
{
    if (!source.valid)
    {
        view = DecodeViewFlags(legacyFlags);
        object.vectorMode = VectorTransformationMode::MatrixTransform;
        object.vectorTransition.source = object.vector;
        return true;
    }
    if (source.magic != kSemanticMagic || source.version != kSemanticVersion ||
        source.generation != generation || (source.viewFlags & ~63u) != 0 ||
        source.vectorMode > static_cast<std::uint32_t>(
            VectorTransformationMode::DirectTransition) ||
        !std::isfinite(source.sourceX) || !std::isfinite(source.sourceY) ||
        !std::isfinite(source.targetX) || !std::isfinite(source.targetY))
        return false;
    view = DecodeViewFlags(source.viewFlags);
    object.vectorMode = static_cast<VectorTransformationMode>(source.vectorMode);
    object.vectorTransition.source = {source.sourceX, source.sourceY};
    object.vectorTransition.target = {source.targetX, source.targetY};
    return ValidateMatrixTransformObject(object);
}

[[nodiscard]] inline TransportSet Unavailable(std::uint64_t generation)
{
    TransportSet result; result.header.generation = generation;
    result.matrix.generation = generation; result.object.generation = generation;
    result.expressions.generation = generation;
    result.semantic.generation = generation;
    return result;
}

[[nodiscard]] inline bool EncodeObject(
    const MatrixTransformObjectConfiguration& source,
    std::uint64_t generation, TransformObject& result)
{
    if (!ValidateMatrixTransformObject(source) ||
        source.functionExpression.size() >= result.expression.size() ||
        source.imagePath.size() >= result.path.size()) return false;
    result = {};
    result.generation = generation;
    result.type = static_cast<std::uint32_t>(source.type);
    const Vector2 value = source.type == MatrixTransformObjectType::Point
        ? source.point : source.vector;
    result.valueX = value.x; result.valueY = value.y;
    result.functionXMin = source.functionXMin;
    result.functionXMax = source.functionXMax;
    result.imageCenterX = source.imageCenter.x;
    result.imageCenterY = source.imageCenter.y;
    result.imageWidth = source.imageWidth;
    result.imageHeight = source.imageHeight;
    result.imageOpacity = source.imageOpacity;
    result.expressionLength = static_cast<std::uint32_t>(
        source.functionExpression.size());
    result.pathLength = static_cast<std::uint32_t>(source.imagePath.size());
    std::copy(source.functionExpression.begin(),source.functionExpression.end(),
        result.expression.begin());
    std::copy(source.imagePath.begin(),source.imagePath.end(),result.path.begin());
    result.valid = 1;
    return true;
}

[[nodiscard]] inline bool DecodeObject(const TransformObject& source,
    std::uint64_t generation, MatrixTransformObjectConfiguration& result)
{
    // Absent object data is the backward-compatible legacy BuiltInShape.
    if (!source.valid) { result = {}; return true; }
    if (source.magic != kObjectMagic || source.version != kObjectVersion ||
        source.generation != generation ||
        source.type > static_cast<std::uint32_t>(MatrixTransformObjectType::Image) ||
        source.expressionLength >= source.expression.size() ||
        source.pathLength >= source.path.size()) return false;
    result = {};
    result.type = static_cast<MatrixTransformObjectType>(source.type);
    result.point = {source.valueX,source.valueY};
    result.vector = {source.valueX,source.valueY};
    result.functionXMin=source.functionXMin;
    result.functionXMax=source.functionXMax;
    result.imageCenter={source.imageCenterX,source.imageCenterY};
    result.imageWidth=source.imageWidth; result.imageHeight=source.imageHeight;
    result.imageOpacity=source.imageOpacity;
    result.functionExpression.assign(source.expression.data(),
        source.expressionLength);
    result.imagePath.assign(source.path.data(),source.pathLength);
    return ValidateMatrixTransformObject(result);
}

template<std::size_t Capacity>
[[nodiscard]] inline bool CopyMatrixExpressions(
    const MatrixExpression2x2& source,
    std::array<std::uint32_t, 4>& lengths,
    std::array<std::array<wchar_t, Capacity>, 4>& values)
{
    const std::wstring* entries[]{&source.a, &source.b, &source.c, &source.d};
    if (!ValidateMatrixExpression2x2(source)) return false;
    for (std::size_t index = 0; index < 4; ++index)
    {
        if (entries[index]->size() >= Capacity) return false;
        lengths[index] = static_cast<std::uint32_t>(entries[index]->size());
        std::copy(entries[index]->begin(), entries[index]->end(),
            values[index].begin());
    }
    return true;
}

template<std::size_t Capacity>
[[nodiscard]] inline bool ReadMatrixExpressions(
    const std::array<std::uint32_t, 4>& lengths,
    const std::array<std::array<wchar_t, Capacity>, 4>& values,
    MatrixExpression2x2& result)
{
    std::wstring* entries[]{&result.a, &result.b, &result.c, &result.d};
    for (std::size_t index = 0; index < 4; ++index)
    {
        if (lengths[index] >= Capacity) return false;
        entries[index]->assign(values[index].data(), lengths[index]);
    }
    return ValidateMatrixExpression2x2(result);
}

[[nodiscard]] inline bool EncodeExpressions(
    const TemporalMatrixTransformationConfiguration& configuration,
    std::uint64_t generation, MatrixExpressions& result)
{
    result = {};
    result.generation = generation;
    if (!configuration.customExpressionsEnabled) return true;
    if (!CopyMatrixExpressions(configuration.customExpressions,
            result.lengths, result.values)) return false;
    result.valid = 1;
    return true;
}

[[nodiscard]] inline bool DecodeExpressions(const MatrixExpressions& source,
    std::uint64_t generation,
    TemporalMatrixTransformationConfiguration& configuration)
{
    // Missing data is the legacy numeric Custom Matrix representation.
    if (!source.valid)
    {
        configuration.customExpressionsEnabled = false;
        return true;
    }
    if (source.magic != kExpressionMagic ||
        source.version != kExpressionVersion ||
        source.generation != generation ||
        !ReadMatrixExpressions(source.lengths, source.values,
            configuration.customExpressions)) return false;
    configuration.customExpressionsEnabled = true;
    return true;
}

[[nodiscard]] inline bool Encode(const MathematicalAnimationConfiguration& config,
    std::wstring_view formulaA, std::wstring_view formulaB,
    const MatrixData* matrix, std::uint64_t generation, TransportSet& result)
{
    if (config.mode < MathematicalAnimationMode::FormulaConstruction ||
        config.mode > MathematicalAnimationMode::LinearTransformation ||
        config.constructionStyle < FormulaConstructionStyle::Semantic ||
        config.constructionStyle > FormulaConstructionStyle::Fade ||
        config.cellOrder < MatrixCellOrder::RowMajor ||
        config.cellOrder > MatrixCellOrder::ColumnMajor ||
        config.easing < 0 || config.easing > 3 ||
        !std::isfinite(config.durationSeconds) ||
        config.durationSeconds < 0.1 || config.durationSeconds > 3600.0 ||
        !std::isfinite(config.formulaStepDelay) ||
        config.formulaStepDelay < 0.0 ||
        !std::isfinite(config.matrixCellStepDelay) ||
        config.matrixCellStepDelay < 0.0 ||
        !std::isfinite(config.frameElementOffset) ||
        config.linearTransformation.source < MatrixTransformationSource::Custom ||
        config.linearTransformation.source > MatrixTransformationSource::ConnectedMatrix ||
        config.linearTransformation.shearAxis < MatrixShearAxis::X ||
        config.linearTransformation.shearAxis > MatrixShearAxis::Y ||
        config.linearTransformation.reflectionAxis < MatrixReflectionAxis::X ||
        config.linearTransformation.reflectionAxis > MatrixReflectionAxis::Diagonal ||
        config.linearTransformation.shape < LinearTransformShape::UnitSquare ||
        config.linearTransformation.shape > LinearTransformShape::Triangle ||
        config.linearTransformation.gridExtent < 1 ||
        config.linearTransformation.gridExtent > 12 ||
        !IsFinite(config.linearTransformation.customTarget) ||
        !std::isfinite(config.linearTransformation.rotationDegrees) ||
        !std::isfinite(config.linearTransformation.scaleX) ||
        !std::isfinite(config.linearTransformation.scaleY) ||
        !std::isfinite(config.linearTransformation.shearFactor)) return false;
    if (formulaA.size() >= kFormulaCharacters || formulaB.size() >= kFormulaCharacters)
        return false;
    if (matrix && (!matrix->IsValid() || matrix->ValueCount() > kMatrixValues))
        return false;
    if (config.mode == MathematicalAnimationMode::LinearTransformation &&
        config.linearTransformation.source == MatrixTransformationSource::ConnectedMatrix &&
        (!matrix || matrix->Rows() != 2 || matrix->Columns() != 2)) return false;
    result = {}; result.header.generation = generation;
    if (!EncodeObject(config.linearTransformation.object,generation,
            result.object)) return false;
    if (!EncodeExpressions(config.linearTransformation, generation,
            result.expressions)) return false;
    if (!EncodeSemantic(config.linearTransformation.view,
            config.linearTransformation.object, generation, result.semantic))
        return false;
    result.header.mode = static_cast<int>(config.mode);
    result.header.constructionStyle = static_cast<int>(config.constructionStyle);
    result.header.easing = config.easing;
    result.header.cellOrder = static_cast<int>(config.cellOrder);
    result.header.duration = config.durationSeconds;
    result.header.formulaStepDelay = config.formulaStepDelay;
    result.header.matrixCellStepDelay = config.matrixCellStepDelay;
    result.header.frameElementOffset = config.frameElementOffset;
    const auto& linear = config.linearTransformation;
    result.header.transformSource = static_cast<int>(linear.source);
    result.header.shearAxis = static_cast<int>(linear.shearAxis);
    result.header.reflectionAxis = static_cast<int>(linear.reflectionAxis);
    result.header.transformShape = static_cast<int>(linear.shape);
    result.header.matrixA = linear.customTarget.a;
    result.header.matrixB = linear.customTarget.b;
    result.header.matrixC = linear.customTarget.c;
    result.header.matrixD = linear.customTarget.d;
    result.header.rotationDegrees = linear.rotationDegrees;
    result.header.scaleX = linear.scaleX;
    result.header.scaleY = linear.scaleY;
    result.header.shearFactor = linear.shearFactor;
    result.header.transformFlags = EncodeViewFlags(linear.view);
    result.header.gridExtent = linear.gridExtent;
    result.header.formulaALength = static_cast<std::uint32_t>(formulaA.size());
    result.header.formulaBLength = static_cast<std::uint32_t>(formulaB.size());
    std::copy(formulaA.begin(), formulaA.end(), result.header.formulaA.begin());
    std::copy(formulaB.begin(), formulaB.end(), result.header.formulaB.begin());
    result.matrix.generation = generation;
    if (matrix)
    {
        result.matrix.rows = static_cast<std::uint32_t>(matrix->Rows());
        result.matrix.columns = static_cast<std::uint32_t>(matrix->Columns());
        result.matrix.valueCount = static_cast<std::uint32_t>(matrix->ValueCount());
        std::copy(matrix->Values().begin(), matrix->Values().end(), result.matrix.values.begin());
    }
    result.header.valid = 1; result.header.commit = kCommit; return true;
}

[[nodiscard]] inline Decoded Decode(const TransportSet& value)
{
    Decoded result;
    const auto& h = value.header; const auto& m = value.matrix;
    if (!h.valid || h.commit != kCommit || h.magic != kHeaderMagic ||
        h.version != kVersion || m.magic != kMatrixMagic || m.version != kVersion ||
        h.generation != m.generation || h.formulaALength >= kFormulaCharacters ||
        h.formulaBLength >= kFormulaCharacters || m.valueCount > kMatrixValues ||
        h.mode < static_cast<int>(MathematicalAnimationMode::FormulaConstruction) ||
        h.mode > static_cast<int>(MathematicalAnimationMode::LinearTransformation) ||
        h.constructionStyle < static_cast<int>(FormulaConstructionStyle::Semantic) ||
        h.constructionStyle > static_cast<int>(FormulaConstructionStyle::Fade) ||
        h.cellOrder < static_cast<int>(MatrixCellOrder::RowMajor) ||
        h.cellOrder > static_cast<int>(MatrixCellOrder::ColumnMajor) ||
        h.easing < 0 || h.easing > 3 ||
        !std::isfinite(h.duration) || h.duration < 0.1 || h.duration > 3600.0 ||
        !std::isfinite(h.formulaStepDelay) || h.formulaStepDelay < 0.0 ||
        !std::isfinite(h.matrixCellStepDelay) || h.matrixCellStepDelay < 0.0 ||
        !std::isfinite(h.frameElementOffset) ||
        h.transformSource < static_cast<int>(MatrixTransformationSource::Custom) ||
        h.transformSource > static_cast<int>(MatrixTransformationSource::ConnectedMatrix) ||
        h.shearAxis < static_cast<int>(MatrixShearAxis::X) ||
        h.shearAxis > static_cast<int>(MatrixShearAxis::Y) ||
        h.reflectionAxis < static_cast<int>(MatrixReflectionAxis::X) ||
        h.reflectionAxis > static_cast<int>(MatrixReflectionAxis::Diagonal) ||
        h.transformShape < static_cast<int>(LinearTransformShape::UnitSquare) ||
        h.transformShape > static_cast<int>(LinearTransformShape::Triangle) ||
        h.gridExtent < 1 || h.gridExtent > 12 ||
        (h.transformFlags & ~63u) != 0 ||
        !std::isfinite(h.matrixA) || !std::isfinite(h.matrixB) ||
        !std::isfinite(h.matrixC) || !std::isfinite(h.matrixD) ||
        !std::isfinite(h.rotationDegrees) || !std::isfinite(h.scaleX) ||
        !std::isfinite(h.scaleY) || !std::isfinite(h.shearFactor) ||
        (m.valueCount && static_cast<std::size_t>(m.rows) * m.columns != m.valueCount))
        return result;
    result.configuration.mode = static_cast<MathematicalAnimationMode>(h.mode);
    result.configuration.constructionStyle = static_cast<FormulaConstructionStyle>(h.constructionStyle);
    result.configuration.easing = h.easing;
    result.configuration.cellOrder = static_cast<MatrixCellOrder>(h.cellOrder);
    result.configuration.durationSeconds = h.duration;
    result.configuration.formulaStepDelay = h.formulaStepDelay;
    result.configuration.matrixCellStepDelay = h.matrixCellStepDelay;
    result.configuration.frameElementOffset = h.frameElementOffset;
    auto& linear = result.configuration.linearTransformation;
    linear.source = static_cast<MatrixTransformationSource>(h.transformSource);
    linear.shearAxis = static_cast<MatrixShearAxis>(h.shearAxis);
    linear.reflectionAxis = static_cast<MatrixReflectionAxis>(h.reflectionAxis);
    linear.shape = static_cast<LinearTransformShape>(h.transformShape);
    linear.customTarget = {h.matrixA, h.matrixB, h.matrixC, h.matrixD};
    linear.rotationDegrees = h.rotationDegrees;
    linear.scaleX = h.scaleX;
    linear.scaleY = h.scaleY;
    linear.shearFactor = h.shearFactor;
    linear.gridExtent = static_cast<std::uint8_t>(h.gridExtent);
    if (!DecodeObject(value.object,h.generation,linear.object) ||
        !DecodeExpressions(value.expressions,h.generation,linear) ||
        !DecodeSemantic(value.semantic,h.generation,h.transformFlags,
            linear.view,linear.object)) return {};
    result.formulaA.assign(h.formulaA.data(), h.formulaALength);
    result.formulaB.assign(h.formulaB.data(), h.formulaBLength);
    if (m.valueCount) result.matrix = MatrixData(m.rows, m.columns,
        std::vector<double>(m.values.begin(), m.values.begin() + m.valueCount));
    if (result.configuration.mode == MathematicalAnimationMode::LinearTransformation &&
        linear.source == MatrixTransformationSource::ConnectedMatrix &&
        (!result.matrix.IsValid() || result.matrix.Rows() != 2 ||
            result.matrix.Columns() != 2)) return {};
    result.available = true; return result;
}

[[nodiscard]] inline SequenceTransportSet UnavailableSequence(
    std::uint64_t generation)
{
    SequenceTransportSet result;
    result.header.generation = generation;
    result.matrix.generation = generation;
    result.object.generation = generation;
    result.semantic.generation = generation;
    for (std::size_t index = 0; index < result.chunks.size(); ++index)
    {
        result.chunks[index].generation = generation;
        result.chunks[index].chunkIndex = static_cast<std::uint32_t>(index);
    }
    for (std::size_t index = 0; index < result.expressionChunks.size(); ++index)
    {
        result.expressionChunks[index].generation = generation;
        result.expressionChunks[index].chunkIndex =
            static_cast<std::uint32_t>(index);
    }
    return result;
}

[[nodiscard]] inline bool EncodeSequence(
    const MatrixTransformationSequence& sequence, const MatrixData* matrix,
    std::uint64_t generation, SequenceTransportSet& result)
{
    if (!ValidateMatrixTransformationSequence(sequence) ||
        sequence.steps.size() > kMaximumMatrixTransformationSteps)
        return false;
    const auto connectedCount = std::count_if(sequence.steps.begin(),
        sequence.steps.end(), [](const auto& step) {
            return step.enabled && step.operation.source ==
                MatrixTransformationSource::ConnectedMatrix;
        });
    if (connectedCount > 1 || (connectedCount == 1 &&
        (!matrix || !matrix->IsValid() || matrix->Rows() != 2 ||
            matrix->Columns() != 2))) return false;
    result = UnavailableSequence(generation);
    if (!EncodeObject(sequence.object,generation,result.object)) return false;
    if (!EncodeSemantic(sequence.presentation.view, sequence.object,
            generation, result.semantic)) return false;
    for (auto& expressionChunk : result.expressionChunks)
        expressionChunk.valid = 1;
    auto& header = result.header;
    header.stepCount = static_cast<std::uint32_t>(sequence.steps.size());
    header.chunkCount = static_cast<std::uint32_t>((sequence.steps.size() +
        kStepsPerSequenceChunk - 1) / kStepsPerSequenceChunk);
    header.presentationFlags = EncodeViewFlags(sequence.presentation.view);
    header.shape = static_cast<std::uint32_t>(sequence.presentation.shape);
    header.gridExtent = sequence.presentation.gridExtent;
    header.nextStepId = sequence.nextStepId;
    for (std::size_t index = 0; index < sequence.steps.size(); ++index)
    {
        const auto& step = sequence.steps[index];
        auto& chunk = result.chunks[index / kStepsPerSequenceChunk];
        auto& record = chunk.steps[index % kStepsPerSequenceChunk];
        ++chunk.stepCount;
        record.id = step.id;
        record.enabled = step.enabled ? 1u : 0u;
        record.source = static_cast<std::uint32_t>(step.operation.source);
        record.easing = static_cast<std::uint32_t>(step.easing);
        record.shearAxis = static_cast<std::uint32_t>(step.operation.shearAxis);
        record.reflectionAxis = static_cast<std::uint32_t>(
            step.operation.reflectionAxis);
        record.duration = step.durationSeconds;
        record.matrixA = step.operation.customTarget.a;
        record.matrixB = step.operation.customTarget.b;
        record.matrixC = step.operation.customTarget.c;
        record.matrixD = step.operation.customTarget.d;
        record.rotationDegrees = step.operation.rotationDegrees;
        record.scaleX = step.operation.scaleX;
        record.scaleY = step.operation.scaleY;
        record.shearFactor = step.operation.shearFactor;

        auto& expressionChunk = result.expressionChunks[
            index / kStepsPerSequenceExpressionChunk];
        auto& expressionRecord = expressionChunk.steps[
            index % kStepsPerSequenceExpressionChunk];
        ++expressionChunk.stepCount;
        expressionRecord.id = step.id;
        expressionRecord.enabled = step.operation.customExpressionsEnabled ? 1u : 0u;
        if (step.operation.customExpressionsEnabled &&
            !CopyMatrixExpressions(step.operation.customExpressions,
                expressionRecord.lengths, expressionRecord.values)) return false;
    }
    if (matrix)
    {
        result.matrix.rows = static_cast<std::uint32_t>(matrix->Rows());
        result.matrix.columns = static_cast<std::uint32_t>(matrix->Columns());
        result.matrix.valueCount = static_cast<std::uint32_t>(matrix->ValueCount());
        std::copy(matrix->Values().begin(), matrix->Values().end(),
            result.matrix.values.begin());
    }
    header.valid = 1;
    header.commit = kCommit;
    return true;
}

[[nodiscard]] inline Decoded DecodeSequence(
    const SequenceTransportSet& value)
{
    Decoded result;
    const auto& header = value.header;
    if (!header.valid || header.commit != kCommit ||
        header.magic != kSequenceHeaderMagic ||
        header.version != kSequenceVersion ||
        header.stepCount > kMaximumMatrixTransformationSteps ||
        header.chunkCount != (header.stepCount + kStepsPerSequenceChunk - 1) /
            kStepsPerSequenceChunk ||
        header.chunkCount > kSequenceChunkCount ||
        (header.presentationFlags & ~63u) != 0 ||
        header.shape > static_cast<std::uint32_t>(LinearTransformShape::Triangle) ||
        header.gridExtent < 1 || header.gridExtent > 12 ||
        header.nextStepId == 0) return result;
    auto& config = result.configuration;
    config.mode = MathematicalAnimationMode::MatrixTransformationSequence;
    auto& sequence = config.matrixTransformationSequence;
    sequence.nextStepId = header.nextStepId;
    sequence.presentation.shape = static_cast<LinearTransformShape>(header.shape);
    sequence.presentation.gridExtent = static_cast<std::uint8_t>(header.gridExtent);
    if (!DecodeObject(value.object,header.generation,sequence.object) ||
        !DecodeSemantic(value.semantic,header.generation,
            header.presentationFlags,sequence.presentation.view,
            sequence.object)) return {};
    for (std::size_t chunkIndex = 0; chunkIndex < kSequenceChunkCount;
        ++chunkIndex)
    {
        const auto& chunk = value.chunks[chunkIndex];
        const std::size_t expected = chunkIndex < header.chunkCount
            ? (std::min)(kStepsPerSequenceChunk,
                static_cast<std::size_t>(header.stepCount) -
                    chunkIndex * kStepsPerSequenceChunk) : 0;
        if (chunk.magic != kSequenceChunkMagic ||
            chunk.version != kSequenceVersion ||
            chunk.generation != header.generation ||
            chunk.chunkIndex != chunkIndex || chunk.stepCount != expected)
            return {};
        for (std::size_t item = 0; item < expected; ++item)
        {
            const auto& record = chunk.steps[item];
            if (record.enabled > 1 ||
                record.source > static_cast<std::uint32_t>(
                    MatrixTransformationSource::ConnectedMatrix) ||
                record.easing > 3 ||
                record.shearAxis > static_cast<std::uint32_t>(MatrixShearAxis::Y) ||
                record.reflectionAxis > static_cast<std::uint32_t>(
                    MatrixReflectionAxis::Diagonal)) return {};
            MatrixTransformationStep step;
            step.id = record.id;
            step.enabled = record.enabled != 0;
            step.easing = static_cast<std::int32_t>(record.easing);
            step.durationSeconds = record.duration;
            step.operation.source = static_cast<MatrixTransformationSource>(record.source);
            step.operation.shearAxis = static_cast<MatrixShearAxis>(record.shearAxis);
            step.operation.reflectionAxis = static_cast<MatrixReflectionAxis>(record.reflectionAxis);
            step.operation.customTarget = {record.matrixA,record.matrixB,
                record.matrixC,record.matrixD};
            step.operation.rotationDegrees = record.rotationDegrees;
            step.operation.scaleX = record.scaleX;
            step.operation.scaleY = record.scaleY;
            step.operation.shearFactor = record.shearFactor;
            sequence.steps.push_back(step);
        }
    }
    const bool hasExpressionTransport = std::any_of(
        value.expressionChunks.begin(), value.expressionChunks.end(),
        [](const auto& chunk) { return chunk.valid != 0; });
    if (hasExpressionTransport)
    {
        for (std::size_t chunkIndex = 0;
            chunkIndex < kSequenceExpressionChunkCount; ++chunkIndex)
        {
            const auto& chunk = value.expressionChunks[chunkIndex];
            const std::size_t offset = chunkIndex *
                kStepsPerSequenceExpressionChunk;
            const std::size_t expected = offset < header.stepCount
                ? (std::min)(kStepsPerSequenceExpressionChunk,
                    static_cast<std::size_t>(header.stepCount) - offset) : 0;
            if (!chunk.valid || chunk.magic != kSequenceExpressionMagic ||
                chunk.version != kSequenceExpressionVersion ||
                chunk.generation != header.generation ||
                chunk.chunkIndex != chunkIndex ||
                chunk.stepCount != expected) return {};
            for (std::size_t item = 0; item < expected; ++item)
            {
                const auto& record = chunk.steps[item];
                auto& step = sequence.steps[offset + item];
                if (record.id != step.id || record.enabled > 1) return {};
                step.operation.customExpressionsEnabled = record.enabled != 0;
                if (step.operation.customExpressionsEnabled &&
                    !ReadMatrixExpressions(record.lengths, record.values,
                        step.operation.customExpressions)) return {};
            }
        }
    }
    const auto& matrix = value.matrix;
    if (matrix.magic != kMatrixMagic || matrix.version != kVersion ||
        matrix.generation != header.generation ||
        matrix.valueCount > kMatrixValues ||
        (matrix.valueCount && static_cast<std::size_t>(matrix.rows) *
            matrix.columns != matrix.valueCount)) return {};
    if (matrix.valueCount)
        result.matrix = MatrixData(matrix.rows,matrix.columns,
            std::vector<double>(matrix.values.begin(),
                matrix.values.begin()+matrix.valueCount));
    if (!ValidateMatrixTransformationSequence(sequence)) return {};
    const bool needsConnected = std::any_of(sequence.steps.begin(),
        sequence.steps.end(), [](const auto& step) {
            return step.enabled && step.operation.source ==
                MatrixTransformationSource::ConnectedMatrix;
        });
    if (needsConnected && (!result.matrix.IsValid() ||
        result.matrix.Rows()!=2 || result.matrix.Columns()!=2)) return {};
    result.available = true;
    return result;
}
}
