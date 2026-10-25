#include "Workflow/CrossVisualTransitionRuntime.h"
#include "Workflow/TransitionMotionGrammar.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace Workflow
{
namespace
{
bool Finite(TransitionPoint2D point) noexcept
{
    return std::isfinite(point.x) && std::isfinite(point.y);
}

TransitionPoint2D Mix(TransitionPoint2D a, TransitionPoint2D b, double t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

TransitionPoint2D TransportStablePoint(TransitionPoint2D point) noexcept
{
    // Formal generated-geometry transport stores coordinates as float. Use
    // that same bounded precision for transient planning so Preview and the
    // reconstructed Formal path cannot select different ring phases.
    return {static_cast<double>(static_cast<float>(point.x)),
        static_cast<double>(static_cast<float>(point.y))};
}

TransitionPoint2D MixWithArc(TransitionPoint2D a, TransitionPoint2D b,
    const MotionEvaluation& motion) noexcept
{
    auto result = Mix(a, b, motion.progress);
    // The perpendicular offset is proportional to travel distance and is
    // exactly zero at both endpoints by the MotionPlan contract.
    result.x -= (b.y - a.y) * motion.arcOffset * 0.25;
    result.y += (b.x - a.x) * motion.arcOffset * 0.25;
    return result;
}

std::uint32_t MixColor(std::uint32_t a, std::uint32_t b, double t)
{
    const auto channel = [t](std::uint32_t x, std::uint32_t y)
    {
        return static_cast<std::uint32_t>(std::lround(
            static_cast<double>(x) + (static_cast<double>(y) - x) * t));
    };
    return channel((a >> 16) & 255u, (b >> 16) & 255u) << 16 |
        channel((a >> 8) & 255u, (b >> 8) & 255u) << 8 |
        channel(a & 255u, b & 255u);
}

std::vector<TransitionPoint2D> DegenerateBoundary(
    TransitionPoint2D anchor, std::size_t count)
{
    return std::vector<TransitionPoint2D>(count, anchor);
}

void AppendCrossfade(std::vector<TransitionDrawElement>& output,
    const TransitionGeometryInput& input, double opacity);

double SignedArea(const std::vector<TransitionPoint2D>& points) noexcept
{
    double area = 0.0;
    for (std::size_t index = 0; index < points.size(); ++index)
    {
        const auto a = points[index];
        const auto b = points[(index + 1) % points.size()];
        area += a.x * b.y - b.x * a.y;
    }
    return area * 0.5;
}

std::vector<TransitionPoint2D> NormalizeClosedRing(
    const std::vector<TransitionPoint2D>& points, std::size_t samples)
{
    std::vector<TransitionPoint2D> stable;
    stable.reserve(points.size());
    for (const auto point : points) stable.push_back(TransportStablePoint(point));
    auto result = ResampleTransitionPath(stable, samples, true);
    if (result.size() < 3 || std::abs(SignedArea(result)) <= 1.0e-12)
        return {};
    if (SignedArea(result) < 0.0) std::reverse(result.begin(), result.end());
    const auto first = std::min_element(result.begin(), result.end(),
        [](TransitionPoint2D left, TransitionPoint2D right)
        {
            return left.x < right.x || (left.x == right.x && left.y < right.y);
        });
    std::rotate(result.begin(), first, result.end());
    return result;
}

std::vector<TransitionPoint2D> CurveAreaSeed(
    const TransitionGeometryInput& source, std::size_t sourceIndex,
    std::size_t targetIndex, std::size_t targetCount, std::size_t samples)
{
    if (source.curve.size() < 2 || source.elements.empty()) return {};
    // A single logical Function/Distribution element may still expose a
    // sampled curve. Preserve that semantic count and distribute its outgoing
    // correspondence branches over the target order instead of pretending
    // curve samples are logical elements.
    const double ratio = source.elements.size() <= 1
        ? (targetCount <= 1 ? 0.5 :
            static_cast<double>(targetIndex) / (targetCount - 1))
        : static_cast<double>(sourceIndex) / (source.elements.size() - 1);
    const std::size_t center = (std::min)(
        static_cast<std::size_t>(std::lround(
            ratio * static_cast<double>(source.curve.size() - 1))),
        source.curve.size() - 1);
    const std::size_t left = center == 0 ? 0 : center - 1;
    const std::size_t right = (std::min)(center + 1,
        source.curve.size() - 1);
    const auto a = TransportStablePoint(source.curve[left]);
    const auto b = TransportStablePoint(source.curve[right]);
    // A coincident two-sided curve segment is a zero-area region at the
    // source endpoint. Interpolation toward the authoritative target bar
    // boundary creates the bounded transient area without assuming y=0.
    const std::vector<TransitionPoint2D> seed{a, b, b, a};
    return ResampleTransitionPath(seed, samples, true);
}

double Remap01(double value, double start, double end) noexcept
{
    if (end <= start) return value >= end ? 1.0 : 0.0;
    return (std::clamp)((value - start) / (end - start), 0.0, 1.0);
}

std::pair<double, double> SpatialWindow(const SpatialInteractionPlan& plan,
    MotionProfile profile) noexcept
{
    double start = plan.separationStart;
    double end = plan.separationEnd;
    if (profile == MotionProfile::Direct)
    {
        start *= 0.55;
        end = (std::max)(start + 0.1, end * 0.82);
    }
    else if (profile == MotionProfile::Expressive)
    {
        start = (std::min)(0.62, start + 0.10);
        end = (std::min)(0.97, end + 0.08);
    }
    return {start, end};
}

TransitionPoint2D CorrespondenceCentroid(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& input, std::size_t identity,
    bool groupBySource) noexcept
{
    TransitionPoint2D result{};
    std::size_t count = 0;
    for (const auto& edge : plan.correspondence.edges)
    {
        const std::size_t group = groupBySource ? edge.sourceIndex :
            edge.targetIndex;
        const std::size_t point = groupBySource ? edge.targetIndex :
            edge.sourceIndex;
        if (group != identity || point >= input.elements.size()) continue;
        result.x += input.elements[point].anchor.x;
        result.y += input.elements[point].anchor.y;
        ++count;
    }
    if (count == 0) return {};
    result.x /= count;
    result.y /= count;
    return result;
}

std::pair<TransitionPoint2D, TransitionPoint2D> ResolveCoherentAnchors(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target,
    const CorrespondenceEdge& edge, double progress,
    const MotionPlan& motionPlan) noexcept
{
    auto from = source.elements[edge.sourceIndex].anchor;
    auto to = target.elements[edge.targetIndex].anchor;
    const auto [start, end] = SpatialWindow(plan.spatialInteraction,
        motionPlan.settings.profile);
    const double separation = Remap01(progress, start, end);
    if (plan.spatialInteraction.kind == SpatialInteractionKind::PointSplit ||
        plan.spatialInteraction.kind == SpatialInteractionKind::PointBlend)
    {
        const auto sharedTarget = CorrespondenceCentroid(plan, target,
            edge.sourceIndex, true);
        to = Mix(sharedTarget, to, separation);
    }
    if (plan.spatialInteraction.kind == SpatialInteractionKind::PointMerge ||
        plan.spatialInteraction.kind == SpatialInteractionKind::PointBlend)
    {
        const auto sharedSource = CorrespondenceCentroid(plan, source,
            edge.targetIndex, false);
        // Preserve every exact source position early, converge through the
        // source-group centroid, then hand ownership to the final target.
        to = Mix(sharedSource, to, separation);
    }
    return {from, to};
}

constexpr double kAreaFieldEpsilon = 1.0e-8;

struct AreaFieldPartition
{
    std::size_t elementIndex = 0;
    double left = 0.0;
    double right = 0.0;
    double connectedLeft = 0.0;
    double connectedRight = 0.0;
    double valueY = 0.0;
    double baselineY = 0.0;
};

struct ContinuousAreaField
{
    std::vector<TransitionPoint2D> sourceCurve;
    std::vector<AreaFieldPartition> partitions;
    double targetLeft = 0.0;
    double targetRight = 0.0;
};

bool NearValue(double left, double right) noexcept
{
    return std::abs(left - right) <= kAreaFieldEpsilon;
}

std::optional<AreaFieldPartition> ExtractVerticalPartition(
    const TransitionElementGeometry& element, std::size_t elementIndex)
{
    if (element.boundary.size() < 4 || !Finite(element.anchor))
        return std::nullopt;
    double left = element.boundary.front().x;
    double right = left;
    double top = element.boundary.front().y;
    double bottom = top;
    for (const auto point : element.boundary)
    {
        if (!Finite(point)) return std::nullopt;
        left = (std::min)(left, point.x);
        right = (std::max)(right, point.x);
        top = (std::min)(top, point.y);
        bottom = (std::max)(bottom, point.y);
    }
    if (right - left <= kAreaFieldEpsilon ||
        bottom - top <= kAreaFieldEpsilon ||
        element.anchor.x < left - kAreaFieldEpsilon ||
        element.anchor.x > right + kAreaFieldEpsilon)
        return std::nullopt;
    const bool valueAtTop = NearValue(element.anchor.y, top);
    const bool valueAtBottom = NearValue(element.anchor.y, bottom);
    if (valueAtTop == valueAtBottom) return std::nullopt;
    return AreaFieldPartition{elementIndex, left, right, 0.0, 0.0,
        element.anchor.y, valueAtTop ? bottom : top};
}

std::optional<ContinuousAreaField> BuildContinuousAreaField(
    const TransitionGeometryInput& curveInput,
    const TransitionGeometryInput& regionInput, std::size_t samples)
{
    if (samples < 3 || samples > 64 || curveInput.curve.size() < 2 ||
        regionInput.elements.empty() || regionInput.elements.size() > 64)
        return std::nullopt;
    for (std::size_t index = 0; index < curveInput.curve.size(); ++index)
    {
        if (!Finite(curveInput.curve[index]) ||
            (index != 0 && curveInput.curve[index].x <
                curveInput.curve[index - 1].x - kAreaFieldEpsilon))
            return std::nullopt;
    }
    if (curveInput.curve.back().x - curveInput.curve.front().x <=
        kAreaFieldEpsilon)
        return std::nullopt;

    ContinuousAreaField field;
    field.sourceCurve = ResampleTransitionPath(curveInput.curve, samples, false);
    if (field.sourceCurve.size() != samples) return std::nullopt;
    field.partitions.reserve(regionInput.elements.size());
    for (std::size_t index = 0; index < regionInput.elements.size(); ++index)
    {
        auto partition = ExtractVerticalPartition(regionInput.elements[index],
            index);
        if (!partition) return std::nullopt;
        field.partitions.push_back(*partition);
    }
    std::sort(field.partitions.begin(), field.partitions.end(),
        [](const AreaFieldPartition& left, const AreaFieldPartition& right)
        {
            return left.left < right.left;
        });
    for (std::size_t index = 1; index < field.partitions.size(); ++index)
        if (field.partitions[index].left <
            field.partitions[index - 1].right - kAreaFieldEpsilon)
            return std::nullopt;
    field.targetLeft = field.partitions.front().left;
    field.targetRight = field.partitions.back().right;
    if (field.targetRight - field.targetLeft <= kAreaFieldEpsilon)
        return std::nullopt;
    for (std::size_t index = 0; index < field.partitions.size(); ++index)
    {
        auto& partition = field.partitions[index];
        partition.connectedLeft = index == 0 ? partition.left :
            (field.partitions[index - 1].right + partition.left) * .5;
        partition.connectedRight = index + 1 == field.partitions.size()
            ? partition.right
            : (partition.right + field.partitions[index + 1].left) * .5;
    }
    return field;
}

TransitionPoint2D SampleSourceCurve(const ContinuousAreaField& field,
    double u) noexcept
{
    u = (std::clamp)(u, 0.0, 1.0);
    const double position = u * (field.sourceCurve.size() - 1);
    const std::size_t left = static_cast<std::size_t>(std::floor(position));
    const std::size_t right = (std::min)(left + 1,
        field.sourceCurve.size() - 1);
    return Mix(field.sourceCurve[left], field.sourceCurve[right],
        position - left);
}

double ContinuousPartitionValue(const ContinuousAreaField& field, double x,
    bool baseline) noexcept
{
    const auto value = [baseline](const AreaFieldPartition& partition)
    {
        return baseline ? partition.baselineY : partition.valueY;
    };
    if (x <= field.partitions.front().right)
        return value(field.partitions.front());
    for (std::size_t index = 1; index < field.partitions.size(); ++index)
    {
        const auto& previous = field.partitions[index - 1];
        const auto& current = field.partitions[index];
        if (x < current.left)
        {
            const double span = current.left - previous.right;
            const double raw = span <= kAreaFieldEpsilon ? 1.0 :
                (x - previous.right) / span;
            const double ratio = (std::clamp)(raw, 0.0, 1.0);
            const double smooth = ratio * ratio * (3.0 - 2.0 * ratio);
            return value(previous) + (value(current) - value(previous)) *
                smooth;
        }
        if (x <= current.right) return value(current);
    }
    return value(field.partitions.back());
}

double PiecewisePartitionValue(const ContinuousAreaField& field, double x,
    bool baseline) noexcept
{
    std::size_t selected = 0;
    for (std::size_t index = 1; index < field.partitions.size(); ++index)
    {
        const double boundary = (field.partitions[index - 1].right +
            field.partitions[index].left) * .5;
        if (x < boundary) break;
        selected = index;
    }
    return baseline ? field.partitions[selected].baselineY
                    : field.partitions[selected].valueY;
}

TransitionPoint2D EvaluateAreaFieldBoundary(const ContinuousAreaField& field,
    double u, double growth, double plateau, bool baseline) noexcept
{
    const auto source = SampleSourceCurve(field, u);
    const double targetX = field.targetLeft +
        (field.targetRight - field.targetLeft) * (std::clamp)(u, 0.0, 1.0);
    const double smoothY = ContinuousPartitionValue(field, targetX, baseline);
    const double steppedY = PiecewisePartitionValue(field, targetX, baseline);
    const double targetY = smoothY + (steppedY - smoothY) * plateau;
    return {source.x + (targetX - source.x) * growth,
        source.y + (targetY - source.y) * growth};
}

std::vector<std::vector<TransitionPoint2D>> BuildAreaFieldStrips(
    const ContinuousAreaField& field, const AreaFieldPartition& partition,
    double growth, double plateau, double separation, std::size_t samples)
{
    const double left = partition.connectedLeft +
        (partition.left - partition.connectedLeft) * separation;
    const double right = partition.connectedRight +
        (partition.right - partition.connectedRight) * separation;
    const double span = field.targetRight - field.targetLeft;
    const double leftU = (left - field.targetLeft) / span;
    const double rightU = (right - field.targetLeft) / span;
    const double ownedFraction = (std::max)(0.0, rightU - leftU);
    const std::size_t intervals = (std::clamp)(
        static_cast<std::size_t>(std::ceil(ownedFraction * (samples - 1))),
        std::size_t{1}, samples - 1);
    std::vector<std::vector<TransitionPoint2D>> result;
    result.reserve(intervals);
    for (std::size_t index = 0; index < intervals; ++index)
    {
        const double a = leftU + (rightU - leftU) *
            static_cast<double>(index) / intervals;
        const double b = leftU + (rightU - leftU) *
            static_cast<double>(index + 1) / intervals;
        const auto valueA = EvaluateAreaFieldBoundary(field, a, growth,
            plateau, false);
        const auto valueB = EvaluateAreaFieldBoundary(field, b, growth,
            plateau, false);
        const auto baselineB = EvaluateAreaFieldBoundary(field, b, growth,
            plateau, true);
        const auto baselineA = EvaluateAreaFieldBoundary(field, a, growth,
            plateau, true);
        const double twiceArea = std::abs(
            valueA.x * valueB.y - valueB.x * valueA.y +
            valueB.x * baselineB.y - baselineB.x * valueB.y +
            baselineB.x * baselineA.y - baselineA.x * baselineB.y +
            baselineA.x * valueA.y - valueA.x * baselineA.y);
        if (twiceArea > kAreaFieldEpsilon)
            result.push_back({valueA, valueB, baselineB, baselineA});
    }
    return result;
}

double BoundingBoxOverlap(const std::vector<TransitionPoint2D>& a,
    const std::vector<TransitionPoint2D>& b) noexcept
{
    if (a.empty() || b.empty()) return 0.0;
    const auto bounds = [](const std::vector<TransitionPoint2D>& points)
    {
        double left = points.front().x, right = left;
        double top = points.front().y, bottom = top;
        for (const auto point : points)
        {
            left = (std::min)(left, point.x); right = (std::max)(right, point.x);
            top = (std::min)(top, point.y); bottom = (std::max)(bottom, point.y);
        }
        return std::array<double, 4>{left, top, right, bottom};
    };
    const auto x = bounds(a);
    const auto y = bounds(b);
    const double overlap = (std::max)(0.0, (std::min)(x[2], y[2]) -
        (std::max)(x[0], y[0])) * (std::max)(0.0,
        (std::min)(x[3], y[3]) - (std::max)(x[1], y[1]));
    const double unionWidth = (std::max)(x[2], y[2]) -
        (std::min)(x[0], y[0]);
    const double unionHeight = (std::max)(x[3], y[3]) -
        (std::min)(x[1], y[1]);
    const double extent = unionWidth * unionHeight;
    return extent > 1.0e-12 ? (std::clamp)(overlap / extent, 0.0, 1.0) : 0.0;
}

CrossVisualTransitionFrame EvaluateCoherentCurveRegions(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& curveInput,
    const TransitionGeometryInput& regionInput, double growth,
    double reportedProgress, VisualTransitionStrategy strategy,
    const MotionPlan& motionPlan, bool reverseColors)
{
    CrossVisualTransitionFrame frame;
    frame.progress = reportedProgress;
    frame.strategy = strategy;
    if (curveInput.curve.size() < 2 || regionInput.elements.empty())
        return frame;

    const std::size_t samples = plan.spatialInteraction.sampleBudget;
    const auto field = BuildContinuousAreaField(curveInput, regionInput,
        samples);
    if (!field) return frame;

    const auto [separationStart, separationEnd] = SpatialWindow(
        plan.spatialInteraction, motionPlan.settings.profile);
    const double separation = Remap01(growth, separationStart, separationEnd);
    const double plateau = Remap01(growth,
        plan.spatialInteraction.ownershipStart,
        plan.spatialInteraction.ownershipEnd);
    std::vector<TransitionPoint2D> liveBoundary;
    liveBoundary.reserve(samples);
    for (std::size_t index = 0; index < samples; ++index)
    {
        const double u = static_cast<double>(index) / (samples - 1);
        const auto point = EvaluateAreaFieldBoundary(*field, u, growth,
            plateau, false);
        liveBoundary.push_back(point);
    }

    // Tessellate the paired scalar boundaries into ordered, non-overlapping
    // strips. Adjacent partitions share their ownership edge while separation
    // is zero; only the ownership mask opens target gaps. This avoids both a
    // self-intersecting mixed-sign ring and translucent envelope/branch
    // overdraw while keeping the presented result one coherent field.
    for (const auto& partition : field->partitions)
    {
        const std::size_t regionIndex = partition.elementIndex;
        for (auto& strip : BuildAreaFieldStrips(*field, partition, growth,
                 plateau, separation, samples))
        {
            const double targetWeight = reverseColors ? 1.0 - growth : growth;
            frame.elements.push_back({std::move(strip),
                reverseColors
                    ? MixColor(regionInput.elements[regionIndex].color,
                        curveInput.elements.front().color, targetWeight)
                    : MixColor(curveInput.elements.front().color,
                        regionInput.elements[regionIndex].color, targetWeight),
                1.0, true});
        }
    }

    // The visible curve is the value-side boundary of those same strips.
    // It fades only as exact target ownership becomes dominant.
    if (1.0 - separation > 1.0e-6)
        frame.elements.push_back({std::move(liveBoundary),
            curveInput.elements.front().color, 1.0 - separation, false});
    frame.valid = !frame.elements.empty();
    return frame;
}

CrossVisualTransitionFrame EvaluateRepresentationBridge(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double progress,
    VisualTransitionStrategy strategy, const MotionPlan& motionPlan)
{
    CrossVisualTransitionFrame frame;
    frame.strategy = strategy;
    frame.progress = (std::clamp)(progress, 0.0, 1.0);
    if (!plan.bridge.IsValid() || plan.bridge != motionPlan.bridge)
        return frame;
    if (!plan.spatialInteraction.IsValid() ||
        plan.spatialInteraction != motionPlan.spatialInteraction)
        return frame;
    if (frame.progress <= 0.0 || frame.progress >= 1.0)
    {
        AppendCrossfade(frame.elements,
            frame.progress <= 0.0 ? source : target, 1.0);
        frame.valid = !frame.elements.empty();
        return frame;
    }
    const bool compatibleStrategy =
        (plan.bridge.kind == RepresentationBridgeKind::Extrude &&
            (strategy == VisualTransitionStrategy::Expand ||
             strategy == VisualTransitionStrategy::DirectReassemble)) ||
        (plan.bridge.kind == RepresentationBridgeKind::Absorb &&
            (strategy == VisualTransitionStrategy::Collapse ||
             strategy == VisualTransitionStrategy::DirectReassemble)) ||
        (plan.bridge.kind == RepresentationBridgeKind::Fuse &&
            (strategy == VisualTransitionStrategy::RegionMorph ||
             strategy == VisualTransitionStrategy::DirectReassemble));
    if (!compatibleStrategy) return frame;

    if (plan.spatialInteraction.kind ==
            SpatialInteractionKind::CoherentExtrude &&
        plan.bridge.policy == RepresentationBridgePolicy::AreaCapableCurve)
    {
        const double growth = EvaluateTransitionMotion(motionPlan,
            frame.progress, 0).progress;
        auto coherent = EvaluateCoherentCurveRegions(plan, source, target,
            growth, frame.progress, strategy, motionPlan, false);
        if (coherent.valid) return coherent;
    }
    if (plan.spatialInteraction.kind ==
            SpatialInteractionKind::CoherentAbsorb &&
        target.curve.size() >= 2)
    {
        const double absorption = EvaluateTransitionMotion(motionPlan,
            frame.progress, 0).progress;
        auto coherent = EvaluateCoherentCurveRegions(plan, target, source,
            1.0 - absorption, frame.progress, strategy, motionPlan, true);
        if (coherent.valid) return coherent;
    }

    const std::size_t samples = plan.bridge.sampleBudget;
    for (std::size_t edgeIndex = 0;
        edgeIndex < plan.correspondence.edges.size(); ++edgeIndex)
    {
        const auto& edge = plan.correspondence.edges[edgeIndex];
        if (edge.sourceIndex >= source.elements.size() ||
            edge.targetIndex >= target.elements.size()) return {};
        const auto& from = source.elements[edge.sourceIndex];
        const auto& to = target.elements[edge.targetIndex];
        const auto motion = EvaluateTransitionMotion(motionPlan,
            frame.progress, edgeIndex, edge.weight);
        std::vector<TransitionPoint2D> a;
        std::vector<TransitionPoint2D> b;
        if (plan.bridge.kind == RepresentationBridgeKind::Extrude)
        {
            if (plan.bridge.policy == RepresentationBridgePolicy::AreaCapableCurve)
                a = CurveAreaSeed(source, edge.sourceIndex, edge.targetIndex,
                    target.elements.size(), samples);
            if (a.empty()) a = DegenerateBoundary(
                TransportStablePoint(from.anchor), samples);
            b = NormalizeClosedRing(to.boundary, samples);
            if (b.empty()) b = DegenerateBoundary(
                TransportStablePoint(to.anchor), samples);
        }
        else if (plan.bridge.kind == RepresentationBridgeKind::Absorb)
        {
            a = NormalizeClosedRing(from.boundary, samples);
            if (a.empty()) a = DegenerateBoundary(
                TransportStablePoint(from.anchor), samples);
            b = DegenerateBoundary(TransportStablePoint(to.anchor), samples);
        }
        else
        {
            a = NormalizeClosedRing(from.boundary, samples);
            b = NormalizeClosedRing(to.boundary, samples);
        }
        if (a.size() != samples || b.size() != samples) return {};

        TransitionDrawElement draw;
        draw.closed = true;
        draw.color = MixColor(from.color, to.color, motion.progress);
        const auto [separationStart, separationEnd] = SpatialWindow(
            plan.spatialInteraction, motionPlan.settings.profile);
        const double branchSeparation = Remap01(motion.progress,
            separationStart, separationEnd);
        if (plan.spatialInteraction.kind == SpatialInteractionKind::SpatialFuse &&
            plan.correspondence.sourceCount < plan.correspondence.targetCount)
        {
            std::size_t firstForSource = edgeIndex;
            for (std::size_t prior = 0; prior < edgeIndex; ++prior)
                if (plan.correspondence.edges[prior].sourceIndex ==
                    edge.sourceIndex)
                {
                    firstForSource = prior;
                    break;
                }
            if (firstForSource != edgeIndex)
                draw.opacity = branchSeparation;
        }
        draw.points.reserve(samples);
        const auto fromCenter = TransportStablePoint(from.anchor);
        const auto toCenter = TransportStablePoint(to.anchor);
        const double rawCenterDistance = (std::min)(1.0,
            std::hypot(toCenter.x - fromCenter.x, toCenter.y - fromCenter.y));
        // Formal transport stores geometry as floats. Quantizing this
        // presentation-only metric keeps Preview and reconstructed Formal
        // ownership timing identical without touching semantic geometry.
        const double centerDistance =
            std::round(rawCenterDistance * 1024.0) / 1024.0;
        const double overlap = std::round(BoundingBoxOverlap(a, b) * 1024.0) /
            1024.0;
        for (std::size_t pointIndex = 0; pointIndex < samples; ++pointIndex)
        {
            double local = motion.progress;
            if (plan.bridge.kind == RepresentationBridgeKind::Fuse)
            {
                // Local ownership advances in stable boundary order. The
                // centroid distance only changes bounded presentation timing;
                // semantic correspondence remains untouched.
                const double phase = static_cast<double>(pointIndex) / samples;
                const double delay = 0.12 * centerDistance *
                    (1.0 - 0.65 * overlap) * phase;
                local = (std::clamp)((motion.progress - delay) /
                    (1.0 - delay), 0.0, 1.0);
                if (plan.correspondence.sourceCount <
                    plan.correspondence.targetCount)
                    local *= branchSeparation;
                else if (plan.correspondence.sourceCount >
                    plan.correspondence.targetCount)
                    local = (std::max)(local,
                        Remap01(motion.progress,
                            plan.spatialInteraction.ownershipStart,
                            plan.spatialInteraction.ownershipEnd));
            }
            if (plan.bridge.kind == RepresentationBridgeKind::Absorb)
            {
                // Contract each Bar toward its authoritative value endpoint,
                // not its region centroid. Only then travel to the mapped
                // target anchor while the target curve is acquired below.
                constexpr double kAbsorbBoundary = 0.62;
                draw.points.push_back(local <= kAbsorbBoundary
                    ? Mix(a[pointIndex], fromCenter,
                        local / kAbsorbBoundary)
                    : Mix(fromCenter, b[pointIndex],
                        (local - kAbsorbBoundary) /
                            (1.0 - kAbsorbBoundary)));
            }
            else
                draw.points.push_back(Mix(a[pointIndex], b[pointIndex], local));
        }
        frame.elements.push_back(std::move(draw));
    }

    if (plan.bridge.kind == RepresentationBridgeKind::Extrude &&
        plan.bridge.policy == RepresentationBridgePolicy::AreaCapableCurve &&
        source.curve.size() >= 2)
    {
        const double opacity = (std::clamp)(1.0 - frame.progress / 0.45,
            0.0, 1.0);
        if (opacity > 0.0)
            frame.elements.push_back({source.curve,
                source.elements.front().color, opacity, false});
    }
    else if (plan.bridge.kind == RepresentationBridgeKind::Absorb &&
        target.curve.size() >= 2)
    {
        auto curve = ResampleTransitionPath(target.curve, samples, false);
        const std::size_t count = (std::clamp)(std::size_t{2} +
            static_cast<std::size_t>(std::floor(frame.progress *
                static_cast<double>(samples - 2))), std::size_t{2}, samples);
        curve.resize(count);
        frame.elements.push_back({std::move(curve),
            target.elements.front().color, frame.progress, false});
    }
    frame.valid = !frame.elements.empty();
    return frame;
}

VisualTransitionStrategy SelectRuntimeStrategy(
    const UniversalVisualTransitionPlan& plan) noexcept
{
    for (const auto strategy : {VisualTransitionStrategy::RegionMorph,
             VisualTransitionStrategy::CurveMorph,
             VisualTransitionStrategy::Collapse,
             VisualTransitionStrategy::Expand,
             VisualTransitionStrategy::Connect,
             VisualTransitionStrategy::Disconnect,
             VisualTransitionStrategy::PositionMorph,
             VisualTransitionStrategy::DirectReassemble,
             VisualTransitionStrategy::Crossfade})
        if (plan.Supports(strategy)) return strategy;
    return VisualTransitionStrategy::Crossfade;
}

void AppendCrossfade(std::vector<TransitionDrawElement>& output,
    const TransitionGeometryInput& input, double opacity)
{
    for (const auto& element : input.elements)
    {
        if (element.boundary.size() >= 3)
            output.push_back({element.boundary, element.color, opacity, true});
        else output.push_back({{element.anchor}, element.color, opacity, false});
    }
    if (input.curve.size() >= 2)
        output.push_back({input.curve,
            input.elements.empty() ? 0x003769B9u : input.elements.front().color,
            opacity, false});
}
}

bool TransitionGeometryInput::IsValid() const noexcept
{
    if (!capabilities.IsValid() || elements.size() !=
        capabilities.elementCount) return false;
    for (const auto& element : elements)
    {
        if (!Finite(element.anchor)) return false;
        for (const auto point : element.boundary)
            if (!Finite(point)) return false;
    }
    for (const auto point : curve) if (!Finite(point)) return false;
    return true;
}

std::vector<TransitionPoint2D> ResampleTransitionPath(
    const std::vector<TransitionPoint2D>& points, std::size_t sampleCount,
    bool closed)
{
    if (points.empty() || sampleCount == 0) return {};
    if (points.size() == 1) return std::vector<TransitionPoint2D>(
        sampleCount, points.front());
    const std::size_t segmentCount = closed ? points.size() : points.size() - 1;
    std::vector<double> cumulative(segmentCount + 1, 0.0);
    for (std::size_t index = 0; index < segmentCount; ++index)
    {
        const auto a = points[index];
        const auto b = points[(index + 1) % points.size()];
        cumulative[index + 1] = cumulative[index] +
            std::hypot(b.x - a.x, b.y - a.y);
    }
    const double length = cumulative.back();
    if (!std::isfinite(length) || length <= 1.0e-12)
        return std::vector<TransitionPoint2D>(sampleCount, points.front());
    std::vector<TransitionPoint2D> result;
    result.reserve(sampleCount);
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
    {
        const double fraction = closed
            ? static_cast<double>(sample) / sampleCount
            : (sampleCount == 1 ? 0.0 :
                static_cast<double>(sample) / (sampleCount - 1));
        const double distance = fraction * length;
        auto upper = std::upper_bound(cumulative.begin(), cumulative.end(),
            distance);
        std::size_t segment = upper == cumulative.begin() ? 0 :
            static_cast<std::size_t>(upper - cumulative.begin() - 1);
        segment = (std::min)(segment, segmentCount - 1);
        const double span = cumulative[segment + 1] - cumulative[segment];
        const double local = span <= 1.0e-12 ? 0.0 :
            (distance - cumulative[segment]) / span;
        result.push_back(Mix(points[segment],
            points[(segment + 1) % points.size()], local));
    }
    return result;
}

CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    VisualTransitionStrategy strategy)
{
    CrossVisualTransitionFrame frame;
    if (!plan.IsValid() || !source.IsValid() || !target.IsValid() ||
        !std::isfinite(easedProgress)) return frame;
    const double t = (std::clamp)(easedProgress, 0.0, 1.0);
    frame.progress = t;
    if (!plan.Supports(strategy)) return frame;
    frame.strategy = strategy;
    if (frame.strategy == VisualTransitionStrategy::Crossfade)
    {
        AppendCrossfade(frame.elements, source, 1.0 - t);
        AppendCrossfade(frame.elements, target, t);
        frame.valid = !frame.elements.empty();
        return frame;
    }

    if (frame.strategy == VisualTransitionStrategy::CurveMorph &&
        source.curve.size() >= 2 && target.curve.size() >= 2)
    {
        const std::size_t samples = (std::max)({source.curve.size(),
            target.curve.size(), std::size_t{32}});
        const auto a = ResampleTransitionPath(source.curve, samples, false);
        const auto b = ResampleTransitionPath(target.curve, samples, false);
        TransitionDrawElement curve;
        curve.color = MixColor(source.elements.front().color,
            target.elements.front().color, t);
        curve.points.reserve(samples);
        for (std::size_t index = 0; index < samples; ++index)
            curve.points.push_back(Mix(a[index], b[index], t));
        frame.elements.push_back(std::move(curve));
        frame.valid = true;
        return frame;
    }

    if (frame.strategy == VisualTransitionStrategy::Connect ||
        frame.strategy == VisualTransitionStrategy::Disconnect)
    {
        for (const auto& edge : plan.correspondence.edges)
        {
            if (edge.sourceIndex >= source.elements.size() ||
                edge.targetIndex >= target.elements.size()) return {};
            const auto& a = source.elements[edge.sourceIndex];
            const auto& b = target.elements[edge.targetIndex];
            frame.elements.push_back({{Mix(a.anchor, b.anchor, t)},
                MixColor(a.color, b.color, t), 1.0, false});
        }
        const auto& curveInput = frame.strategy ==
            VisualTransitionStrategy::Connect ? target : source;
        if (curveInput.curve.size() >= 2)
            frame.elements.push_back({curveInput.curve,
                curveInput.elements.front().color,
                frame.strategy == VisualTransitionStrategy::Connect
                    ? t : 1.0 - t, false});
        frame.valid = !frame.elements.empty();
        return frame;
    }

    constexpr std::size_t kBoundarySamples = 32;
    for (const auto& edge : plan.correspondence.edges)
    {
        if (edge.sourceIndex >= source.elements.size() ||
            edge.targetIndex >= target.elements.size()) return {};
        const auto& aElement = source.elements[edge.sourceIndex];
        const auto& bElement = target.elements[edge.targetIndex];
        TransitionDrawElement draw;
        draw.color = MixColor(aElement.color, bElement.color, t);
        if (frame.strategy == VisualTransitionStrategy::PositionMorph)
        {
            draw.points.push_back(Mix(aElement.anchor, bElement.anchor, t));
        }
        else
        {
            const auto aBoundary = aElement.boundary.size() >= 3
                ? ResampleTransitionPath(aElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(aElement.anchor, kBoundarySamples);
            const auto bBoundary = bElement.boundary.size() >= 3
                ? ResampleTransitionPath(bElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(bElement.anchor, kBoundarySamples);
            auto a = aBoundary;
            auto b = bBoundary;
            double local = t;
            if (frame.strategy == VisualTransitionStrategy::DirectReassemble)
            {
                if (t <= .5)
                {
                    const auto mappedAnchor = Mix(aElement.anchor,
                        bElement.anchor, t * 2.0);
                    b = DegenerateBoundary(mappedAnchor, kBoundarySamples);
                    local = t * 2.0;
                }
                else
                {
                    a = DegenerateBoundary(bElement.anchor, kBoundarySamples);
                    local = (t - .5) * 2.0;
                }
            }
            draw.closed = true;
            draw.points.reserve(kBoundarySamples);
            for (std::size_t index = 0; index < kBoundarySamples; ++index)
                draw.points.push_back(Mix(a[index], b[index], local));
        }
        frame.elements.push_back(std::move(draw));
    }
    frame.valid = !frame.elements.empty();
    return frame;
}

CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress,
    VisualTransitionStrategy strategy, const MotionPlan& motionPlan)
{
    if (!motionPlan.IsValid() || motionPlan.strategy != strategy)
        return {};
    if (motionPlan.bridge.kind != RepresentationBridgeKind::None)
    {
        auto bridged = EvaluateRepresentationBridge(plan, source, target,
            easedProgress, strategy, motionPlan);
        if (bridged.valid) return bridged;
        // Unsupported/degenerate bridge geometry must never blank a frame.
        // The pre-bridge stateless evaluator remains the deterministic safe
        // fallback and does not change correspondence or endpoint identity.
        return EvaluateCrossVisualTransition(plan, source, target,
            easedProgress, strategy);
    }
    if (easedProgress <= 0.0 || easedProgress >= 1.0 ||
        strategy == VisualTransitionStrategy::Crossfade)
        return EvaluateCrossVisualTransition(plan, source, target,
            easedProgress, strategy);

    CrossVisualTransitionFrame frame;
    if (!plan.IsValid() || !source.IsValid() || !target.IsValid() ||
        !std::isfinite(easedProgress) || !plan.Supports(strategy)) return frame;
    frame.progress = (std::clamp)(easedProgress, 0.0, 1.0);
    frame.strategy = strategy;

    const bool directionalPair = HasMotionHint(motionPlan.sourceHints.flags,
        VisualMotionHint::Directional) &&
        HasMotionHint(motionPlan.targetHints.flags,
            VisualMotionHint::Directional);
    if (strategy == VisualTransitionStrategy::CurveMorph &&
        source.curve.size() >= 2 && target.curve.size() >= 2)
    {
        const auto motion = EvaluateTransitionMotion(motionPlan,
            frame.progress, 0);
        const std::size_t samples = (std::max)({source.curve.size(),
            target.curve.size(), std::size_t{32}});
        const auto a = ResampleTransitionPath(source.curve, samples, false);
        const auto b = ResampleTransitionPath(target.curve, samples, false);
        TransitionDrawElement curve;
        curve.color = MixColor(source.elements.front().color,
            target.elements.front().color, motion.progress);
        curve.points.reserve(samples);
        for (std::size_t index = 0; index < samples; ++index)
            curve.points.push_back(directionalPair
                ? Mix(a[index], b[index], motion.progress)
                : MixWithArc(a[index], b[index], motion));
        frame.elements.push_back(std::move(curve));
        frame.valid = true;
        return frame;
    }

    if (strategy == VisualTransitionStrategy::Connect ||
        strategy == VisualTransitionStrategy::Disconnect)
    {
        double connectivity = 0.0;
        for (std::size_t index = 0;
            index < plan.correspondence.edges.size(); ++index)
        {
            const auto& edge = plan.correspondence.edges[index];
            if (edge.sourceIndex >= source.elements.size() ||
                edge.targetIndex >= target.elements.size()) return {};
            const auto motion = EvaluateTransitionMotion(motionPlan,
                frame.progress, index, edge.weight);
            connectivity += motion.progress;
            const auto& a = source.elements[edge.sourceIndex];
            const auto& b = target.elements[edge.targetIndex];
            const auto anchors = ResolveCoherentAnchors(plan, source, target,
                edge, motion.progress, motionPlan);
            frame.elements.push_back({{MixWithArc(anchors.first,
                    anchors.second, motion)},
                MixColor(a.color, b.color, motion.progress), 1.0, false});
        }
        if (!plan.correspondence.edges.empty())
            connectivity /= plan.correspondence.edges.size();
        const auto& curveInput = strategy == VisualTransitionStrategy::Connect
            ? target : source;
        if (curveInput.curve.size() >= 2)
        {
            constexpr std::size_t kConnectivitySamples = 64;
            auto curve = ResampleTransitionPath(curveInput.curve,
                kConnectivitySamples, false);
            const double visible = strategy == VisualTransitionStrategy::Connect
                ? connectivity : 1.0 - connectivity;
            const std::size_t visibleCount = (std::clamp)(
                std::size_t{2} + static_cast<std::size_t>(std::floor(
                    visible * (kConnectivitySamples - 2))),
                std::size_t{2}, kConnectivitySamples);
            curve.resize(visibleCount);
            frame.elements.push_back({std::move(curve),
                curveInput.elements.front().color, 1.0, false});
        }
        frame.valid = !frame.elements.empty();
        return frame;
    }

    constexpr std::size_t kBoundarySamples = 32;
    for (std::size_t edgeIndex = 0;
        edgeIndex < plan.correspondence.edges.size(); ++edgeIndex)
    {
        const auto& edge = plan.correspondence.edges[edgeIndex];
        if (edge.sourceIndex >= source.elements.size() ||
            edge.targetIndex >= target.elements.size()) return {};
        const auto motion = EvaluateTransitionMotion(motionPlan,
            frame.progress, edgeIndex, edge.weight);
        const auto& aElement = source.elements[edge.sourceIndex];
        const auto& bElement = target.elements[edge.targetIndex];
        TransitionDrawElement draw;
        draw.color = MixColor(aElement.color, bElement.color, motion.progress);
        if (strategy == VisualTransitionStrategy::PositionMorph)
        {
            const auto anchors = ResolveCoherentAnchors(plan, source, target,
                edge, motion.progress, motionPlan);
            draw.points.push_back(MixWithArc(anchors.first, anchors.second,
                motion));
        }
        else
        {
            auto a = aElement.boundary.size() >= 3
                ? ResampleTransitionPath(aElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(aElement.anchor, kBoundarySamples);
            auto b = bElement.boundary.size() >= 3
                ? ResampleTransitionPath(bElement.boundary,
                    kBoundarySamples, true)
                : DegenerateBoundary(bElement.anchor, kBoundarySamples);
            double local = motion.progress;
            if (strategy == VisualTransitionStrategy::DirectReassemble)
            {
                if (local <= .5)
                {
                    const auto mappedAnchor = MixWithArc(aElement.anchor,
                        bElement.anchor, {local * 2.0, motion.arcOffset});
                    b = DegenerateBoundary(mappedAnchor, kBoundarySamples);
                    local *= 2.0;
                }
                else
                {
                    a = DegenerateBoundary(bElement.anchor, kBoundarySamples);
                    local = (local - .5) * 2.0;
                }
            }
            const auto anchorMotion = MixWithArc(aElement.anchor,
                bElement.anchor, motion);
            const auto anchorLinear = Mix(aElement.anchor, bElement.anchor,
                motion.progress);
            const TransitionPoint2D offset{anchorMotion.x - anchorLinear.x,
                anchorMotion.y - anchorLinear.y};
            draw.closed = true;
            draw.points.reserve(kBoundarySamples);
            for (std::size_t index = 0; index < kBoundarySamples; ++index)
            {
                auto point = Mix(a[index], b[index], local);
                point.x += offset.x;
                point.y += offset.y;
                draw.points.push_back(point);
            }
        }
        frame.elements.push_back(std::move(draw));
    }
    frame.valid = !frame.elements.empty();
    return frame;
}

CrossVisualTransitionFrame EvaluateCrossVisualTransition(
    const UniversalVisualTransitionPlan& plan,
    const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, double easedProgress)
{
    return EvaluateCrossVisualTransition(plan, source, target,
        easedProgress, SelectRuntimeStrategy(plan));
}
}
