#include "MathematicalAnimation.h"
#include "Animation/AnimationTypes.h"
#include "FunctionExpression.h"
#include "FunctionSampling.h"
#include "Workflow/TemporalStepTiming.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string_view>
#include <unordered_map>

namespace Mathematics
{
namespace
{
constexpr double kEpsilon = 1.0e-9;

double Clamp01(double value) noexcept
{
    if (!std::isfinite(value)) return 0.0;
    return (std::clamp)(value, 0.0, 1.0);
}

bool ParseMatrixScalar(std::wstring_view expression,
    FunctionExpression::ParseExpressionResult& parsed,
    bool* usesTime = nullptr) noexcept
{
    parsed = FunctionExpression::ParseExpression(expression);
    if (!parsed.valid) return false;
    bool temporal = false;
    for (const auto variable : FunctionExpression::CollectVariables(parsed.ast))
    {
        if (variable != FunctionExpression::VariableIdentifier::T) return false;
        temporal = true;
    }
    if (usesTime) *usesTime = temporal;
    return true;
}

bool MatrixExpressionsUseTime(const MatrixExpression2x2& expressions) noexcept
{
    for (const auto* expression : {&expressions.a, &expressions.b,
            &expressions.c, &expressions.d})
    {
        FunctionExpression::ParseExpressionResult parsed;
        bool temporal = false;
        if (!ParseMatrixScalar(*expression, parsed, &temporal)) return false;
        if (temporal) return true;
    }
    return false;
}

struct TransformObjectSourceGeometry
{
    bool valid = false;
    bool point = false;
    bool vector = false;
    Vector2 pointValue{};
    std::vector<std::vector<Vector2>> paths;
    std::optional<std::array<Vector2, 4>> imageQuad;
    std::wstring imagePath;
    double imageOpacity = 1.0;
    double extent = 0.0;
};

void IncludeExtent(TransformObjectSourceGeometry& geometry, Vector2 point)
{
    geometry.extent = (std::max)(geometry.extent,
        (std::max)(std::abs(point.x), std::abs(point.y)));
}

TransformObjectSourceGeometry BuildTransformObjectSourceGeometry(
    const MatrixTransformObjectConfiguration& object,
    LinearTransformShape builtInShape) noexcept
{
    TransformObjectSourceGeometry result;
    if (!ValidateMatrixTransformObject(object)) return result;
    try
    {
        switch (object.type)
        {
        case MatrixTransformObjectType::BuiltInShape:
            result.paths.push_back(builtInShape == LinearTransformShape::Triangle
                ? std::vector<Vector2>{{0,0},{1.5,0},{0.45,1.25},{0,0}}
                : std::vector<Vector2>{{0,0},{1.4,0},{1.4,1.4},{0,1.4},{0,0}});
            break;
        case MatrixTransformObjectType::Point:
            result.point = true;
            result.pointValue = object.point;
            IncludeExtent(result, object.point);
            break;
        case MatrixTransformObjectType::Vector:
            result.vector = true;
            result.pointValue = object.vectorMode ==
                    VectorTransformationMode::DirectTransition
                ? object.vectorTransition.source : object.vector;
            IncludeExtent(result, result.pointValue);
            if (object.vectorMode == VectorTransformationMode::DirectTransition)
                IncludeExtent(result, object.vectorTransition.target);
            break;
        case MatrixTransformObjectType::FunctionCurve:
        {
            const auto parsed = FunctionExpression::ParseExpression(
                object.functionExpression);
            if (!parsed.valid) return {};
            FunctionSampling::FunctionSamplingRequest request;
            request.xMin = object.functionXMin;
            request.xMax = object.functionXMax;
            request.initialSampleCount = 128;
            request.maxSamples = 2048;
            const auto sampled = FunctionSampling::SampleFunction(parsed.ast,
                request);
            if (!sampled.requestValid || !sampled.HasDrawableSegments()) return {};
            for (const auto& segment : sampled.geometry.segments)
            {
                std::vector<Vector2> path;
                path.reserve(segment.points.size());
                for (const auto& point : segment.points)
                {
                    const Vector2 value{point.x, point.y};
                    if (!std::isfinite(value.x) || !std::isfinite(value.y))
                        continue;
                    path.push_back(value);
                    IncludeExtent(result, value);
                }
                if (path.size() >= 2) result.paths.push_back(std::move(path));
            }
            if (result.paths.empty()) return {};
            break;
        }
        case MatrixTransformObjectType::Image:
        {
            if (object.imagePath.empty()) return {};
            const double halfWidth = object.imageWidth * 0.5;
            const double halfHeight = object.imageHeight * 0.5;
            result.imageQuad = std::array<Vector2, 4>{
                Vector2{object.imageCenter.x-halfWidth,object.imageCenter.y+halfHeight},
                Vector2{object.imageCenter.x+halfWidth,object.imageCenter.y+halfHeight},
                Vector2{object.imageCenter.x+halfWidth,object.imageCenter.y-halfHeight},
                Vector2{object.imageCenter.x-halfWidth,object.imageCenter.y-halfHeight}};
            result.imagePath = object.imagePath;
            result.imageOpacity = object.imageOpacity / 100.0;
            for (const auto point : *result.imageQuad) IncludeExtent(result, point);
            break;
        }
        }
        for (const auto& path : result.paths)
            for (const auto point : path) IncludeExtent(result, point);
        result.valid = true;
        return result;
    }
    catch (...)
    {
        return {};
    }
}

double TransformObjectExtent(const MatrixTransformObjectConfiguration& object,
    LinearTransformShape shape) noexcept
{
    const auto geometry = BuildTransformObjectSourceGeometry(object, shape);
    return geometry.valid ? geometry.extent : 0.0;
}

}

bool ValidateMatrixTransformObject(
    const MatrixTransformObjectConfiguration& object) noexcept
{
    if (object.type < MatrixTransformObjectType::BuiltInShape ||
        object.type > MatrixTransformObjectType::Image ||
        !std::isfinite(object.point.x) || !std::isfinite(object.point.y) ||
        !std::isfinite(object.vector.x) || !std::isfinite(object.vector.y) ||
        object.vectorMode < VectorTransformationMode::MatrixTransform ||
        object.vectorMode > VectorTransformationMode::DirectTransition ||
        !std::isfinite(object.vectorTransition.source.x) ||
        !std::isfinite(object.vectorTransition.source.y) ||
        !std::isfinite(object.vectorTransition.target.x) ||
        !std::isfinite(object.vectorTransition.target.y) ||
        !std::isfinite(object.functionXMin) ||
        !std::isfinite(object.functionXMax) ||
        !std::isfinite(object.imageCenter.x) ||
        !std::isfinite(object.imageCenter.y) ||
        !std::isfinite(object.imageWidth) ||
        !std::isfinite(object.imageHeight) ||
        !std::isfinite(object.imageOpacity) || object.imageWidth <= 0.0 ||
        object.imageHeight <= 0.0 || object.imageOpacity < 0.0 ||
        object.imageOpacity > 100.0 || object.functionXMin >= object.functionXMax)
        return false;
    return object.functionExpression.size() <= 127 && object.imagePath.size() <= 319;
}

bool ValidateMatrixExpression2x2(
    const MatrixExpression2x2& expressions) noexcept
{
    for (const auto* expression : {&expressions.a, &expressions.b,
            &expressions.c, &expressions.d})
    {
        FunctionExpression::ParseExpressionResult parsed;
        if (!ParseMatrixScalar(*expression, parsed)) return false;
    }
    return true;
}

std::optional<Matrix2x2> EvaluateMatrixExpression2x2(
    const MatrixExpression2x2& expressions, double normalizedTime) noexcept
{
    if (!std::isfinite(normalizedTime) || normalizedTime < 0.0 ||
        normalizedTime > 1.0) return std::nullopt;
    FunctionExpression::VariableBindings bindings;
    bindings.Set(FunctionExpression::VariableIdentifier::T, normalizedTime);
    double values[4]{};
    const std::wstring* source[]{&expressions.a, &expressions.b,
        &expressions.c, &expressions.d};
    for (std::size_t index = 0; index < std::size(source); ++index)
    {
        FunctionExpression::ParseExpressionResult parsed;
        if (!ParseMatrixScalar(*source[index], parsed)) return std::nullopt;
        const auto evaluated = FunctionExpression::EvaluateExpression(
            parsed.ast, bindings);
        if (!evaluated.valid || !std::isfinite(evaluated.value))
            return std::nullopt;
        values[index] = evaluated.value;
    }
    return Matrix2x2{values[0], values[1], values[2], values[3]};
}

Matrix2x2 Identity2x2() noexcept
{
    return {};
}

Matrix2x2 MultiplyMatrix2x2(Matrix2x2 left, Matrix2x2 right) noexcept
{
    return {
        left.a * right.a + left.b * right.c,
        left.a * right.b + left.b * right.d,
        left.c * right.a + left.d * right.c,
        left.c * right.b + left.d * right.d};
}

Vector2 TransformVector(Matrix2x2 matrix, Vector2 value) noexcept
{
    return {matrix.a * value.x + matrix.b * value.y,
        matrix.c * value.x + matrix.d * value.y};
}

std::optional<Matrix2x2> ResolveTargetMatrix(
    const TemporalMatrixTransformationConfiguration& configuration,
    const MatrixData* connectedMatrix) noexcept
{
    return ResolveTargetMatrix(MakeMatrixTransformationOperator(configuration),
        connectedMatrix);
}

MatrixTransformationOperator MakeMatrixTransformationOperator(
    const TemporalMatrixTransformationConfiguration& configuration) noexcept
{
    MatrixTransformationOperator result;
    result.source = configuration.source;
    result.customTarget = configuration.customTarget;
    result.rotationDegrees = configuration.rotationDegrees;
    result.scaleX = configuration.scaleX;
    result.scaleY = configuration.scaleY;
    result.shearAxis = configuration.shearAxis;
    result.shearFactor = configuration.shearFactor;
    result.reflectionAxis = configuration.reflectionAxis;
    result.customExpressionsEnabled = configuration.customExpressionsEnabled;
    result.customExpressions = configuration.customExpressions;
    return result;
}

LinearTransformationPresentation MakeLinearTransformationPresentation(
    const TemporalMatrixTransformationConfiguration& configuration) noexcept
{
    return {configuration.view, configuration.shape, configuration.gridExtent};
}

std::optional<Matrix2x2> ResolveTargetMatrix(
    const MatrixTransformationOperator& operation,
    const MatrixData* connectedMatrix) noexcept
{
    Matrix2x2 result{};
    switch (operation.source)
    {
    case MatrixTransformationSource::Custom:
        if (operation.customExpressionsEnabled)
        {
            const auto evaluated = EvaluateMatrixExpression2x2(
                operation.customExpressions, 1.0);
            if (!evaluated) return std::nullopt;
            result = *evaluated;
        }
        else result = operation.customTarget;
        break;
    case MatrixTransformationSource::Rotation:
    {
        if (!std::isfinite(operation.rotationDegrees)) return std::nullopt;
        const double radians = operation.rotationDegrees *
            3.14159265358979323846 / 180.0;
        result = {std::cos(radians), -std::sin(radians),
            std::sin(radians), std::cos(radians)};
        break;
    }
    case MatrixTransformationSource::Scale:
        result = {operation.scaleX, 0.0, 0.0, operation.scaleY};
        break;
    case MatrixTransformationSource::Shear:
        result = operation.shearAxis == MatrixShearAxis::X
            ? Matrix2x2{1.0, operation.shearFactor, 0.0, 1.0}
            : Matrix2x2{1.0, 0.0, operation.shearFactor, 1.0};
        break;
    case MatrixTransformationSource::Reflection:
        switch (operation.reflectionAxis)
        {
        case MatrixReflectionAxis::X: result = {1.0, 0.0, 0.0, -1.0}; break;
        case MatrixReflectionAxis::Y: result = {-1.0, 0.0, 0.0, 1.0}; break;
        case MatrixReflectionAxis::Diagonal: result = {0.0, 1.0, 1.0, 0.0}; break;
        }
        break;
    case MatrixTransformationSource::ConnectedMatrix:
        if (!connectedMatrix || !connectedMatrix->IsValid() ||
            connectedMatrix->Rows() != 2 || connectedMatrix->Columns() != 2)
            return std::nullopt;
        result = {connectedMatrix->Values()[0], connectedMatrix->Values()[1],
            connectedMatrix->Values()[2], connectedMatrix->Values()[3]};
        break;
    }
    return IsFinite(result) ? std::optional<Matrix2x2>(result) : std::nullopt;
}

EvaluatedLinearTransformFrame EvaluateSingleMatrixTransformation(
    const MatrixTransformationOperator& operation,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept
{
    EvaluatedLinearTransformFrame result;
    if (!std::isfinite(context.normalizedProgress) ||
        context.normalizedProgress < 0.0 || context.normalizedProgress > 1.0)
        return result;
    const double t = Clamp01(context.normalizedProgress);
    const auto target = ResolveTargetMatrix(operation, connectedMatrix);
    if (!target) return result;
    if (operation.source == MatrixTransformationSource::Custom &&
        operation.customExpressionsEnabled &&
        MatrixExpressionsUseTime(operation.customExpressions))
    {
        const auto evaluated = EvaluateMatrixExpression2x2(
            operation.customExpressions, t);
        if (!evaluated) return result;
        result.matrix = *evaluated;
    }
    else if (operation.source == MatrixTransformationSource::Rotation)
    {
        const double radians = operation.rotationDegrees * t *
            3.14159265358979323846 / 180.0;
        result.matrix = {std::cos(radians), -std::sin(radians),
            std::sin(radians), std::cos(radians)};
    }
    else
    {
        result.matrix = {1.0 + t * (target->a - 1.0), t * target->b,
            t * target->c, 1.0 + t * (target->d - 1.0)};
    }
    result.valid = IsFinite(result.matrix);
    result.targetMatrix = *target;
    result.progress = t;
    result.basisX = TransformVector(result.matrix, {1.0, 0.0});
    result.basisY = TransformVector(result.matrix, {0.0, 1.0});
    return result;
}

EvaluatedLinearTransformFrame EvaluateTemporalMatrixTransformation(
    const TemporalMatrixTransformationConfiguration& configuration,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept
{
    auto result = EvaluateSingleMatrixTransformation(
        MakeMatrixTransformationOperator(configuration), connectedMatrix,
        context);
    if (!result.valid) return result;
    const double extent = (std::max)(static_cast<double>(configuration.gridExtent),
        TransformObjectExtent(configuration.object, configuration.shape));
    double bound = configuration.source == MatrixTransformationSource::Rotation
        ? extent * std::sqrt(2.0) : extent;
    bound = (std::max)(bound, extent * (std::abs(result.targetMatrix.a) +
        std::abs(result.targetMatrix.b)));
    bound = (std::max)(bound, extent * (std::abs(result.targetMatrix.c) +
        std::abs(result.targetMatrix.d)));
    if (configuration.source == MatrixTransformationSource::Custom &&
        configuration.customExpressionsEnabled &&
        MatrixExpressionsUseTime(configuration.customExpressions))
    {
        for (int sample = 0; sample <= 32; ++sample)
            if (const auto matrix = EvaluateMatrixExpression2x2(
                    configuration.customExpressions,
                    static_cast<double>(sample) / 32.0))
            {
                bound = (std::max)(bound, extent *
                    (std::abs(matrix->a) + std::abs(matrix->b)));
                bound = (std::max)(bound, extent *
                    (std::abs(matrix->c) + std::abs(matrix->d)));
            }
    }
    result.stableBound = std::isfinite(bound) ?
        (std::max)(bound * 1.08, 1.25) : 0.0;
    return result;
}

EvaluatedMathematicalGeometry BuildLinearTransformGeometry(
    const TemporalMatrixTransformationConfiguration& configuration,
    const EvaluatedLinearTransformFrame& frame) noexcept
{
    EvaluatedMathematicalGeometry result;
    if (!frame.valid || configuration.gridExtent < 1 ||
        configuration.gridExtent > 12 ||
        !ValidateMatrixTransformObject(configuration.object)) return result;
    const double extent = static_cast<double>(configuration.gridExtent);
    double bound = frame.stableBound;
    if (!(bound > 0.0))
    {
        const Matrix2x2 endpoint = frame.targetMatrix;
        bound = configuration.source == MatrixTransformationSource::Rotation
            ? extent * std::sqrt(2.0) : extent;
        bound = (std::max)(bound, extent * (std::abs(endpoint.a) + std::abs(endpoint.b)));
        bound = (std::max)(bound, extent * (std::abs(endpoint.c) + std::abs(endpoint.d)));
        bound = (std::max)(bound * 1.08, 1.25);
    }
    if (!std::isfinite(bound) || bound > 1.0e6) return result;
    result.valid = true;
    result.bounds = {-bound, -bound, bound, bound};
    std::uint64_t id = 0x75000000ull;
    using SceneLayer = EvaluatedMathematicalElement::SceneLayer;
    auto addPath = [&](std::vector<Vector2> points, double opacity,
        bool highlighted, SceneLayer layer)
    {
        EvaluatedMathematicalElement element;
        element.key.explicitRewriteIdentity = ++id;
        element.drawable = MathDrawableKind::VectorPath;
        element.opacity = opacity;
        element.revealFraction = 1.0;
        element.highlighted = highlighted;
        element.sceneLayer = layer;
        for (const auto point : points)
            element.path.emplace_back(point.x, -point.y);
        result.elements.push_back(std::move(element));
    };
    auto transformed = [&](Vector2 p) { return TransformVector(frame.matrix, p); };
    if (configuration.view.showReferenceGrid ||
        configuration.view.showBasisGrid)
    {
        for (int line = -configuration.gridExtent;
             line <= configuration.gridExtent; ++line)
        {
            const double v = static_cast<double>(line);
            if (configuration.view.showReferenceGrid)
            {
                addPath({{-extent,v},{extent,v}}, 0.16, false,
                    SceneLayer::Reference);
                addPath({{v,-extent},{v,extent}}, 0.16, false,
                    SceneLayer::Reference);
            }
            if (configuration.view.showBasisGrid)
            {
                addPath({transformed({-extent,v}), transformed({extent,v})},
                    0.30, true, SceneLayer::Basis);
                addPath({transformed({v,-extent}), transformed({v,extent})},
                    0.30, true, SceneLayer::Basis);
            }
        }
    }
    if (configuration.view.showReferenceAxes)
    {
        addPath({{-extent,0.0},{extent,0.0}}, 0.7, false,
            SceneLayer::Reference);
        addPath({{0.0,-extent},{0.0,extent}}, 0.7, false,
            SceneLayer::Reference);
    }
    auto addArrow = [&](Vector2 end, bool transformedArrow, SceneLayer layer)
    {
        addPath({{0.0,0.0}, end}, 1.0, transformedArrow, layer);
        const double length = std::hypot(end.x, end.y);
        if (length < 1.0e-9) return;
        const Vector2 unit{end.x / length, end.y / length};
        const Vector2 side{-unit.y, unit.x};
        const double head = (std::min)(0.22, length * 0.35);
        addPath({end, {end.x-unit.x*head+side.x*head*0.45,
            end.y-unit.y*head+side.y*head*0.45}}, 1.0, transformedArrow, layer);
        addPath({end, {end.x-unit.x*head-side.x*head*0.45,
            end.y-unit.y*head-side.y*head*0.45}}, 1.0, transformedArrow, layer);
    };
    if (configuration.view.showBasisVectors)
    {
        addArrow(frame.basisX, true, SceneLayer::Basis);
        addArrow(frame.basisY, true, SceneLayer::Basis);
    }
    if (configuration.view.showObject)
    {
        const auto source = BuildTransformObjectSourceGeometry(
            configuration.object, configuration.shape);
        if (!source.valid) return {};
        auto addPoint = [&](Vector2 point, double opacity, bool highlighted)
        {
            const double radius = (std::max)(bound * 0.012, 0.055);
            const auto layer = highlighted ? SceneLayer::Object :
                SceneLayer::SourceGhost;
            addPath({{point.x-radius,point.y},{point.x+radius,point.y}},
                opacity, highlighted, layer);
            addPath({{point.x,point.y-radius},{point.x,point.y+radius}},
                opacity, highlighted, layer);
        };
        if (source.point)
        {
            if (configuration.view.showSourceGhost)
                addPoint(source.pointValue, 0.30, false);
            addPoint(transformed(source.pointValue), 0.95, true);
        }
        else if (source.vector)
        {
            if (configuration.view.showSourceGhost)
            {
                const std::size_t start = result.elements.size();
                addArrow(source.pointValue, false, SceneLayer::SourceGhost);
                for (std::size_t i=start;i<result.elements.size();++i)
                    result.elements[i].opacity *= 0.30;
            }
            Vector2 endpoint = transformed(source.pointValue);
            if (configuration.object.vectorMode ==
                VectorTransformationMode::DirectTransition)
            {
                const double t = (std::clamp)(frame.progress, 0.0, 1.0);
                endpoint = {
                    source.pointValue.x +
                        (configuration.object.vectorTransition.target.x -
                            source.pointValue.x) * t,
                    source.pointValue.y +
                        (configuration.object.vectorTransition.target.y -
                            source.pointValue.y) * t};
            }
            addArrow(endpoint, true, SceneLayer::Object);
        }
        else
        {
            for (const auto& sourcePath : source.paths)
            {
                if (configuration.view.showSourceGhost)
                    addPath(sourcePath, 0.30, false, SceneLayer::SourceGhost);
                auto path = sourcePath;
                for (auto& point : path) point = transformed(point);
                addPath(std::move(path), 0.95, true, SceneLayer::Object);
            }
            if (source.imageQuad)
            {
                auto addImage = [&](std::array<Vector2,4> quad, double opacity,
                    SceneLayer layer)
                {
                    EvaluatedMathematicalImage image;
                    image.resourcePath = source.imagePath;
                    image.opacity = opacity;
                    image.sceneLayer = layer;
                    for (std::size_t i=0;i<quad.size();++i)
                        image.quad[i] = {quad[i].x, -quad[i].y};
                    result.images.push_back(std::move(image));
                };
                if (configuration.view.showSourceGhost)
                    addImage(*source.imageQuad, source.imageOpacity * 0.25,
                        SceneLayer::SourceGhost);
                auto transformedQuad = *source.imageQuad;
                for (auto& point : transformedQuad) point = transformed(point);
                addImage(transformedQuad, source.imageOpacity,
                    SceneLayer::Object);
            }
        }
    }
    return result;
}

bool ValidateMatrixTransformationSequence(
    const MatrixTransformationSequence& sequence) noexcept
{
    if (sequence.steps.size() > kMaximumMatrixTransformationSteps ||
        sequence.nextStepId == 0 || sequence.presentation.gridExtent < 1 ||
        sequence.presentation.gridExtent > 12 ||
        !ValidateMatrixTransformObject(sequence.object) ||
        sequence.presentation.shape < LinearTransformShape::UnitSquare ||
        sequence.presentation.shape > LinearTransformShape::Triangle)
        return false;
    std::set<MatrixTransformationStepId> ids;
    std::size_t connectedCount = 0;
    MatrixTransformationStepId maximumId = 0;
    for (const auto& step : sequence.steps)
    {
        if (step.id == 0 || !ids.insert(step.id).second ||
            step.operation.source < MatrixTransformationSource::Custom ||
            step.operation.source > MatrixTransformationSource::ConnectedMatrix ||
            step.operation.shearAxis < MatrixShearAxis::X ||
            step.operation.shearAxis > MatrixShearAxis::Y ||
            step.operation.reflectionAxis < MatrixReflectionAxis::X ||
            step.operation.reflectionAxis > MatrixReflectionAxis::Diagonal ||
            !IsFinite(step.operation.customTarget) ||
            !std::isfinite(step.operation.rotationDegrees) ||
            !std::isfinite(step.operation.scaleX) ||
            !std::isfinite(step.operation.scaleY) ||
            !std::isfinite(step.operation.shearFactor) ||
            step.easing < 0 || step.easing > 3)
            return false;
        if (!std::isfinite(step.durationSeconds) ||
            (step.enabled && step.durationSeconds <= 0.0) ||
            step.durationSeconds > 3600.0)
            return false;
        if (step.operation.source == MatrixTransformationSource::Custom &&
            step.operation.customExpressionsEnabled &&
            !ValidateMatrixExpression2x2(step.operation.customExpressions))
            return false;
        if (step.operation.source == MatrixTransformationSource::ConnectedMatrix)
            ++connectedCount;
        maximumId = (std::max)(maximumId, step.id);
    }
    return connectedCount <= 1 && sequence.nextStepId > maximumId;
}

namespace
{
double MatrixDomainBound(Matrix2x2 matrix, double extent) noexcept
{
    return extent * (std::max)(std::abs(matrix.a) + std::abs(matrix.b),
        std::abs(matrix.c) + std::abs(matrix.d));
}

double RotatedDomainRadius(Matrix2x2 cumulative, double extent) noexcept
{
    double radius = 0.0;
    for (double x : {-extent, extent})
        for (double y : {-extent, extent})
        {
            const auto point = TransformVector(cumulative, {x, y});
            radius = (std::max)(radius, std::hypot(point.x, point.y));
        }
    return radius;
}
}

EvaluatedMatrixSequenceFrame EvaluateMatrixTransformationSequence(
    const MatrixTransformationSequence& sequence,
    const MatrixData* connectedMatrix,
    Workflow::TemporalEvaluationContext context) noexcept
{
    EvaluatedMatrixSequenceFrame result;
    if (!ValidateMatrixTransformationSequence(sequence)) return result;
    std::vector<Workflow::TemporalStepTiming> timings;
    timings.reserve(sequence.steps.size());
    for (const auto& step : sequence.steps)
        timings.push_back({step.id, step.enabled, step.durationSeconds,
            static_cast<Animation::AnimationCurve>(step.easing)});
    const auto timing = Workflow::ResolveTemporalStep(timings, context);
    if (!timing.valid) return result;
    result.valid = true;
    result.totalDuration = timing.totalDuration;
    result.hasActiveStep = timing.hasActiveStep;
    result.activeStepId = timing.id;
    result.activeStepIndex = timing.sourceIndex;
    result.linearProgress = timing.linearProgress;
    result.localProgress = timing.easedProgress;
    Matrix2x2 cumulative = Identity2x2();
    Matrix2x2 completed = Identity2x2();
    bool activeReached = !timing.hasActiveStep;
    const double extent = (std::max)(
        static_cast<double>(sequence.presentation.gridExtent),
        TransformObjectExtent(sequence.object, sequence.presentation.shape));
    double bound = extent;
    for (std::size_t index = 0; index < sequence.steps.size(); ++index)
    {
        const auto& step = sequence.steps[index];
        if (!step.enabled) continue;
        const auto target = ResolveTargetMatrix(step.operation, connectedMatrix);
        if (!target) return {};
        if (step.operation.source == MatrixTransformationSource::Rotation)
            bound = (std::max)(bound, RotatedDomainRadius(cumulative, extent));
        const Matrix2x2 endpoint = MultiplyMatrix2x2(*target, cumulative);
        bound = (std::max)(bound, MatrixDomainBound(endpoint, extent));
        if (step.operation.source == MatrixTransformationSource::Custom &&
            step.operation.customExpressionsEnabled &&
            MatrixExpressionsUseTime(step.operation.customExpressions))
        {
            for (int sample = 0; sample <= 32; ++sample)
            {
                const auto local = EvaluateSingleMatrixTransformation(
                    step.operation, connectedMatrix,
                    Workflow::TemporalEvaluationContext{
                        static_cast<double>(sample) / 32.0});
                if (local.valid)
                    bound = (std::max)(bound, MatrixDomainBound(
                        MultiplyMatrix2x2(local.matrix, cumulative), extent));
            }
        }
        if (timing.hasActiveStep && index == timing.sourceIndex)
        {
            completed = cumulative;
            const auto local = EvaluateSingleMatrixTransformation(step.operation,
                connectedMatrix, Workflow::TemporalEvaluationContext{
                    timing.easedProgress});
            if (!local.valid) return {};
            result.activeLocal = local.matrix;
            result.currentCumulative = MultiplyMatrix2x2(local.matrix,
                cumulative);
            activeReached = true;
        }
        cumulative = endpoint;
    }
    if (!timing.hasActiveStep)
    {
        result.completedCumulative = Identity2x2();
        result.activeLocal = Identity2x2();
        result.currentCumulative = Identity2x2();
    }
    else
    {
        if (!activeReached) return {};
        result.completedCumulative = completed;
    }
    result.finalCumulative = cumulative;
    result.stableBound = std::isfinite(bound) && bound <= 1.0e6
        ? (std::max)(bound * 1.08, 1.25) : 0.0;
    if (!(result.stableBound > 0.0) || !IsFinite(result.currentCumulative) ||
        !IsFinite(result.finalCumulative)) return {};
    return result;
}

EvaluatedMathematicalGeometry BuildMatrixTransformationSequenceGeometry(
    const MatrixTransformationSequence& sequence,
    const EvaluatedMatrixSequenceFrame& frame) noexcept
{
    if (!frame.valid) return {};
    TemporalMatrixTransformationConfiguration presentation;
    presentation.view = sequence.presentation.view;
    presentation.shape = sequence.presentation.shape;
    presentation.gridExtent = sequence.presentation.gridExtent;
    presentation.object = sequence.object;
    EvaluatedLinearTransformFrame linear;
    linear.valid = true;
    linear.matrix = frame.currentCumulative;
    linear.targetMatrix = frame.finalCumulative;
    linear.basisX = TransformVector(linear.matrix, {1.0, 0.0});
    linear.basisY = TransformVector(linear.matrix, {0.0, 1.0});
    linear.progress = frame.linearProgress;
    linear.stableBound = frame.stableBound;
    return BuildLinearTransformGeometry(presentation, linear);
}

MatrixTransformationSequence MakeSingleTransformationSequence(
    const TemporalMatrixTransformationConfiguration& configuration,
    double durationSeconds, std::int32_t easing)
{
    MatrixTransformationSequence sequence;
    sequence.presentation = MakeLinearTransformationPresentation(configuration);
    sequence.object = configuration.object;
    MatrixTransformationStep step;
    step.operation = MakeMatrixTransformationOperator(configuration);
    step.durationSeconds = durationSeconds;
    step.easing = easing;
    (void)AddMatrixTransformationStep(sequence, step);
    return sequence;
}

MatrixTransformationStepId AddMatrixTransformationStep(
    MatrixTransformationSequence& sequence, MatrixTransformationStep step)
{
    if (sequence.steps.size() >= kMaximumMatrixTransformationSteps ||
        sequence.nextStepId == 0 || sequence.nextStepId ==
            (std::numeric_limits<MatrixTransformationStepId>::max)()) return 0;
    step.id = sequence.nextStepId++;
    sequence.steps.push_back(std::move(step));
    return sequence.steps.back().id;
}

MatrixTransformationStepId DuplicateMatrixTransformationStep(
    MatrixTransformationSequence& sequence, MatrixTransformationStepId id)
{
    const auto found = std::find_if(sequence.steps.begin(), sequence.steps.end(),
        [id](const auto& step) { return step.id == id; });
    if (found == sequence.steps.end()) return 0;
    MatrixTransformationStep copy = *found;
    const std::size_t insertion = static_cast<std::size_t>(
        std::distance(sequence.steps.begin(), found)) + 1;
    if (sequence.steps.size() >= kMaximumMatrixTransformationSteps ||
        sequence.nextStepId == 0 || sequence.nextStepId ==
            (std::numeric_limits<MatrixTransformationStepId>::max)()) return 0;
    copy.id = sequence.nextStepId++;
    sequence.steps.insert(sequence.steps.begin() + insertion, copy);
    return copy.id;
}

bool RemoveMatrixTransformationStep(MatrixTransformationSequence& sequence,
    MatrixTransformationStepId id)
{
    const auto found = std::find_if(sequence.steps.begin(), sequence.steps.end(),
        [id](const auto& step) { return step.id == id; });
    if (found == sequence.steps.end()) return false;
    sequence.steps.erase(found);
    return true;
}

bool MoveMatrixTransformationStep(MatrixTransformationSequence& sequence,
    MatrixTransformationStepId id, int offset)
{
    if (offset != -1 && offset != 1) return false;
    const auto found = std::find_if(sequence.steps.begin(), sequence.steps.end(),
        [id](const auto& step) { return step.id == id; });
    if (found == sequence.steps.end()) return false;
    const auto index = static_cast<std::ptrdiff_t>(
        std::distance(sequence.steps.begin(), found));
    const auto target = index + offset;
    if (target < 0 || target >= static_cast<std::ptrdiff_t>(sequence.steps.size()))
        return false;
    std::iter_swap(sequence.steps.begin() + index,
        sequence.steps.begin() + target);
    return true;
}

bool ToggleMatrixTransformationStepEnabled(
    MatrixTransformationSequence& sequence,
    MatrixTransformationStepId id) noexcept
{
    const auto found = std::find_if(sequence.steps.begin(), sequence.steps.end(),
        [id](const auto& step) { return step.id == id; });
    if (found == sequence.steps.end()) return false;
    found->enabled = !found->enabled;
    return true;
}

namespace
{

std::uint64_t Mix(std::uint64_t value, std::uint64_t next) noexcept
{
    value ^= next + 0x9e3779b97f4a7c15ull + (value << 6) + (value >> 2);
    return value * 1099511628211ull;
}

std::uint64_t HashText(std::wstring_view text) noexcept
{
    std::uint64_t value = 1469598103934665603ull;
    for (const wchar_t character : text)
        value = (value ^ static_cast<std::uint64_t>(character)) * 1099511628211ull;
    return value;
}

MathRectD Union(MathRectD a, const MathRectD& b) noexcept
{
    if (a.Width() <= 0.0 && a.Height() <= 0.0) return b;
    a.left = (std::min)(a.left, b.left); a.top = (std::min)(a.top, b.top);
    a.right = (std::max)(a.right, b.right); a.bottom = (std::max)(a.bottom, b.bottom);
    return a;
}

MathRectD Translate(MathRectD value, double x, double y) noexcept
{
    value.left += x; value.right += x; value.top += y; value.bottom += y;
    return value;
}

struct LaidOutNode
{
    std::size_t element = 0;
    MathRectD bounds;
    double baseline = 0.0;
};

struct LayoutBuilder
{
    MathLayoutOptions options;
    MathLayoutResult result;

    MathSemanticKey Key(const MathPresentationNode& node,
        const std::vector<std::uint16_t>& path, std::uint16_t occurrence) const
    {
        return {options.relationIdentity, options.branchIdentity, node.kind,
            node.text, path, occurrence, node.semanticId};
    }

    void Shift(std::size_t root, double x, double y)
    {
        auto& item = result.elements[root];
        item.bounds = Translate(item.bounds, x, y); item.baseline += y;
        for (auto& point : item.path) { point.first += x; point.second += y; }
        for (const auto child : item.children) Shift(child, x, y);
    }

    LaidOutNode Add(const MathPresentationNode& node,
        std::vector<std::uint16_t> path, std::optional<std::size_t> parent,
        double size, std::uint16_t occurrence = 0)
    {
        if (result.elements.size() >= kMaximumMathElements) return {};
        const std::size_t index = result.elements.size();
        result.elements.push_back({Key(node, path, occurrence),
            MathDrawableKind::Group, parent});
        if (parent) result.elements[*parent].children.push_back(index);

        auto leaf = [&]() -> LaidOutNode
        {
            auto& out = result.elements[index];
            out.drawable = MathDrawableKind::Text;
            out.text = node.text.empty() ? L"?" : node.text;
            const double width = (std::max)(size * 0.36,
                size * 0.58 * static_cast<double>(out.text.size()));
            out.bounds = {0.0, 0.0, width,
                size * kMathematicalTextLineBoxEm};
            out.baseline = size * kMathematicalTextAscentEm;
            return {index, out.bounds, out.baseline};
        };
        if (node.children.empty()) return leaf();

        auto addChild = [&](std::size_t child, double childSize = -1.0)
        {
            auto next = path; next.push_back(static_cast<std::uint16_t>(child));
            return Add(node.children[child], std::move(next), index,
                childSize > 0.0 ? childSize : size,
                static_cast<std::uint16_t>(child));
        };

        if (node.kind == MathPresentationKind::Fraction && node.children.size() >= 2)
        {
            auto numerator = addChild(0, size * 0.82);
            auto denominator = addChild(1, size * 0.82);
            const double width = (std::max)(numerator.bounds.Width(),
                denominator.bounds.Width()) + options.horizontalGap;
            Shift(numerator.element, (width - numerator.bounds.Width()) / 2.0, 0.0);
            const double barY = numerator.bounds.Height() + options.verticalGap * 0.5;
            Shift(denominator.element, (width - denominator.bounds.Width()) / 2.0,
                barY + options.verticalGap * 0.5);
            MathPresentationNode bar{MathPresentationKind::Operator,
                Mix(node.semanticId, 0xfac7), L""};
            auto barPath = MathLayoutElement{Key(bar, path, 2),
                MathDrawableKind::VectorPath, index,
                {0.0, barY, width, barY + 1.0}, barY};
            barPath.path = {{0.0, barY}, {width, barY}};
            const std::size_t barIndex = result.elements.size();
            result.elements.push_back(std::move(barPath));
            result.elements[index].children.push_back(barIndex);
            result.elements[index].bounds = {0.0, 0.0, width,
                barY + options.verticalGap * 0.5 + denominator.bounds.Height()};
            // The fraction bar lies on the mathematical axis.  Its group
            // baseline is below that axis, not at the bottom of the
            // denominator.  This lets surrounding tokens align with the
            // complete fraction as one typographic group.
            result.elements[index].baseline = barY + size * 0.28;
            return {index, result.elements[index].bounds,
                result.elements[index].baseline};
        }
        if (node.kind == MathPresentationKind::Superscript && node.children.size() >= 2)
        {
            auto base = addChild(0);
            auto exponent = addChild(1, size * 0.64);
            Shift(exponent.element, base.bounds.Width(), -size * 0.18);
            result.elements[index].bounds = {0.0, -size * 0.18,
                base.bounds.Width() + exponent.bounds.Width(),
                (std::max)(base.bounds.bottom,
                    -size * 0.18 + exponent.bounds.Height())};
            result.elements[index].baseline = base.baseline;
            return {index, result.elements[index].bounds,
                result.elements[index].baseline};
        }
        if (node.kind == MathPresentationKind::Radical && !node.children.empty())
        {
            auto body = addChild(0);
            const double lead = size * 0.48;
            Shift(body.element, lead, 0.0);
            MathPresentationNode radical{MathPresentationKind::Operator,
                Mix(node.semanticId, 0x5a17), L""};
            MathLayoutElement pathElement{Key(radical, path, 1),
                MathDrawableKind::VectorPath, index,
                {0.0, 0.0, lead + body.bounds.Width(), body.bounds.Height()},
                body.baseline};
            pathElement.path = {{0.0, size * 0.65}, {size * 0.18, size * 0.92},
                {size * 0.37, size * 0.15}, {lead + body.bounds.Width(), size * 0.15}};
            const auto pathIndex = result.elements.size();
            result.elements.push_back(std::move(pathElement));
            result.elements[index].children.push_back(pathIndex);
            result.elements[index].bounds = {0.0, 0.0,
                lead + body.bounds.Width(), body.bounds.Height()};
            result.elements[index].baseline = body.baseline;
            return {index, result.elements[index].bounds,
                result.elements[index].baseline};
        }

        struct HorizontalItem
        {
            LaidOutNode node;
            double x = 0.0;
        };
        std::vector<HorizontalItem> items;
        double x = 0.0;
        if (!node.text.empty() && (node.kind == MathPresentationKind::Unary ||
            node.kind == MathPresentationKind::FunctionCall ||
            node.kind == MathPresentationKind::Parentheses))
        {
            MathPresentationNode token{MathPresentationKind::Operator,
                Mix(node.semanticId, 0x7e57), node.text};
            auto tokenResult = Add(token, path, index, size);
            items.push_back({tokenResult, x});
            x = tokenResult.bounds.Width() + options.horizontalGap * 0.35;
        }
        for (std::size_t child = 0; child < node.children.size(); ++child)
        {
            auto childResult = addChild(child);
            items.push_back({childResult, x});
            x += childResult.bounds.Width() + options.horizontalGap;
            if (node.kind == MathPresentationKind::Binary && child == 0 &&
                !node.text.empty())
            {
                MathPresentationNode token{MathPresentationKind::Operator,
                    Mix(node.semanticId, 0xb1), node.text};
                auto tokenResult = Add(token, path, index, size);
                items.push_back({tokenResult, x});
                x += tokenResult.bounds.Width() + options.horizontalGap;
            }
        }
        double baseline = 0.0;
        for (const auto& item : items)
            baseline = (std::max)(baseline, item.node.baseline);
        MathRectD bounds{};
        for (const auto& item : items)
        {
            const double y = baseline - item.node.baseline;
            Shift(item.node.element, item.x, y);
            bounds = Union(bounds, Translate(item.node.bounds, item.x, y));
        }
        result.elements[index].bounds = bounds;
        result.elements[index].baseline = baseline;
        return {index, bounds, baseline};
    }
};

void CollectIds(const MathematicalGeometry& geometry, std::uint64_t root,
    std::vector<std::uint64_t>& out)
{
    if (const auto* item = geometry.Find(root))
    {
        out.push_back(root);
        out.insert(out.end(), item->descendants.begin(), item->descendants.end());
    }
}

void FlattenPlan(const ConstructionPlanNode& node, double& cursor,
    double inheritedOffset, double stepDelay,
    std::vector<ScheduledConstructionAction>& output)
{
    if (node.kind == MathConstructionNodeKind::Action && node.action)
    {
        const double start = cursor + inheritedOffset;
        const double end = start + (std::max)(0.0, node.action->duration);
        output.push_back({*node.action, start, end}); cursor = end + stepDelay;
        return;
    }
    if (node.kind == MathConstructionNodeKind::Sequence ||
        node.kind == MathConstructionNodeKind::Offset)
    {
        double local = cursor;
        for (const auto& child : node.children)
            FlattenPlan(child, local, inheritedOffset + node.delayOrOffset,
                stepDelay, output);
        cursor = local;
        return;
    }
    double maximum = cursor;
    for (const auto& child : node.children)
    {
        double local = cursor;
        FlattenPlan(child, local, inheritedOffset + node.delayOrOffset,
            stepDelay, output);
        maximum = (std::max)(maximum, local);
    }
    cursor = maximum;
}

MathConstructionAction MakeAction(MathConstructionActionKind kind,
    const MathematicalGeometry& geometry, std::uint64_t target, double duration)
{
    MathConstructionAction action; action.kind = kind; action.duration = duration;
    CollectIds(geometry, target, action.targets); return action;
}

ConstructionPlanNode ActionNode(MathConstructionAction action)
{
    ConstructionPlanNode result; result.kind = MathConstructionNodeKind::Action;
    result.action = std::move(action); return result;
}

void BuildNodePlan(const MathPresentationNode& node,
    const MathematicalGeometry& geometry, const FormulaConstructionSettings& settings,
    ConstructionPlanNode& parent)
{
    const std::uint64_t id = MathSemanticKey{1, 0, node.kind, node.text, {}, 0,
        node.semanticId}.StableId();
    auto resolveId = [&]()
    {
        for (const auto& item : geometry.elements)
            if (item.key.explicitRewriteIdentity == node.semanticId &&
                item.key.kind == node.kind) return item.key.StableId();
        return id;
    };
    const auto resolved = resolveId();
    const auto findSynthetic = [&](std::uint64_t rewriteIdentity)
    {
        for (const auto& item : geometry.elements)
            if (item.key.explicitRewriteIdentity == rewriteIdentity)
                return item.key.StableId();
        return std::uint64_t{};
    };
    if (node.kind == MathPresentationKind::Fraction && node.children.size() >= 2)
    {
        const auto findChild = [&](const MathPresentationNode& child)
        {
            for (const auto& item : geometry.elements)
                if (item.key.explicitRewriteIdentity == child.semanticId &&
                    item.key.kind == child.kind) return item.key.StableId();
            return std::uint64_t{};
        };
        const auto numerator = findChild(node.children[0]);
        const auto denominator = findChild(node.children[1]);
        auto reveal = MakeAction(MathConstructionActionKind::Reveal, geometry,
            numerator, settings.actionDuration);
        parent.children.push_back(ActionNode(std::move(reveal)));
        auto move = MakeAction(MathConstructionActionKind::Move, geometry,
            numerator, settings.actionDuration);
        if (const auto* fraction = geometry.Find(resolved))
        {
            move.fromY = fraction->finalBounds.Height() * 0.25;
            move.toY = 0.0;
        }
        parent.children.push_back(ActionNode(std::move(move)));
        const auto bar = findSynthetic(Mix(node.semanticId, 0xfac7));
        if (bar) parent.children.push_back(ActionNode(MakeAction(
            MathConstructionActionKind::VectorPathDraw, geometry,
            bar, settings.actionDuration)));
        BuildNodePlan(node.children[1], geometry, settings, parent);
        parent.children.push_back(ActionNode(MakeAction(
            MathConstructionActionKind::Settle, geometry, resolved,
            settings.actionDuration)));
        return;
    }
    if (node.kind == MathPresentationKind::Superscript && node.children.size() >= 2)
    {
        BuildNodePlan(node.children[0], geometry, settings, parent);
        BuildNodePlan(node.children[1], geometry, settings, parent);
        return;
    }
    if (node.kind == MathPresentationKind::Binary && node.children.size() >= 2)
    {
        BuildNodePlan(node.children[0], geometry, settings, parent);
        const auto token = findSynthetic(Mix(node.semanticId, 0xb1));
        if (token) parent.children.push_back(ActionNode(MakeAction(
            MathConstructionActionKind::Reveal, geometry, token,
            settings.actionDuration)));
        BuildNodePlan(node.children[1], geometry, settings, parent);
        return;
    }
    if (node.kind == MathPresentationKind::Radical && !node.children.empty())
    {
        BuildNodePlan(node.children[0], geometry, settings, parent);
        const auto path = findSynthetic(Mix(node.semanticId, 0x5a17));
        if (path) parent.children.push_back(ActionNode(MakeAction(
            MathConstructionActionKind::VectorPathDraw, geometry, path,
            settings.actionDuration)));
        return;
    }
    if ((node.kind == MathPresentationKind::Unary ||
         node.kind == MathPresentationKind::FunctionCall ||
         node.kind == MathPresentationKind::Parentheses) &&
        !node.children.empty())
    {
        const auto token = findSynthetic(Mix(node.semanticId, 0x7e57));
        if (token) parent.children.push_back(ActionNode(MakeAction(
            MathConstructionActionKind::Reveal, geometry, token,
            settings.actionDuration)));
        for (const auto& child : node.children)
            BuildNodePlan(child, geometry, settings, parent);
        return;
    }
    if (node.children.empty())
    {
        parent.children.push_back(ActionNode(MakeAction(
            settings.style == FormulaConstructionStyle::Fade ?
                MathConstructionActionKind::Fade : MathConstructionActionKind::Reveal,
            geometry, resolved, settings.actionDuration)));
        return;
    }
    for (const auto& child : node.children) BuildNodePlan(child, geometry, settings, parent);
}

double ActionProgress(const ScheduledConstructionAction& action, double time) noexcept
{
    if (time <= action.start) return 0.0;
    if (time >= action.end || action.end <= action.start) return 1.0;
    return Clamp01((time - action.start) / (action.end - action.start));
}

std::wstring NumberText(double value)
{
    std::wostringstream stream; stream << std::setprecision(12) << value;
    return stream.str();
}
}

std::uint64_t MathSemanticKey::StableId() const noexcept
{
    std::uint64_t value = Mix(relationIdentity, branchIdentity);
    value = Mix(value, static_cast<std::uint64_t>(kind)); value = Mix(value, HashText(symbol));
    for (const auto part : structuralPath) value = Mix(value, part);
    value = Mix(value, occurrence); value = Mix(value, explicitRewriteIdentity);
    return value;
}

const MathLayoutElement* MathLayoutResult::Find(std::uint64_t id) const noexcept
{ for (const auto& item : elements) if (item.key.StableId() == id) return &item; return nullptr; }
const MathematicalGeometryElement* MathematicalGeometry::Find(std::uint64_t id) const noexcept
{ for (const auto& item : elements) if (item.key.StableId() == id) return &item; return nullptr; }

MathLayoutResult BuildMathLayout(const MathPresentationTree& presentation,
    const MathLayoutOptions& options)
{
    if (!presentation.valid || options.fontSize <= 0.0 ||
        !std::isfinite(options.fontSize)) return {};
    LayoutBuilder builder{options};
    auto root = builder.Add(presentation.root, {}, std::nullopt, options.fontSize);
    builder.result.bounds = root.bounds;
    builder.result.valid = !builder.result.elements.empty() &&
        builder.result.elements.size() <= kMaximumMathElements;
    return builder.result;
}

MathematicalGeometry BuildMathematicalGeometry(const MathLayoutResult& layout)
{
    MathematicalGeometry result; if (!layout.valid) return result;
    result.valid = true; result.bounds = layout.bounds; result.elements.reserve(layout.elements.size());
    for (const auto& item : layout.elements)
        result.elements.push_back({item.key, item.drawable, item.bounds, item.baseline,
            item.text, item.path, {}});
    std::function<void(std::size_t, std::vector<std::uint64_t>&)> descendants =
        [&](std::size_t index, std::vector<std::uint64_t>& out)
    {
        for (const auto child : layout.elements[index].children)
        { out.push_back(layout.elements[child].key.StableId()); descendants(child, out); }
    };
    for (std::size_t i = 0; i < layout.elements.size(); ++i)
        descendants(i, result.elements[i].descendants);
    return result;
}

ConstructionPlan BuildFormulaConstructionPlan(const MathPresentationTree& presentation,
    const MathematicalGeometry& geometry, const FormulaConstructionSettings& settings)
{
    ConstructionPlan result;
    if (!presentation.valid || !geometry.valid || settings.actionDuration < 0.0 ||
        settings.stepDelay < 0.0) return result;
    result.root.kind = MathConstructionNodeKind::Sequence;
    BuildNodePlan(presentation.root, geometry, settings, result.root);
    double cursor = 0.0;
    FlattenPlan(result.root, cursor, 0.0, settings.stepDelay, result.schedule);
    if (result.schedule.size() > kMaximumConstructionActions) return {};
    result.duration = result.schedule.empty() ? 0.0 : result.schedule.back().end;
    result.valid = !result.schedule.empty(); return result;
}

EvaluatedMathematicalGeometry EvaluateConstruction(const MathematicalGeometry& geometry,
    const ConstructionPlan& plan, Workflow::TemporalEvaluationContext context) noexcept
{
    EvaluatedMathematicalGeometry result; if (!geometry.valid || !plan.valid) return result;
    result.valid = true; result.bounds = geometry.bounds; result.elements.reserve(geometry.elements.size());
    for (const auto& item : geometry.elements)
        result.elements.push_back({item.key, item.drawable, item.finalBounds, item.baseline,
            item.text, item.path, item.drawable == MathDrawableKind::Group ? 1.0 : 0.0, 0.0});
    const double time = Clamp01(context.normalizedProgress) * plan.duration;
    for (const auto& scheduled : plan.schedule)
    {
        const double progress = ActionProgress(scheduled, time);
        for (const auto target : scheduled.action.targets)
        {
            auto it = std::find_if(result.elements.begin(), result.elements.end(),
                [&](const auto& item){ return item.key.StableId() == target; });
            if (it == result.elements.end()) continue;
            switch (scheduled.action.kind)
            {
            case MathConstructionActionKind::Reveal:
            case MathConstructionActionKind::Fade:
            case MathConstructionActionKind::Appear:
                it->opacity = (std::max)(it->opacity, progress); it->revealFraction = progress; break;
            case MathConstructionActionKind::VectorPathDraw:
                it->opacity = progress > 0.0 ? 1.0 : 0.0; it->revealFraction = progress; break;
            case MathConstructionActionKind::Move:
            case MathConstructionActionKind::Settle:
            {
                const double x = scheduled.action.fromX +
                    (scheduled.action.toX - scheduled.action.fromX) * progress;
                const double y = scheduled.action.fromY +
                    (scheduled.action.toY - scheduled.action.fromY) * progress;
                it->bounds = Translate(it->bounds, x, y);
                it->opacity = (std::max)(it->opacity, progress);
                break;
            }
            case MathConstructionActionKind::Disappear: it->opacity = 1.0 - progress; break;
            case MathConstructionActionKind::Highlight: it->highlighted = progress > 0.0; break;
            }
        }
    }
    if (context.normalizedProgress >= 1.0)
        for (auto& item : result.elements) { item.opacity = 1.0; item.revealFraction = 1.0; item.bounds = geometry.Find(item.key.StableId())->finalBounds; }
    return result;
}

MathematicalCorrespondence BuildMathematicalCorrespondence(
    const MathematicalGeometry& source, const MathematicalGeometry& target,
    std::span<const MathRewriteHint> hints)
{
    MathematicalCorrespondence result; if (!source.valid || !target.valid) return result;
    std::set<std::uint64_t> usedSource, usedTarget;
    for (const auto& hint : hints)
    {
        const auto kind = hint.sourceIds.size() == 1 && hint.targetIds.size() > 1 ? MathCorrespondenceKind::Split :
            hint.sourceIds.size() > 1 && hint.targetIds.size() == 1 ? MathCorrespondenceKind::Merge :
            MathCorrespondenceKind::Replace;
        for (const auto sourceId : hint.sourceIds)
            for (const auto targetId : hint.targetIds)
                if (source.Find(sourceId) && target.Find(targetId))
                { result.edges.push_back({kind, sourceId, targetId}); usedSource.insert(sourceId); usedTarget.insert(targetId); }
    }
    for (const auto& from : source.elements)
    {
        const auto sourceId = from.key.StableId(); if (usedSource.contains(sourceId)) continue;
        const auto exact = std::find_if(target.elements.begin(), target.elements.end(), [&](const auto& to)
            { return !usedTarget.contains(to.key.StableId()) && to.key.StableId() == sourceId; });
        const auto semantic = exact != target.elements.end() ? exact :
            std::find_if(target.elements.begin(), target.elements.end(), [&](const auto& to)
            { return !usedTarget.contains(to.key.StableId()) && to.key.kind == from.key.kind &&
                to.key.symbol == from.key.symbol && to.key.occurrence == from.key.occurrence; });
        if (semantic != target.elements.end())
        {
            const auto targetId = semantic->key.StableId();
            result.edges.push_back({sourceId == targetId ? MathCorrespondenceKind::Preserve :
                MathCorrespondenceKind::Move, sourceId, targetId});
            usedSource.insert(sourceId); usedTarget.insert(targetId);
        }
    }
    for (const auto& from : source.elements)
        if (!usedSource.contains(from.key.StableId()))
            result.edges.push_back({MathCorrespondenceKind::Disappear, from.key.StableId(), std::nullopt});
    for (const auto& to : target.elements)
        if (!usedTarget.contains(to.key.StableId()))
            result.edges.push_back({MathCorrespondenceKind::Appear, std::nullopt, to.key.StableId()});
    result.valid = true; return result;
}

MathematicalMotionPlan BuildMathematicalMotionPlan(const MathematicalCorrespondence& correspondence)
{
    MathematicalMotionPlan result; if (!correspondence.valid) return result;
    for (const auto& edge : correspondence.edges) result.actions.push_back({edge, 0.0, 1.0});
    result.valid = true; return result;
}

EvaluatedMathematicalGeometry EvaluateMathematicalMotion(
    const MathematicalGeometry& source, const MathematicalGeometry& target,
    const MathematicalMotionPlan& plan, Workflow::TemporalEvaluationContext context) noexcept
{
    EvaluatedMathematicalGeometry result; if (!source.valid || !target.valid || !plan.valid) return result;
    // A Formula Transition is one presented frame.  Its stable viewport is
    // the deterministic union of both endpoint groups; individual elements
    // interpolate inside this frame.  Switching source/target bounds at 50%
    // made the viewport jump and could clip interpolated descendants.
    result.valid = true;
    result.bounds = Union(source.bounds, target.bounds);
    const double t = Clamp01(context.normalizedProgress);
    for (const auto& action : plan.actions)
    {
        const auto* from = action.correspondence.sourceId ? source.Find(*action.correspondence.sourceId) : nullptr;
        const auto* to = action.correspondence.targetId ? target.Find(*action.correspondence.targetId) : nullptr;
        const auto* basis = to ? to : from; if (!basis || basis->drawable == MathDrawableKind::Group) continue;
        EvaluatedMathematicalElement item{basis->key, basis->drawable, basis->finalBounds,
            basis->baseline, basis->text, basis->path, 1.0, 1.0};
        if (from && to)
        {
            item.bounds = {from->finalBounds.left + (to->finalBounds.left - from->finalBounds.left) * t,
                from->finalBounds.top + (to->finalBounds.top - from->finalBounds.top) * t,
                from->finalBounds.right + (to->finalBounds.right - from->finalBounds.right) * t,
                from->finalBounds.bottom + (to->finalBounds.bottom - from->finalBounds.bottom) * t};
            item.baseline = from->baseline +
                (to->baseline - from->baseline) * t;
            item.opacity = action.correspondence.kind == MathCorrespondenceKind::Replace ?
                (t < 0.5 ? 1.0 - t * 2.0 : (t - 0.5) * 2.0) : 1.0;
            item.text = t < 0.5 ? from->text : to->text;
        }
        else item.opacity = from ? 1.0 - t : t;
        result.elements.push_back(std::move(item));
    }
    return result;
}

MatrixPresentation BuildMatrixPresentation(const MatrixData& matrix, std::uint64_t identity)
{
    if (!matrix.IsValid() || matrix.Rows() > kMaximumMatrixRows ||
        matrix.Columns() > kMaximumMatrixColumns) return {};
    std::vector<MathPresentationTree> cells; cells.reserve(matrix.ValueCount());
    for (const auto value : matrix.Values())
    {
        MathPresentationTree tree; tree.valid = std::isfinite(value);
        tree.root = {MathPresentationKind::Number, Mix(identity, cells.size() + 1), NumberText(value)};
        cells.push_back(std::move(tree));
    }
    return BuildMatrixPresentation(matrix.Rows(), matrix.Columns(), cells, identity);
}

MatrixPresentation BuildMatrixPresentation(std::size_t rows, std::size_t columns,
    std::span<const MathPresentationTree> cells, std::uint64_t identity)
{
    MatrixPresentation result; result.semanticIdentity = identity;
    if (!rows || !columns || rows > kMaximumMatrixRows || columns > kMaximumMatrixColumns ||
        rows > kMaximumMatrixCells / columns || cells.size() != rows * columns) return result;
    result.rows = rows; result.columns = columns; result.cells.reserve(cells.size());
    for (std::size_t i = 0; i < cells.size(); ++i)
    {
        if (!cells[i].valid) return {};
        result.cells.push_back({i / columns, i % columns, Mix(identity, i + 1), cells[i]});
    }
    result.valid = true; return result;
}

MathematicalGeometry BuildMatrixGeometry(const MatrixPresentation& presentation,
    const MathLayoutOptions& options)
{
    MathematicalGeometry result; if (!presentation.valid) return result;
    constexpr double cellGap = 14.0; const double bracketWidth = options.fontSize * 0.35;
    std::vector<MathematicalGeometry> cells; cells.reserve(presentation.cells.size());
    std::vector<double> widths(presentation.columns), heights(presentation.rows);
    for (const auto& cell : presentation.cells)
    {
        auto localOptions = options; localOptions.relationIdentity = presentation.semanticIdentity;
        localOptions.branchIdentity = cell.semanticId;
        auto geometry = BuildMathematicalGeometry(BuildMathLayout(cell.presentation, localOptions));
        if (!geometry.valid) return {};
        widths[cell.column] = (std::max)(widths[cell.column], geometry.bounds.Width());
        heights[cell.row] = (std::max)(heights[cell.row], geometry.bounds.Height());
        cells.push_back(std::move(geometry));
    }
    std::vector<double> xs(presentation.columns), ys(presentation.rows);
    double x = bracketWidth + cellGap;
    for (std::size_t c = 0; c < presentation.columns; ++c) { xs[c] = x; x += widths[c] + cellGap; }
    double y = cellGap;
    for (std::size_t r = 0; r < presentation.rows; ++r) { ys[r] = y; y += heights[r] + cellGap; }
    const double right = x + bracketWidth - cellGap; const double bottom = y;
    auto bracket = [&](bool left)
    {
        MathematicalGeometryElement item;
        item.key = {presentation.semanticIdentity, left ? 1ull : 2ull,
            MathPresentationKind::BraceGroup, left ? L"[" : L"]", {}, 0,
            left ? 0x1e67ull : 0x2168ull};
        item.drawable = MathDrawableKind::VectorPath;
        const double outer = left ? 0.0 : right;
        const double inner = left ? bracketWidth : right - bracketWidth;
        item.path = left ? std::vector<std::pair<double,double>>{{inner,bottom},{outer,bottom},{outer,0.0},{inner,0.0}} :
            std::vector<std::pair<double,double>>{{inner,0.0},{outer,0.0},{outer,bottom},{inner,bottom}};
        item.finalBounds = {(std::min)(inner,outer),0.0,(std::max)(inner,outer),bottom}; return item;
    };
    result.elements.push_back(bracket(true)); result.elements.push_back(bracket(false));
    for (std::size_t i = 0; i < cells.size(); ++i)
    {
        const auto& cell = presentation.cells[i];
        const double dx = xs[cell.column] + (widths[cell.column] - cells[i].bounds.Width()) / 2.0;
        const double dy = ys[cell.row] + (heights[cell.row] - cells[i].bounds.Height()) / 2.0;
        for (auto item : cells[i].elements)
        {
            item.finalBounds = Translate(item.finalBounds, dx, dy); item.baseline += dy;
            for (auto& point : item.path) { point.first += dx; point.second += dy; }
            result.elements.push_back(std::move(item));
        }
    }
    result.valid = result.elements.size() <= kMaximumMathElements + 2;
    result.bounds = {0.0, 0.0, right, bottom}; return result;
}

ConstructionPlan BuildMatrixConstructionPlan(const MatrixPresentation& presentation,
    const MathematicalGeometry& geometry, const MatrixConstructionSettings& settings)
{
    ConstructionPlan result; if (!presentation.valid || !geometry.valid ||
        settings.actionDuration < 0.0 || settings.cellStepDelay < 0.0) return result;
    result.root.kind = MathConstructionNodeKind::Parallel;
    ConstructionPlanNode frame; frame.kind = MathConstructionNodeKind::Parallel;
    frame.delayOrOffset = (std::max)(-settings.frameElementOffset, 0.0);
    frame.children.push_back(ActionNode(MakeAction(MathConstructionActionKind::VectorPathDraw,
        geometry, geometry.elements[0].key.StableId(), settings.actionDuration)));
    frame.children.push_back(ActionNode(MakeAction(MathConstructionActionKind::VectorPathDraw,
        geometry, geometry.elements[1].key.StableId(), settings.actionDuration)));
    ConstructionPlanNode elements; elements.kind = MathConstructionNodeKind::Sequence;
    elements.delayOrOffset = (std::max)(settings.frameElementOffset, 0.0);
    std::vector<std::size_t> order(presentation.cells.size());
    for (std::size_t i=0;i<order.size();++i) order[i]=i;
    if (settings.cellOrder == MatrixCellOrder::ColumnMajor)
        std::stable_sort(order.begin(), order.end(), [&](auto a, auto b)
        { const auto& x=presentation.cells[a]; const auto& y=presentation.cells[b];
          return x.column == y.column ? x.row < y.row : x.column < y.column; });
    for (const auto index : order)
    {
        const auto id = presentation.cells[index].semanticId;
        MathematicalGeometry cellGeometry;
        cellGeometry.valid = true;
        for (const auto& item : geometry.elements)
            if (item.key.branchIdentity == id)
            {
                cellGeometry.elements.push_back(item);
                cellGeometry.bounds = Union(cellGeometry.bounds, item.finalBounds);
            }
        if (cellGeometry.elements.empty()) continue;
        auto formulaSettings = settings.cellFormula;
        formulaSettings.actionDuration = settings.actionDuration;
        formulaSettings.stepDelay = settings.cellStepDelay;
        auto cellPlan = BuildFormulaConstructionPlan(
            presentation.cells[index].presentation, cellGeometry, formulaSettings);
        if (cellPlan.valid) elements.children.push_back(std::move(cellPlan.root));
    }
    result.root.children = {std::move(frame), std::move(elements)};
    double cursor = 0.0;
    FlattenPlan(result.root, cursor, 0.0, settings.cellStepDelay, result.schedule);
    if (result.schedule.empty() || result.schedule.size() > kMaximumConstructionActions) return {};
    result.duration = 0.0; for (const auto& action : result.schedule) result.duration = (std::max)(result.duration, action.end);
    result.valid = true; return result;
}

EvaluatedMathematicalGeometry EvaluateMathematicalAnimation(
    const MathematicalAnimationConfiguration& configuration,
    const MathPresentationTree* formulaA,
    const MathPresentationTree* formulaB,
    const MatrixData* matrix,
    Workflow::TemporalEvaluationContext context)
{
    if (configuration.mode ==
        MathematicalAnimationMode::MatrixCalculationSequence)
    {
        const auto frame = EvaluateMatrixCalculationSequence(
            configuration.matrixCalculationSequence, context);
        return BuildMatrixCalculationGeometry(
            configuration.matrixCalculationSequence, frame);
    }
    if (configuration.mode ==
        MathematicalAnimationMode::MatrixTransformationSequence)
    {
        const auto frame = EvaluateMatrixTransformationSequence(
            configuration.matrixTransformationSequence, matrix, context);
        return BuildMatrixTransformationSequenceGeometry(
            configuration.matrixTransformationSequence, frame);
    }
    const auto eased = Workflow::TemporalEvaluationContext::FromUnit(
        Animation::Evaluate(static_cast<Animation::AnimationCurve>(
            configuration.easing),
            static_cast<float>(context.normalizedProgress)));
    if (!eased) return {};
    if (configuration.mode ==
        MathematicalAnimationMode::FormulaConstruction && formulaA)
    {
        const auto geometry = BuildMathematicalGeometry(
            BuildMathLayout(*formulaA));
        FormulaConstructionSettings settings;
        settings.style = configuration.constructionStyle;
        settings.stepDelay = configuration.formulaStepDelay;
        return EvaluateConstruction(geometry,
            BuildFormulaConstructionPlan(*formulaA, geometry, settings),
            *eased);
    }
    if (configuration.mode == MathematicalAnimationMode::FormulaTransition &&
        formulaA && formulaB)
    {
        const auto source = BuildMathematicalGeometry(BuildMathLayout(*formulaA));
        const auto target = BuildMathematicalGeometry(BuildMathLayout(*formulaB));
        const auto correspondence = BuildMathematicalCorrespondence(source,
            target);
        return EvaluateMathematicalMotion(source, target,
            BuildMathematicalMotionPlan(correspondence), *eased);
    }
    if (configuration.mode == MathematicalAnimationMode::MatrixConstruction &&
        matrix)
    {
        const auto presentation = BuildMatrixPresentation(*matrix);
        const auto geometry = BuildMatrixGeometry(presentation);
        MatrixConstructionSettings settings;
        settings.cellOrder = configuration.cellOrder;
        settings.cellStepDelay = configuration.matrixCellStepDelay;
        settings.frameElementOffset = configuration.frameElementOffset;
        return EvaluateConstruction(geometry,
            BuildMatrixConstructionPlan(presentation, geometry, settings),
            *eased);
    }
    if (configuration.mode == MathematicalAnimationMode::LinearTransformation)
    {
        const auto frame = EvaluateTemporalMatrixTransformation(
            configuration.linearTransformation, matrix, *eased);
        return BuildLinearTransformGeometry(configuration.linearTransformation,
            frame);
    }
    return {};
}
}
