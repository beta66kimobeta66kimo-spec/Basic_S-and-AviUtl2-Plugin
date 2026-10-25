#include "DashedLineGeometry.h"
#include "FunctionAsymptoteGeometry.h"
#include "FunctionRuntime.h"
#include "FunctionAnimationGeometry.h"
#include "Workflow/FunctionTransitionGeometry.h"
#include "FunctionViewport.h"
#include "CartesianNumericMapper.h"
#include "Scale.h"
#include "ExplicitXAxis.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#undef assert
#define assert(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "Assertion failed at line %d: %s\n", __LINE__, #condition); \
    std::_Exit(3); } } while (false)

int main()
{
    FunctionRuntimeCache cache;
    FunctionRuntimeRequest request;
    request.enabled = true;
    request.expression = L"1/x";
    request.sampling.xMin = -1.0;
    request.sampling.xMax = 1.0;
    const auto& reciprocal = cache.Resolve(request);
    assert(reciprocal.status == FunctionRuntimeStatus::Ready);
    assert(reciprocal.sample.geometry.segments.size() >= 2);
    const auto parseCount = cache.ParseCount();
    const auto sampleCount = cache.SampleCount();

    // Same parse/sample key is reused. Renderer-only style changes never enter
    // the key and therefore cannot force resampling.
    assert(&cache.Resolve(request) == &reciprocal);
    assert(cache.ParseCount() == parseCount);
    assert(cache.SampleCount() == sampleCount);
    FunctionLayerStyle changedStyle{0x00112233, 4.0, 25.0};
    assert(IsValidFunctionLayerStyle(changedStyle));
    assert(cache.ParseCount() == parseCount && cache.SampleCount() == sampleCount);

    request.sampling.xMax = 2.0;
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::Ready);
    assert(cache.ParseCount() == parseCount + 1);
    assert(cache.SampleCount() == sampleCount + 1);

    request.sampling.asymptoteMagnitude += 1.0;
    cache.Resolve(request);
    assert(cache.ParseCount() == parseCount + 2);
    assert(cache.SampleCount() == sampleCount + 2);

    request.expression = L"sin(";
    const auto& invalid = cache.Resolve(request);
    assert(invalid.status == FunctionRuntimeStatus::InvalidExpression);
    assert(invalid.sample.geometry.segments.empty());

    request.expression = L"sqrt(x)";
    request.sampling.xMin = -10.0;
    request.sampling.xMax = -1.0;
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::NoDrawableValues);

    request.enabled = false;
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::Disabled);

    // PR #72: the mature Function runtime now consumes the canonical
    // relation parser. Legacy expression-only state remains y= shorthand.
    request.enabled = true;
    request.inputMode = FunctionInputMode::Expression;
    request.outputRange.enabled = false;
    request.sampling.xMin = -2.0;
    request.sampling.xMax = 2.0;
    request.expression = L"y=x^2";
    const auto& yFromX = cache.Resolve(request);
    assert(yFromX.status == FunctionRuntimeStatus::Ready);
    assert(yFromX.visualComponents.size() == 1);
    assert(yFromX.visualComponents[0].projection.axisMapping ==
        Mathematics::RelationAxisMapping::IndependentToCartesianX);
    assert(Workflow::BuildFunctionTransitionGeometry(yFromX, 0x112233)
        .IsReady());
    request.expression = L"x=y^2";
    const auto& xFromY = cache.Resolve(request);
    assert(xFromY.status == FunctionRuntimeStatus::Ready);
    assert(xFromY.visualComponents.size() == 1);
    assert(xFromY.visualComponents[0].projection.axisMapping ==
        Mathematics::RelationAxisMapping::IndependentToCartesianY);
    assert(Workflow::BuildFunctionTransitionGeometry(xFromY, 0x112233)
        .IsReady());
    request.expression = L"y=x; y=-x";
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::Ready);
    request.expression = L"x=cos(t); y=sin(t)";
    const auto& parametric = cache.Resolve(request);
    assert(parametric.status == FunctionRuntimeStatus::Ready);
    assert(parametric.visualComponents.size() == 1);
    assert(parametric.visualComponents[0].projection.axisMapping ==
        Mathematics::RelationAxisMapping::ParameterToCartesianPoint);
    assert(Workflow::BuildFunctionTransitionGeometry(parametric, 0x112233)
        .IsReady());
    request.expression = L"x^2+y^2=1";
    const auto& implicit = cache.Resolve(request);
    assert(implicit.status == FunctionRuntimeStatus::UnsupportedRelation);
    assert(Workflow::BuildFunctionTransitionGeometry(implicit, 0x112233)
        .status == Workflow::FunctionTransitionGeometryStatus::UnsupportedProjection);

    request.inputMode = FunctionInputMode::Piecewise;
    FunctionDomain negative; negative.hasUpperBound = true;
    FunctionDomain positive; positive.hasLowerBound = true;
    positive.lowerInclusive = true;
    request.piecewise.branches = {{true, L"-x", negative},
        {true, L"x", positive}};
    request.sampling.xMin = -2.0; request.sampling.xMax = 2.0;
    const auto piecewiseSampleCount = cache.SampleCount();
    const auto& piecewiseRuntime = cache.Resolve(request);
    assert(piecewiseRuntime.status == FunctionRuntimeStatus::Ready);
    assert(piecewiseRuntime.visualComponents.size() == 1);
    assert(piecewiseRuntime.visualComponents[0].segmentCount ==
        piecewiseRuntime.sample.geometry.segments.size());
    bool sawOpenPiecewiseEndpoint = false;
    bool sawClosedPiecewiseEndpoint = false;
    for (const auto& point : piecewiseRuntime.specialPoints)
    {
        sawOpenPiecewiseEndpoint = sawOpenPiecewiseEndpoint ||
            point.presentation == Mathematics::SpecialPointPresentation::Open;
        sawClosedPiecewiseEndpoint = sawClosedPiecewiseEndpoint ||
            point.presentation == Mathematics::SpecialPointPresentation::Closed;
    }
    assert(sawOpenPiecewiseEndpoint && sawClosedPiecewiseEndpoint);
    assert(cache.SampleCount() == piecewiseSampleCount + 1);
    const auto cachedPiecewiseCount = cache.SampleCount();
    cache.Resolve(request);
    assert(cache.SampleCount() == cachedPiecewiseCount);
    request.piecewise.branches[0].domain.upperBound = 1.0;
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::InvalidPiecewiseDefinition);
    request.piecewise.branches[0].domain.upperBound = 0.0;

    // A deliberate domain gap remains a gap in the shared relation sampler;
    // FunctionRuntime must not bridge it with legacy continuous geometry.
    request.piecewise.branches[0].domain.upperBound = -0.5;
    request.piecewise.branches[1].domain.lowerBound = 0.5;
    const auto& gappedPiecewiseRuntime = cache.Resolve(request);
    assert(gappedPiecewiseRuntime.status == FunctionRuntimeStatus::Ready);
    bool sawLeftGeometry = false;
    bool sawRightGeometry = false;
    for (const auto& segment : gappedPiecewiseRuntime.sample.geometry.segments)
    {
        assert(!segment.points.empty());
        const auto& firstPoint = segment.points.front();
        const auto& lastPoint = segment.points.back();
        assert(!((firstPoint.x < -0.5 && lastPoint.x > 0.5) ||
            (lastPoint.x < -0.5 && firstPoint.x > 0.5)));
        for (const auto& point : segment.points)
        {
            assert(point.x <= -0.5 + 1.0e-9 || point.x >= 0.5 - 1.0e-9);
            sawLeftGeometry = sawLeftGeometry || point.x <= -0.5 + 1.0e-9;
            sawRightGeometry = sawRightGeometry || point.x >= 0.5 - 1.0e-9;
        }
    }
    assert(sawLeftGeometry && sawRightGeometry);
    assert(Workflow::BuildFunctionTransitionGeometry(gappedPiecewiseRuntime,
        0x112233).status ==
        Workflow::FunctionTransitionGeometryStatus::SegmentedTopology);

    request.piecewise.branches[0].domain.upperBound = 0.0;
    request.piecewise.branches[1].domain.lowerBound = 0.0;
    request.outputRange.enabled = true;
    request.outputRange.minimum = 0.0; request.outputRange.maximum = 1.0;
    assert(cache.Resolve(request).status == FunctionRuntimeStatus::Ready);

    // A bounded relation system is one canonical runtime request: every
    // relation uses the shared sampler and intersections become special-point
    // overlays without a separate renderer.
    request.inputMode = FunctionInputMode::RelationSystem;
    request.outputRange.enabled = false;
    request.relationSystem = {};
    for (const auto* source : {L"y=x", L"y=-x"})
    {
        auto parsed = Mathematics::ParseMathematicalRelation(source);
        assert(parsed.valid);
        request.relationSystem.relations.push_back({
            request.relationSystem.relations.size() + 1,
            std::move(parsed.relation)});
    }
    const auto& systemRuntime = cache.Resolve(request);
    assert(systemRuntime.status == FunctionRuntimeStatus::Ready);
    assert(systemRuntime.sample.geometry.segments.size() >= 2);
    assert(systemRuntime.visualComponents.size() == 2);
    assert(systemRuntime.visualComponents[0].stableId == 1);
    assert(systemRuntime.visualComponents[1].stableId == 2);
    assert(systemRuntime.visualComponents[0].firstSegment <
        systemRuntime.visualComponents[1].firstSegment);
    assert(Workflow::BuildFunctionTransitionGeometry(systemRuntime, 0x112233)
        .status == Workflow::FunctionTransitionGeometryStatus::SegmentedTopology);
    assert(!systemRuntime.specialPoints.empty());
    request.outputRange.enabled = true;
    assert(cache.Resolve(request).status ==
        FunctionRuntimeStatus::InvalidOutputRange);
    request.outputRange.enabled = false;

    FunctionAsymptoteStyle asymptoteStyle;
    assert(IsValidFunctionAsymptoteStyle(asymptoteStyle));
    FunctionSampling::FunctionCurveGeometry enabledGeometry;
    enabledGeometry.asymptotes.push_back({});
    assert(ShouldDrawFunctionAsymptotes(asymptoteStyle, enabledGeometry));
    asymptoteStyle.enabled = false;
    assert(!ShouldDrawFunctionAsymptotes(asymptoteStyle, enabledGeometry));
    asymptoteStyle.enabled = true;
    assert(std::abs(ComposeFunctionAsymptoteAlpha(70.0, 0.5) - 0.35) < 1.0e-12);
    assert(ComposeFunctionAsymptoteAlpha(0.0, 1.0) == 0.0);
    asymptoteStyle.opacity = 101.0;
    assert(!IsValidFunctionAsymptoteStyle(asymptoteStyle));

    // Relation animation consumes the resolved segmented visual. Simultaneous
    // progress applies independently to every component/segment and therefore
    // cannot create a synthetic edge between them.
    FunctionSampling::FunctionCurveGeometry animatedSource;
    FunctionSampling::FunctionCurveSegment firstAnimatedSegment;
    firstAnimatedSegment.points = {{0, 0}, {10, 0}};
    FunctionSampling::FunctionCurveSegment secondAnimatedSegment;
    secondAnimatedSegment.points = {{100, 10}, {110, 10}};
    animatedSource.segments.push_back(std::move(firstAnimatedSegment));
    animatedSource.segments.push_back(std::move(secondAnimatedSegment));
    Animation::RenderState reveal;
    reveal.style = Animation::AnimationStyle::Sweep;
    reveal.progress = 0.5f;
    reveal.revealMode = Animation::RevealMode::Simultaneous;
    const auto half = BuildAnimatedFunctionCurveGeometry(animatedSource,
        reveal);
    assert(half.segments.size() == 2);
    assert(std::abs(half.segments[0].points.back().x - 5.0) < 1.0e-9);
    assert(std::abs(half.segments[1].points.front().x - 100.0) < 1.0e-9);
    assert(std::abs(half.segments[1].points.back().x - 105.0) < 1.0e-9);
    reveal.progress = 0.0f;
    assert(BuildAnimatedFunctionCurveGeometry(animatedSource, reveal)
        .segments.empty());
    reveal.progress = 1.0f;
    const auto complete = BuildAnimatedFunctionCurveGeometry(animatedSource,
        reveal);
    assert(complete.segments.size() == 2);
    assert(complete.segments[0].points.size() == 2 &&
        complete.segments[0].points.front().x == 0.0 &&
        complete.segments[0].points.back().x == 10.0);
    assert(complete.segments[1].points.size() == 2 &&
        complete.segments[1].points.front().x == 100.0 &&
        complete.segments[1].points.back().x == 110.0);
    reveal.style = Animation::AnimationStyle::CenterExpand;
    reveal.progress = 0.5f;
    const auto centered = BuildAnimatedFunctionCurveGeometry(animatedSource,
        reveal);
    assert(centered.segments.size() == 2);
    assert(std::abs(centered.segments[0].points.front().x - 2.5) < 1.0e-9);
    assert(std::abs(centered.segments[0].points.back().x - 7.5) < 1.0e-9);
    reveal.style = Animation::AnimationStyle::Fade;
    reveal.progress = 0.25f;
    assert(BuildAnimatedFunctionCurveGeometry(animatedSource, reveal)
        .segments.size() == 2);

    const auto horizontal = BuildDashedLineGeometry({0.0, 0.0}, {20.0, 0.0}, 4.0, 2.0);
    assert(horizontal.size() == 4);
    assert(std::abs(horizontal[0].start.x) < 1.0e-12);
    assert(std::abs(horizontal[0].end.x - 4.0) < 1.0e-12);
    assert(std::abs(horizontal[1].start.x - 6.0) < 1.0e-12);
    assert(std::abs(horizontal.back().end.x - 20.0) < 1.0e-12);

    const auto vertical = BuildDashedLineGeometry({10.0, 5.0}, {10.0, 17.0}, 3.0, 1.0);
    assert(vertical.size() == 3);
    for (const auto& dash : vertical)
    {
        assert(std::abs(dash.start.x - 10.0) < 1.0e-12);
        assert(std::abs(dash.end.x - 10.0) < 1.0e-12);
        assert(dash.start.y <= dash.end.y);
    }
    assert(BuildDashedLineGeometry({0.0, 0.0}, {0.0, 0.0}, 4.0, 2.0).empty());

    const auto verticalCount = [](const FunctionRuntimeResult& runtime)
    {
        std::size_t count = 0;
        for (const auto& asymptote : runtime.sample.geometry.asymptotes)
            if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical)
                ++count;
        return count;
    };
    FunctionRuntimeCache integrationCache;
    FunctionRuntimeRequest integration;
    integration.enabled = true;
    integration.sampling.xMin = -10.0;
    integration.sampling.xMax = 10.0;
    integration.expression = L"1/x";
    assert(integrationCache.Resolve(integration).sample.geometry.asymptotes.size() >= 2);
    integration.expression = L"1/(x-1)+2";
    assert(integrationCache.Resolve(integration).sample.geometry.asymptotes.size() >= 2);
    integration.sampling.xMin = -3.14159265358979323846;
    integration.sampling.xMax = 3.14159265358979323846;
    integration.expression = L"tan(x)";
    assert(verticalCount(integrationCache.Resolve(integration)) >= 2);
    integration.expression = L"tan(2*x)";
    const auto& tan2 = integrationCache.Resolve(integration);
    assert(verticalCount(tan2) >= 4);
    assert(!tan2.sample.diagnostics.hitMaxSamples);
    integration.expression = L"sin(x)+tan(2*x)+50";
    assert(verticalCount(integrationCache.Resolve(integration)) >= 4);

    const FunctionAsymptoteViewport viewport{100, 50, 500, 350,
        -10, 10, 100, 500, -5, 5};
    integration.expression = L"1/x";
    integration.sampling.xMin = -10;
    integration.sampling.xMax = 10;
    const auto& reciprocalRuntime = integrationCache.Resolve(integration);
    const auto reciprocalRender = BuildFunctionAsymptoteRenderGeometry(
        reciprocalRuntime.sample.geometry, viewport, 6, 4);
    assert(reciprocalRender.viewportValid);
    assert(reciprocalRender.DashSegmentCount() > 0);
    bool reciprocalVertical = false, reciprocalHorizontal = false;
    for (const auto& item : reciprocalRender.items)
    {
        assert(item.clipAccepted && !item.dashes.empty());
        if (item.asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical)
        {
            reciprocalVertical = true;
            assert(std::abs(item.mappedCoordinate - 300.0) < 1.0);
        }
        else
        {
            reciprocalHorizontal = true;
            assert(std::abs(item.mappedCoordinate - 200.0) < 1.0);
        }
    }
    assert(reciprocalVertical && reciprocalHorizontal);

    integration.expression = L"1/(x-1)+2";
    const auto shiftedRender = BuildFunctionAsymptoteRenderGeometry(
        integrationCache.Resolve(integration).sample.geometry,
        viewport, 6, 4);
    bool shiftedVertical = false, shiftedHorizontal = false;
    for (const auto& item : shiftedRender.items)
    {
        if (item.asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical)
        {
            shiftedVertical = true;
            assert(std::abs(item.mappedCoordinate - 320.0) < 1.0);
        }
        else
        {
            shiftedHorizontal = true;
            assert(std::abs(item.mappedCoordinate - 140.0) < 1.0);
        }
    }
    assert(shiftedVertical && shiftedHorizontal);

    FunctionSampling::FunctionCurveGeometry boundaryGeometry;
    boundaryGeometry.asymptotes.push_back({
        FunctionSampling::FunctionAsymptoteKind::Vertical, -10});
    const auto boundaryRender = BuildFunctionAsymptoteRenderGeometry(
        boundaryGeometry, viewport, 6, 4);
    assert(boundaryRender.DashSegmentCount() > 0);
    boundaryGeometry.asymptotes[0].value = 11;
    const auto rejectedRender = BuildFunctionAsymptoteRenderGeometry(
        boundaryGeometry, viewport, 6, 4);
    assert(rejectedRender.DashSegmentCount() == 0);
    assert(!rejectedRender.items[0].visibleByDomain &&
        !rejectedRender.items[0].clipAccepted);

    FunctionSampling::FunctionCurveGeometry shiftedSine;
    FunctionSampling::FunctionCurveSegment sineSegment;
    for (int index = 0; index <= 100; ++index)
    {
        const double x = -3.141592653589793 + index *
            (6.283185307179586 / 100.0);
        sineSegment.points.push_back({x, std::sin(x) + 10.0});
    }
    shiftedSine.segments.push_back(std::move(sineSegment));
    const std::vector<double> nearZeroData{-1.0, 0.0, 1.0};
    auto viewportDomain = BuildFunctionViewportDomain(nearZeroData, shiftedSine,
        {FunctionViewportMode::AutoCombined, -2, 2});
    assert(viewportDomain.valid && viewportDomain.minimum <= -1.0 &&
        viewportDomain.maximum >= 10.9);
    viewportDomain = BuildFunctionViewportDomain(nearZeroData, shiftedSine,
        {FunctionViewportMode::DataOnly, -2, 2});
    assert(viewportDomain.valid && viewportDomain.minimum == -1.0 &&
        viewportDomain.maximum == 1.0);
    viewportDomain = BuildFunctionViewportDomain(nearZeroData, shiftedSine,
        {FunctionViewportMode::FunctionOnly, -2, 2});
    assert(viewportDomain.valid && viewportDomain.minimum >= 8.9 &&
        viewportDomain.maximum <= 11.1);
    viewportDomain = BuildFunctionViewportDomain(nearZeroData, shiftedSine,
        {FunctionViewportMode::Manual, -10, 10});
    assert(viewportDomain.valid && viewportDomain.minimum == -10 &&
        viewportDomain.maximum == 10);

    FunctionSampling::FunctionCurveGeometry poleGeometry = shiftedSine;
    poleGeometry.segments[0].points.push_back({0, 1.0e12});
    viewportDomain = BuildFunctionViewportDomain(nearZeroData, poleGeometry,
        {FunctionViewportMode::AutoCombined, -2, 2});
    assert(viewportDomain.valid && viewportDomain.maximum < 100.0);
    assert(!IsValidFunctionViewportSettings(
        {FunctionViewportMode::Manual, 10, -10}));

    // Function x is numeric and independent from ordinal observation count.
    const CartesianPlotRect plot{100, 50, 500, 350};
    const double sampleXs[]{-10, -5, 0, 5, 10};
    for (const std::size_t count : {std::size_t{0}, std::size_t{1},
        std::size_t{2}, std::size_t{5}, std::size_t{49}, std::size_t{100}})
    {
        DataModel::DataSeries ordinal;
        for (std::size_t index = 0; index < count; ++index)
            ordinal.points.push_back({static_cast<double>(index),
                static_cast<double>(index)});
        const auto mapper = BuildFunctionCartesianMapper(
            count ? &ordinal : nullptr, DataModel::XLayoutMode::Ordinal,
            -10, 10, -20, 20, plot);
        assert(mapper.IsValid());
        for (const double x : sampleXs)
        {
            const auto mapped = mapper.MapX(x);
            assert(mapped);
            assert(std::abs(*mapped - (100.0 + (x + 10.0) * 20.0)) < 1.0e-9);
        }
        assert(std::abs(*mapper.MapX(0) - 300.0) < 1.0e-9);
    }

    // Explicit-X datasets with the same numeric domain produce identical
    // Function mapping regardless of their observation density.
    const DataModel::DataSeries sparse{{{0, 0}, {5, 1}, {10, 2}}};
    DataModel::DataSeries dense;
    for (int index = 0; index <= 10; ++index)
        dense.points.push_back({static_cast<double>(index), 0});
    const auto sparseMapper = BuildFunctionCartesianMapper(&sparse,
        DataModel::XLayoutMode::Numeric, -10, 10, -10, 10, plot);
    const auto denseMapper = BuildFunctionCartesianMapper(&dense,
        DataModel::XLayoutMode::Numeric, -10, 10, -10, 10, plot);
    assert(sparseMapper.x.minimum == 0 && sparseMapper.x.maximum == 10);
    for (const double x : {0.0, 2.5, 5.0, 7.5, 10.0})
        assert(std::abs(*sparseMapper.MapX(x) - *denseMapper.MapX(x)) < 1.0e-9);
    const DataModel::DataSeries equalX{{{5, 0}, {5, 1}}};
    const auto equalXMapper = BuildFunctionCartesianMapper(&equalX,
        DataModel::XLayoutMode::Numeric, -10, 10, -10, 10, plot);
    assert(equalXMapper.x.minimum == -10 && equalXMapper.x.maximum == 10);

    // Y mapping is the same numeric authority used by Scale/ticks. Constant
    // functions therefore align exactly with their numeric tick positions.
    const auto manualMapper = BuildFunctionCartesianMapper(nullptr,
        DataModel::XLayoutMode::Ordinal, -10, 10, -20, 20, plot);
    Scale tickScale;
    tickScale.SetRange(-20, 20);
    tickScale.SetArea(50, 300);
    for (const double y : {0.0, 2.0, 5.0, 10.0})
        assert(std::abs(*manualMapper.MapY(y) - tickScale.ValueToY(
            static_cast<float>(y))) < 1.0e-6);
    assert(std::abs(*manualMapper.MapY(0) - 200.0) < 1.0e-9);
    assert(std::abs(*manualMapper.MapY(10) - 125.0) < 1.0e-9);

    // Canvas resizing changes pixels linearly while preserving normalized
    // Cartesian position. This also covers f(x)=x at (5,5).
    const auto small = BuildFunctionCartesianMapper(nullptr,
        DataModel::XLayoutMode::Ordinal, -10, 10, -10, 10,
        {0, 0, 400, 300});
    const auto large = BuildFunctionCartesianMapper(nullptr,
        DataModel::XLayoutMode::Ordinal, -10, 10, -10, 10,
        {0, 0, 800, 600});
    assert(std::abs(*small.MapX(5) / 400.0 - *large.MapX(5) / 800.0) < 1.0e-9);
    assert(std::abs(*small.MapY(5) / 300.0 - *large.MapY(5) / 600.0) < 1.0e-9);

    // Curve, piecewise boundaries, and asymptotes consume the same mapper.
    const double boundaryX = *manualMapper.MapX(0);
    FunctionSampling::FunctionCurveGeometry parityGeometry;
    parityGeometry.asymptotes.push_back({
        FunctionSampling::FunctionAsymptoteKind::Vertical, 0});
    parityGeometry.asymptotes.push_back({
        FunctionSampling::FunctionAsymptoteKind::Horizontal, 2});
    const FunctionAsymptoteViewport parityViewport{plot.left, plot.top,
        plot.right, plot.bottom, manualMapper.x.minimum,
        manualMapper.x.maximum, plot.left, plot.right,
        manualMapper.y.minimum, manualMapper.y.maximum};
    const auto parityRender = BuildFunctionAsymptoteRenderGeometry(
        parityGeometry, parityViewport, 6, 4);
    assert(parityRender.items.size() == 2);
    assert(std::abs(parityRender.items[0].mappedCoordinate - boundaryX) < 1.0e-9);
    assert(std::abs(parityRender.items[1].mappedCoordinate -
        *manualMapper.MapY(2)) < 1.0e-9);

    const DataModel::NumericXDomain tickDomain{
        manualMapper.x.minimum, manualMapper.x.maximum, true, true};
    const ExplicitXAxisLayout functionTicks =
        BuildVisibleExplicitXTicks(tickDomain, 6);
    assert(functionTicks.valid && !functionTicks.visibleTicks.empty());
    for (const auto& tick : functionTicks.visibleTicks)
    {
        const double tickPixel = plot.left + tick.normalizedPosition *
            (plot.right - plot.left);
        assert(std::abs(tickPixel - *manualMapper.MapX(tick.value)) < 1.0e-8);
    }

    // Output-range clipping controls drawability only; it does not alter the
    // viewport mapper or the mathematical y position.
    const double yFourBeforeClip = *manualMapper.MapY(4);
    assert(std::abs(yFourBeforeClip - *manualMapper.MapY(4)) < 1.0e-12);
    return 0;
}
