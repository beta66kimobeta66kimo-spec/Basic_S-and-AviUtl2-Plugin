#include "FunctionSampling.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <utility>

namespace FunctionSampling
{
namespace
{
using FunctionExpression::EvaluationError;

struct Sample
{
    double x = 0.0;
    double y = 0.0;
    bool valid = false;
    EvaluationError error = EvaluationError::None;
};

struct LeafInterval
{
    Sample left;
    Sample right;
    bool connect = false;
};

struct CandidateInterval
{
    double left = 0.0;
    double right = 0.0;
};

struct RefinementTask
{
    Sample left;
    Sample right;
    int depth = 0;
};

// Once an interval is already proven discontinuity-like, further binary
// subdivision is only locating the pole candidate.  Consuming the complete
// global sample budget on that one interval prevents later poles from ever
// reaching the typed asymptote analysis stage.  The dedicated refinement pass
// below performs the high-precision localization.
constexpr int kMaximumCandidateSubdivisionDepth = 6;

double SafeMidpoint(double left, double right) noexcept
{
    return left + (right - left) / 2.0;
}

bool Near(double left, double right, double absolute, double relative) noexcept
{
    return std::abs(left - right) <=
        absolute + relative * std::max({1.0, std::abs(left), std::abs(right)});
}

class Sampler
{
public:
    Sampler(const FunctionEvaluator& evaluator,
        const FunctionSamplingRequest& request, FunctionSampleResult& result)
        : evaluator_(evaluator), request_(request), result_(result) {}

    void Run()
    {
        const std::size_t intervalCount = request_.initialSampleCount - 1;
        std::vector<Sample> initial;
        initial.reserve(request_.initialSampleCount);
        for (std::size_t index = 0; index <= intervalCount; ++index)
        {
            const double fraction = static_cast<double>(index) /
                static_cast<double>(intervalCount);
            const double x = index == intervalCount ? request_.xMax :
                request_.xMin + (request_.xMax - request_.xMin) * fraction;
            initial.push_back(Evaluate(x));
        }

        std::deque<RefinementTask> pending;
        for (std::size_t index = 0; index < intervalCount; ++index)
            pending.push_back({initial[index], initial[index + 1], 0});

        // Breadth-first refinement gives every initial interval one stage of
        // attention before any single pole or high-curvature interval can
        // consume the remaining drawable-sampling budget.
        while (!pending.empty())
        {
            RefinementTask task = pending.front();
            pending.pop_front();
            ProcessRefinement(task, pending);
        }
        std::sort(leaves_.begin(), leaves_.end(),
            [](const LeafInterval& left, const LeafInterval& right)
            { return left.left.x < right.left.x; });
        BuildSegments();
        DetectVerticalAsymptotes();
        StabilizeVisibleBranchesAtVerticalAsymptotes();
        DetectHorizontalAsymptotes();
        result_.diagnostics.candidateIntervalCount = candidates_.size();
        result_.diagnostics.asymptoteCount = result_.geometry.asymptotes.size();
        result_.metadata.generatedSampleCount = cache_.size();
        result_.diagnostics.segmentCount = result_.geometry.segments.size();
    }

private:
    Sample Evaluate(double x)
    {
        const auto found = cache_.find(x);
        if (found != cache_.end()) return found->second;
        if (cache_.size() >= request_.maxSamples)
        {
            result_.diagnostics.hitMaxSamples = true;
            return {x, 0.0, false, EvaluationError::NonFiniteResult};
        }

        Sample sample;
        sample.x = x;
        ++result_.diagnostics.evaluationCount;
        if (request_.domainFilter && !request_.domainFilter(x))
        {
            sample.error = EvaluationError::DomainError;
        }
        else
        {
            const auto evaluated = evaluator_(x);
            sample.valid = evaluated.valid;
            sample.y = evaluated.value;
            sample.error = evaluated.error;
        }
        if (sample.valid)
        {
            ++result_.diagnostics.validPointCount;
        }
        else
        {
            ++result_.diagnostics.invalidPointCount;
            switch (sample.error)
            {
            case EvaluationError::DomainError: ++result_.diagnostics.domainErrorCount; break;
            case EvaluationError::DivisionByZero: ++result_.diagnostics.divisionByZeroCount; break;
            case EvaluationError::Overflow: ++result_.diagnostics.overflowCount; break;
            case EvaluationError::Underflow:
            case EvaluationError::NonFiniteResult: ++result_.diagnostics.nonFiniteCount; break;
            default: break;
            }
        }
        cache_.emplace(x, sample);
        return sample;
    }

    Sample EvaluateForAsymptoteAnalysis(double x) const
    {
        const auto cached = cache_.find(x);
        if (cached != cache_.end()) return cached->second;
        Sample sample;
        sample.x = x;
        if (request_.domainFilter && !request_.domainFilter(x))
        {
            sample.error = EvaluationError::DomainError;
            return sample;
        }
        const auto evaluated = evaluator_(x);
        sample.valid = evaluated.valid;
        sample.y = evaluated.value;
        sample.error = evaluated.error;
        return sample;
    }

    bool HasMidpointError(const Sample& left, const Sample& middle,
        const Sample& right) const noexcept
    {
        if (!left.valid || !middle.valid || !right.valid) return true;
        const double linear = left.y + (right.y - left.y) *
            ((middle.x - left.x) / (right.x - left.x));
        const double magnitude = std::max(
            {1.0, std::abs(left.y), std::abs(middle.y), std::abs(right.y)});
        const double threshold = request_.absoluteTolerance +
            request_.relativeTolerance * magnitude;
        return std::abs(middle.y - linear) > threshold;
    }

    bool IsSuspiciousDiscontinuity(const Sample& left, const Sample& middle,
        const Sample& right) const noexcept
    {
        if (!left.valid || !middle.valid || !right.valid) return true;
        const double edgeMagnitude = std::max({1.0, std::abs(left.y), std::abs(right.y)});
        const double midpointDeviation = std::abs(middle.y - (left.y + right.y) / 2.0);
        const bool explosiveMiddle = std::abs(middle.y) > edgeMagnitude *
            request_.discontinuityRelativeJump;
        const bool oppositeLargeSigns = std::signbit(left.y) != std::signbit(right.y) &&
            std::min(std::abs(left.y), std::abs(right.y)) >= request_.asymptoteMagnitude &&
            midpointDeviation > edgeMagnitude;
        const double leftSlope = std::abs((middle.y - left.y) / (middle.x - left.x));
        const double rightSlope = std::abs((right.y - middle.y) / (right.x - middle.x));
        const double slopeFloor = std::max(1.0, std::min(leftSlope, rightSlope));
        const bool slopeExplosion = std::max(leftSlope, rightSlope) >
            slopeFloor * request_.discontinuityRelativeJump &&
            std::max({std::abs(left.y), std::abs(middle.y), std::abs(right.y)}) >=
                request_.asymptoteMagnitude;
        return explosiveMiddle || oppositeLargeSigns || slopeExplosion;
    }

    void ProcessRefinement(const RefinementTask& task,
        std::deque<RefinementTask>& pending)
    {
        const Sample& left = task.left;
        const Sample& right = task.right;
        const int depth = task.depth;
        result_.metadata.maximumDepthVisited =
            std::max(result_.metadata.maximumDepthVisited, depth);
        const double middleX = SafeMidpoint(left.x, right.x);
        if (middleX == left.x || middleX == right.x)
        {
            leaves_.push_back({left, right, left.valid && right.valid});
            return;
        }
        const Sample middle = Evaluate(middleX);
        const bool allInvalid = !left.valid && !middle.valid && !right.valid;
        const bool suspicious = !allInvalid &&
            IsSuspiciousDiscontinuity(left, middle, right);
        const bool needsAccuracy = !allInvalid && request_.adaptiveEnabled &&
            HasMidpointError(left, middle, right);
        const bool localizedCandidate = suspicious && depth >=
            (std::min)(request_.maxRecursionDepth,
                kMaximumCandidateSubdivisionDepth);
        const bool refine = (suspicious || needsAccuracy) && !localizedCandidate;

        if (refine && depth < request_.maxRecursionDepth &&
            !result_.diagnostics.hitMaxSamples)
        {
            pending.push_back({left, middle, depth + 1});
            pending.push_back({middle, right, depth + 1});
            return;
        }
        if (refine && depth >= request_.maxRecursionDepth)
            result_.diagnostics.hitMaxDepth = true;

        const bool connect = left.valid && middle.valid && right.valid && !suspicious;
        leaves_.push_back({left, middle, connect});
        leaves_.push_back({middle, right, connect});
        if (!connect && !allInvalid) candidates_.push_back({left.x, right.x});
    }

    static void AppendPoint(FunctionCurveSegment& segment, const Sample& sample)
    {
        if (!sample.valid) return;
        if (!segment.points.empty() && segment.points.back().x == sample.x) return;
        segment.points.push_back({sample.x, sample.y});
    }

    void FinishSegment(FunctionCurveSegment& segment)
    {
        if (segment.points.size() >= 2)
            result_.geometry.segments.push_back(std::move(segment));
        segment = {};
    }

    void BuildSegments()
    {
        FunctionCurveSegment current;
        for (const auto& leaf : leaves_)
        {
            if (!leaf.left.valid)
                FinishSegment(current);
            else
                AppendPoint(current, leaf.left);

            if (leaf.connect && leaf.right.valid)
            {
                AppendPoint(current, leaf.right);
            }
            else
            {
                FinishSegment(current);
                if (leaf.right.valid) AppendPoint(current, leaf.right);
            }
        }
        FinishSegment(current);
    }

    std::optional<double> RefineVerticalLocation(CandidateInterval candidate)
    {
        double left = candidate.left;
        double right = candidate.right;
        Sample leftSample = EvaluateForAsymptoteAnalysis(left);
        Sample rightSample = EvaluateForAsymptoteAnalysis(right);
        for (int iteration = 0;
            iteration < request_.maxAsymptoteRefinementIterations; ++iteration)
        {
            const double middle = SafeMidpoint(left, right);
            if (middle == left || middle == right) break;
            const Sample middleSample = EvaluateForAsymptoteAnalysis(middle);

            if (leftSample.valid != rightSample.valid)
            {
                if (middleSample.valid == leftSample.valid)
                {
                    left = middle;
                    leftSample = middleSample;
                }
                else
                {
                    right = middle;
                    rightSample = middleSample;
                }
                continue;
            }

            if (!middleSample.valid) return middle;
            const double leftMagnitude = leftSample.valid ? std::abs(leftSample.y) :
                std::numeric_limits<double>::infinity();
            const double rightMagnitude = rightSample.valid ? std::abs(rightSample.y) :
                std::numeric_limits<double>::infinity();
            if (leftMagnitude > rightMagnitude)
            {
                right = middle;
                rightSample = middleSample;
            }
            else
            {
                left = middle;
                leftSample = middleSample;
            }
        }

        if (leftSample.valid && rightSample.valid && leftSample.y != 0.0 &&
            rightSample.y != 0.0 && std::signbit(leftSample.y) != std::signbit(rightSample.y))
        {
            const double reciprocalLeft = 1.0 / leftSample.y;
            const double reciprocalRight = 1.0 / rightSample.y;
            const double denominator = reciprocalRight - reciprocalLeft;
            if (denominator != 0.0)
            {
                const double estimate = left + (-reciprocalLeft / denominator) * (right - left);
                if (std::isfinite(estimate) && estimate >= candidate.left && estimate <= candidate.right)
                    return estimate;
            }
        }
        return SafeMidpoint(left, right);
    }

    bool HasDivergentApproach(double location, double span,
        FunctionAsymptoteConfidence& confidence)
    {
        bool anyDivergent = false;
        int strongestGrowth = 0;
        for (double direction : {-1.0, 1.0})
        {
            double previousMagnitude = -1.0;
            int growth = 0;
            double finalMagnitude = 0.0;
            int validCount = 0;
            for (int level = 4; level <= 24; level += 4)
            {
                const double distance = std::ldexp(span, -level);
                const Sample probe = EvaluateForAsymptoteAnalysis(
                    location + direction * distance);
                if (!probe.valid) continue;
                const double magnitude = std::abs(probe.y);
                if (previousMagnitude >= 0.0 && magnitude > previousMagnitude * 1.05) ++growth;
                previousMagnitude = magnitude;
                finalMagnitude = magnitude;
                ++validCount;
            }
            if (validCount >= 3 && growth >= 2 &&
                finalMagnitude >= request_.asymptoteMagnitude)
            {
                anyDivergent = true;
                strongestGrowth = std::max(strongestGrowth, growth);
            }
        }
        confidence = strongestGrowth >= 4 ? FunctionAsymptoteConfidence::High :
            strongestGrowth >= 3 ? FunctionAsymptoteConfidence::Medium :
            FunctionAsymptoteConfidence::Low;
        return anyDivergent;
    }

    void AddVertical(double value, FunctionAsymptoteConfidence confidence)
    {
        const double tolerance = std::max(request_.absoluteTolerance * 10.0,
            (request_.xMax - request_.xMin) * 1.0e-5);
        for (auto& asymptote : result_.geometry.asymptotes)
        {
            if (asymptote.kind == FunctionAsymptoteKind::Vertical &&
                std::abs(asymptote.value - value) <= tolerance)
            {
                asymptote.value = (asymptote.value + value) / 2.0;
                asymptote.confidence = std::max(asymptote.confidence, confidence);
                return;
            }
        }
        result_.geometry.asymptotes.push_back({FunctionAsymptoteKind::Vertical,
            value, FunctionAsymptoteDirection::NotApplicable, confidence});
    }

    void StabilizeVisibleBranchesAtVerticalAsymptotes()
    {
        // Once a pole has been independently confirmed, do not leave its
        // finite, rapidly diverging tail for the viewport clipper to turn into
        // a misleading near-vertical line.  The cutoff reuses the request's
        // analysis scale and is applied only next to a confirmed asymptote;
        // steep continuous curves are therefore untouched.
        const double domainSpan = request_.xMax - request_.xMin;
        const double neighborhood = domainSpan /
            static_cast<double>((std::max<std::size_t>)(
                request_.initialSampleCount - 1, 1)) * 2.0;
        for (auto& segment : result_.geometry.segments)
        {
            if (segment.points.size() < 3) continue;
            const FunctionAsymptote* nearest = nullptr;
            double nearestDistance = std::numeric_limits<double>::infinity();
            bool trimBack = false;
            for (const auto& asymptote : result_.geometry.asymptotes)
            {
                if (asymptote.kind != FunctionAsymptoteKind::Vertical) continue;
                const double backDistance = asymptote.value >=
                    segment.points.back().x ? asymptote.value -
                    segment.points.back().x :
                    std::numeric_limits<double>::infinity();
                const double frontDistance = asymptote.value <=
                    segment.points.front().x ? segment.points.front().x -
                    asymptote.value :
                    std::numeric_limits<double>::infinity();
                const double distance = (std::min)(backDistance, frontDistance);
                if (distance < nearestDistance)
                {
                    nearest = &asymptote;
                    nearestDistance = distance;
                    trimBack = backDistance <= frontDistance;
                }
            }
            if (!nearest || nearestDistance > neighborhood) continue;

            if (trimBack)
            {
                std::size_t keep = segment.points.size();
                while (keep > 2)
                {
                    const auto& near = segment.points[keep - 1];
                    if (std::abs(near.y) < request_.asymptoteMagnitude) break;
                    --keep;
                }
                segment.points.erase(segment.points.begin() + keep,
                    segment.points.end());
            }
            else
            {
                std::size_t first = 0;
                while (segment.points.size() - first > 2)
                {
                    const auto& near = segment.points[first];
                    if (std::abs(near.y) < request_.asymptoteMagnitude) break;
                    ++first;
                }
                segment.points.erase(segment.points.begin(),
                    segment.points.begin() + first);
            }
        }
        result_.geometry.segments.erase(std::remove_if(
            result_.geometry.segments.begin(), result_.geometry.segments.end(),
            [](const FunctionCurveSegment& segment)
            { return segment.points.size() < 2; }),
            result_.geometry.segments.end());
    }

    void DetectVerticalAsymptotes()
    {
        if (candidates_.empty()) return;
        std::sort(candidates_.begin(), candidates_.end(),
            [](const CandidateInterval& left, const CandidateInterval& right)
            {
                return left.left < right.left;
            });
        std::vector<CandidateInterval> merged;
        for (const auto candidate : candidates_)
        {
            if (!merged.empty() && candidate.left <= merged.back().right)
                merged.back().right = std::max(merged.back().right, candidate.right);
            else
                merged.push_back(candidate);
        }
        for (const auto candidate : merged)
        {
            const auto location = RefineVerticalLocation(candidate);
            if (!location || !std::isfinite(*location)) continue;
            FunctionAsymptoteConfidence confidence{};
            if (HasDivergentApproach(*location,
                std::max(candidate.right - candidate.left,
                    (request_.xMax - request_.xMin) * 1.0e-8), confidence))
                AddVertical(*location, confidence);
        }
    }

    std::optional<std::pair<double, FunctionAsymptoteConfidence>> ProbeTail(
        FunctionAsymptoteDirection direction)
    {
        const double sign = direction == FunctionAsymptoteDirection::PositiveInfinity ? 1.0 : -1.0;
        const double base = std::max({1.0, std::abs(request_.xMin), std::abs(request_.xMax)});
        std::vector<double> values;
        values.reserve(request_.horizontalTailProbeLevels);
        for (int level = 0; level < request_.horizontalTailProbeLevels; ++level)
        {
            const double x = sign * std::ldexp(base, level);
            const auto evaluated = evaluator_(x);
            if (!evaluated.valid || !std::isfinite(evaluated.value)) return std::nullopt;
            values.push_back(evaluated.value);
        }
        if (values.size() < 6) return std::nullopt;
        const auto [minimum, maximum] = std::minmax_element(values.begin(), values.end());
        const double convergenceTolerance = request_.absoluteTolerance * 10.0 +
            request_.relativeTolerance * std::max(1.0, std::abs(values.back()));
        if (*maximum - *minimum <= convergenceTolerance) return std::nullopt;

        const std::size_t count = values.size();
        for (std::size_t index = count - 4; index + 1 < count; ++index)
        {
            if (std::abs(values[index + 1] - values[index]) >=
                std::abs(values[index] - values[index - 1]) * 0.95)
                return std::nullopt;
        }

        auto Aitken = [](double a, double b, double c) -> std::optional<double>
        {
            const double denominator = c - 2.0 * b + a;
            if (denominator == 0.0) return std::nullopt;
            const double estimate = c - (c - b) * (c - b) / denominator;
            return std::isfinite(estimate) ? std::optional<double>(estimate) : std::nullopt;
        };
        const auto firstEstimate = Aitken(values[count - 4], values[count - 3], values[count - 2]);
        const auto secondEstimate = Aitken(values[count - 3], values[count - 2], values[count - 1]);
        if (!firstEstimate || !secondEstimate ||
            !Near(*firstEstimate, *secondEstimate,
                request_.absoluteTolerance * 20.0, request_.relativeTolerance * 4.0))
            return std::nullopt;
        const double limit = (*firstEstimate + *secondEstimate) / 2.0;
        if (!Near(values.back(), limit, request_.absoluteTolerance * 100.0,
            request_.relativeTolerance * 20.0)) return std::nullopt;
        const double finalDelta = std::abs(values[count - 1] - values[count - 2]);
        const double priorDelta = std::abs(values[count - 2] - values[count - 3]);
        const auto confidence = finalDelta <= priorDelta * 0.6 ?
            FunctionAsymptoteConfidence::High : FunctionAsymptoteConfidence::Medium;
        return std::pair{limit, confidence};
    }

    void DetectHorizontalAsymptotes()
    {
        const auto positive = ProbeTail(FunctionAsymptoteDirection::PositiveInfinity);
        const auto negative = ProbeTail(FunctionAsymptoteDirection::NegativeInfinity);
        if (positive && negative && Near(positive->first, negative->first,
            request_.absoluteTolerance * 20.0, request_.relativeTolerance * 4.0))
        {
            result_.geometry.asymptotes.push_back({FunctionAsymptoteKind::Horizontal,
                (positive->first + negative->first) / 2.0,
                FunctionAsymptoteDirection::Both,
                std::max(positive->second, negative->second)});
            return;
        }
        if (positive)
            result_.geometry.asymptotes.push_back({FunctionAsymptoteKind::Horizontal,
                positive->first, FunctionAsymptoteDirection::PositiveInfinity,
                positive->second});
        if (negative)
            result_.geometry.asymptotes.push_back({FunctionAsymptoteKind::Horizontal,
                negative->first, FunctionAsymptoteDirection::NegativeInfinity,
                negative->second});
    }

    const FunctionEvaluator& evaluator_;
    const FunctionSamplingRequest& request_;
    FunctionSampleResult& result_;
    std::map<double, Sample> cache_;
    std::vector<LeafInterval> leaves_;
    std::vector<CandidateInterval> candidates_;
};
}

bool IsValidFunctionSamplingRequest(const FunctionSamplingRequest& request) noexcept
{
    return std::isfinite(request.xMin) && std::isfinite(request.xMax) &&
        request.xMin < request.xMax && request.initialSampleCount >= 2 &&
        request.maxSamples >= request.initialSampleCount && request.maxSamples <= 1000000 &&
        request.maxRecursionDepth >= 0 && request.maxRecursionDepth <= 32 &&
        std::isfinite(request.absoluteTolerance) && request.absoluteTolerance >= 0.0 &&
        std::isfinite(request.relativeTolerance) && request.relativeTolerance >= 0.0 &&
        std::isfinite(request.discontinuityRelativeJump) &&
        request.discontinuityRelativeJump > 1.0 &&
        std::isfinite(request.asymptoteMagnitude) && request.asymptoteMagnitude > 0.0 &&
        request.maxAsymptoteRefinementIterations > 0 &&
        request.maxAsymptoteRefinementIterations <= 128 &&
        request.horizontalTailProbeLevels >= 6 && request.horizontalTailProbeLevels <= 20;
}

FunctionSampleResult SampleFunction(const FunctionExpression::ExpressionAst& expression,
    const FunctionSamplingRequest& request)
{
    if (!expression) return {};
    return SampleFunctionEvaluator([&expression](double x)
        { return FunctionExpression::EvaluateExpression(expression, x); }, request);
}

FunctionSampleResult SampleFunctionEvaluator(const FunctionEvaluator& evaluator,
    const FunctionSamplingRequest& request)
{
    FunctionSampleResult result;
    result.metadata.xMin = request.xMin;
    result.metadata.xMax = request.xMax;
    result.metadata.requestedInitialSampleCount = request.initialSampleCount;
    result.metadata.adaptiveEnabled = request.adaptiveEnabled;
    if (!evaluator || !IsValidFunctionSamplingRequest(request)) return result;
    result.requestValid = true;
    Sampler(evaluator, request, result).Run();
    return result;
}
}
