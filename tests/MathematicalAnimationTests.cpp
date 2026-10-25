#include "MathematicalAnimation.h"
#include "MathematicalAnimationRenderer.h"
#include "MathematicalAnimationFormalTransport.h"
#include "Workflow/TemporalStepTiming.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

namespace
{
using namespace Mathematics;

struct RecordingBackend final : IMathematicalAnimationRenderBackend
{
    std::vector<std::wstring> commands;
    std::vector<EvaluatedMathematicalImage> images;
    void DrawMathematicalText(std::wstring_view text, MathRectD bounds,
        double, std::uint32_t, double opacity, double) override
    {
        commands.push_back(L"T:" + std::wstring(text) + L":" +
            std::to_wstring(bounds.left) + L":" + std::to_wstring(opacity));
    }
    void DrawMathematicalPath(std::span<const std::pair<double,double>> path,
        std::uint32_t, double opacity, double reveal) override
    {
        commands.push_back(L"P:" + std::to_wstring(path.size()) + L":" +
            std::to_wstring(opacity) + L":" + std::to_wstring(reveal));
    }
    void DrawMathematicalImage(std::wstring_view path,
        std::span<const std::pair<double,double>,4> quad,
        double opacity) override
    {
        EvaluatedMathematicalImage image;
        image.resourcePath=path; image.opacity=opacity;
        std::copy(quad.begin(),quad.end(),image.quad.begin());
        images.push_back(std::move(image));
    }
};

MathPresentationNode Leaf(MathPresentationKind kind, std::uint64_t id,
    const wchar_t* text)
{
    return {kind, id, text};
}

MathPresentationTree FractionTree()
{
    MathPresentationTree tree;
    tree.valid = true;
    tree.root = {MathPresentationKind::Fraction, 10, L"/",
        {Leaf(MathPresentationKind::Identifier, 11, L"x"),
         Leaf(MathPresentationKind::Number, 12, L"2")}};
    return tree;
}

MathPresentationTree SuperscriptTree()
{
    MathPresentationTree tree;
    tree.valid = true;
    tree.root = {MathPresentationKind::Superscript, 20, L"^",
        {Leaf(MathPresentationKind::Identifier, 21, L"x"),
         Leaf(MathPresentationKind::Number, 22, L"3")}};
    return tree;
}

MathPresentationTree SumTree(const wchar_t* number = L"1")
{
    MathPresentationTree tree;
    tree.valid = true;
    tree.root = {MathPresentationKind::Binary, 30, L"+", {
        Leaf(MathPresentationKind::Identifier, 31, L"x"),
        Leaf(MathPresentationKind::Number, 32, number)}};
    return tree;
}

MathPresentationTree EquationWithFractionTree()
{
    MathPresentationTree tree;
    tree.valid = true;
    tree.root = {MathPresentationKind::Binary, 40, L"=", {
        Leaf(MathPresentationKind::Identifier, 41, L"y"),
        {MathPresentationKind::Fraction, 42, L"/", {
            Leaf(MathPresentationKind::Number, 43, L"1"),
            Leaf(MathPresentationKind::Identifier, 44, L"x")}}}};
    return tree;
}

MathPresentationTree EquationWithHorizontalExpressionTree()
{
    MathPresentationTree tree;
    tree.valid = true;
    tree.root = {MathPresentationKind::Binary, 50, L"=", {
        Leaf(MathPresentationKind::Identifier, 51, L"y"),
        {MathPresentationKind::Binary, 52, L"+", {
            Leaf(MathPresentationKind::Number, 53, L"1"),
            Leaf(MathPresentationKind::Identifier, 54, L"x")}}}};
    return tree;
}

bool Near(double a, double b, double epsilon = 1.0e-9)
{
    return std::abs(a - b) <= epsilon;
}

bool Contains(const MathRectD& outer, const MathRectD& inner,
    double epsilon = 1.0e-9)
{
    return inner.left >= outer.left - epsilon &&
        inner.top >= outer.top - epsilon &&
        inner.right <= outer.right + epsilon &&
        inner.bottom <= outer.bottom + epsilon;
}

void TestBasicConstructionAndDelay()
{
    const auto tree = SumTree();
    const auto geometry = BuildMathematicalGeometry(BuildMathLayout(tree));
    FormulaConstructionSettings fast;
    fast.actionDuration = 0.2; fast.stepDelay = 0.0;
    FormulaConstructionSettings rhythmic = fast;
    rhythmic.stepDelay = 0.3;
    const auto first = BuildFormulaConstructionPlan(tree, geometry, fast);
    const auto second = BuildFormulaConstructionPlan(tree, geometry, rhythmic);
    assert(first.valid && second.valid);
    assert(first.schedule.size() == 3 && second.schedule.size() == 3);
    for (std::size_t i = 0; i < first.schedule.size(); ++i)
        assert(first.schedule[i].action.targets == second.schedule[i].action.targets);
    assert(second.duration > first.duration);
    for (std::size_t i = 1; i < second.schedule.size(); ++i)
        assert(second.schedule[i].start >= second.schedule[i - 1].end + 0.3 - 1e-9);
}

void TestFractionConstruction()
{
    const auto tree = FractionTree();
    const auto layout = BuildMathLayout(tree);
    const auto geometry = BuildMathematicalGeometry(layout);
    const auto plan = BuildFormulaConstructionPlan(tree, geometry);
    assert(layout.valid && geometry.valid && plan.valid);
    assert(plan.schedule.size() >= 5);
    assert(plan.schedule[0].action.kind == MathConstructionActionKind::Reveal);
    assert(plan.schedule[1].action.kind == MathConstructionActionKind::Move);
    assert(plan.schedule[2].action.kind == MathConstructionActionKind::VectorPathDraw);
    assert(plan.schedule.back().action.kind == MathConstructionActionKind::Settle);
    for (std::size_t i = 1; i < plan.schedule.size(); ++i)
        assert(plan.schedule[i].start >= plan.schedule[i - 1].end);

    const auto begin = EvaluateConstruction(geometry, plan,
        *Workflow::TemporalEvaluationContext::FromUnit(0.0));
    const auto end = EvaluateConstruction(geometry, plan,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(begin.valid && end.valid);
    for (std::size_t i = 0; i < end.elements.size(); ++i)
    {
        assert(end.elements[i].opacity == 1.0);
        assert(end.elements[i].bounds.left == geometry.elements[i].finalBounds.left);
        assert(end.elements[i].bounds.top == geometry.elements[i].finalBounds.top);
        assert(end.elements[i].bounds.right == geometry.elements[i].finalBounds.right);
        assert(end.elements[i].bounds.bottom == geometry.elements[i].finalBounds.bottom);
    }
}

void TestFractionBaselineAndGeometry()
{
    const auto layout = BuildMathLayout(EquationWithFractionTree());
    const auto geometry = BuildMathematicalGeometry(layout);
    assert(layout.valid && geometry.valid && !geometry.elements.empty());
    const MathLayoutElement* equation = nullptr;
    const MathLayoutElement* y = nullptr;
    const MathLayoutElement* fraction = nullptr;
    const MathLayoutElement* numerator = nullptr;
    const MathLayoutElement* denominator = nullptr;
    const MathLayoutElement* bar = nullptr;
    for (const auto& item : layout.elements)
    {
        assert(std::isfinite(item.bounds.left) && std::isfinite(item.bounds.top) &&
            std::isfinite(item.bounds.right) && std::isfinite(item.bounds.bottom));
        if (item.key.explicitRewriteIdentity == 40) equation = &item;
        if (item.key.explicitRewriteIdentity == 41) y = &item;
        if (item.key.explicitRewriteIdentity == 42) fraction = &item;
        if (item.key.explicitRewriteIdentity == 43) numerator = &item;
        if (item.key.explicitRewriteIdentity == 44) denominator = &item;
        if (item.drawable == MathDrawableKind::VectorPath &&
            item.parent && fraction && *item.parent ==
                static_cast<std::size_t>(fraction - layout.elements.data()))
            bar = &item;
    }
    // Resolve the synthetic bar after the fraction pointer is known.
    if (!bar && fraction)
    {
        const auto fractionIndex = static_cast<std::size_t>(
            fraction - layout.elements.data());
        for (const auto& item : layout.elements)
            if (item.drawable == MathDrawableKind::VectorPath && item.parent &&
                *item.parent == fractionIndex) bar = &item;
    }
    assert(equation && y && fraction && numerator && denominator && bar);
    assert(Near(y->baseline, fraction->baseline));
    assert(Near(equation->baseline, fraction->baseline));
    assert(numerator->bounds.bottom < denominator->bounds.top);
    assert(bar->path.size() == 2);
    assert(bar->path.front().second > numerator->bounds.top);
    assert(bar->path.front().second < denominator->bounds.bottom);
    assert(fraction->baseline < fraction->bounds.bottom);
}

void TestSharedViewportTransform()
{
    const MathRectD source{-10.0, 5.0, 90.0, 55.0};
    const MathRectD previewViewport{100.0, 50.0, 900.0, 450.0};
    const MathRectD formalViewport{-300.0, -150.0, 300.0, 150.0};
    const auto preview = CalculateMathematicalViewportTransform(
        source, previewViewport);
    const auto formal = CalculateMathematicalViewportTransform(
        source, formalViewport);
    assert(preview.valid && formal.valid);
    assert(Near(preview.scale / formal.scale,
        previewViewport.Width() / formalViewport.Width()));
    const auto mappedPreview = preview.MapRect(source);
    const auto mappedFormal = formal.MapRect(source);
    assert(mappedPreview.left >= previewViewport.left &&
        mappedPreview.right <= previewViewport.right &&
        mappedPreview.top >= previewViewport.top &&
        mappedPreview.bottom <= previewViewport.bottom);
    assert(mappedFormal.left >= formalViewport.left &&
        mappedFormal.right <= formalViewport.right &&
        mappedFormal.top >= formalViewport.top &&
        mappedFormal.bottom <= formalViewport.bottom);
    const auto normalizedX = [](double x, const MathRectD& viewport)
    { return (x - viewport.left) / viewport.Width(); };
    const auto normalizedY = [](double y, const MathRectD& viewport)
    { return (y - viewport.top) / viewport.Height(); };
    assert(Near(normalizedX(mappedPreview.left, previewViewport),
        normalizedX(mappedFormal.left, formalViewport)));
    assert(Near(normalizedX(mappedPreview.right, previewViewport),
        normalizedX(mappedFormal.right, formalViewport)));
    assert(Near(normalizedY(mappedPreview.top, previewViewport),
        normalizedY(mappedFormal.top, formalViewport)));
    assert(Near(normalizedY(mappedPreview.bottom, previewViewport),
        normalizedY(mappedFormal.bottom, formalViewport)));
    assert(!CalculateMathematicalViewportTransform(
        {}, previewViewport).valid);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    assert(!CalculateMathematicalViewportTransform(
        {0.0, 0.0, nan, 10.0}, previewViewport).valid);
    assert(!CalculateMathematicalViewportTransform(
        {0.0, 0.0, 10.0, infinity}, previewViewport).valid);
    assert(!CalculateMathematicalViewportTransform(
        source, {0.0, 0.0, 0.0, 100.0}).valid);
}

void TestFormulaTransitionStableViewport()
{
    const auto source = BuildMathematicalGeometry(
        BuildMathLayout(EquationWithFractionTree()));
    const auto target = BuildMathematicalGeometry(
        BuildMathLayout(EquationWithHorizontalExpressionTree()));
    const auto mapping = BuildMathematicalCorrespondence(source, target);
    const auto plan = BuildMathematicalMotionPlan(mapping);
    assert(source.valid && target.valid && mapping.valid && plan.valid);

    std::optional<MathRectD> stableBounds;
    std::optional<double> stableLandscapeScale;
    const MathRectD viewports[] = {
        {0.0, 0.0, 800.0, 400.0},
        {0.0, 0.0, 480.0, 480.0},
        {0.0, 0.0, 280.0, 520.0}};
    for (const double progress : {0.0, 0.25, 0.5, 0.75, 1.0})
    {
        const auto frame = EvaluateMathematicalMotion(source, target, plan,
            *Workflow::TemporalEvaluationContext::FromUnit(progress));
        assert(frame.valid && frame.bounds.Width() > 0.0 &&
            frame.bounds.Height() > 0.0);
        if (!stableBounds) stableBounds = frame.bounds;
        else
        {
            assert(Near(frame.bounds.left, stableBounds->left));
            assert(Near(frame.bounds.top, stableBounds->top));
            assert(Near(frame.bounds.right, stableBounds->right));
            assert(Near(frame.bounds.bottom, stableBounds->bottom));
        }
        for (const auto& element : frame.elements)
        {
            if (element.opacity <= 0.0) continue;
            assert(Contains(frame.bounds, element.bounds));
            assert(element.baseline >= element.bounds.top - 1.0e-9 &&
                element.baseline <= element.bounds.bottom + 1.0e-9);
            for (const auto& point : element.path)
            {
                assert(point.first >= frame.bounds.left - 1.0e-9 &&
                    point.first <= frame.bounds.right + 1.0e-9);
                assert(point.second >= frame.bounds.top - 1.0e-9 &&
                    point.second <= frame.bounds.bottom + 1.0e-9);
            }
        }
        for (const auto& viewport : viewports)
        {
            const auto transform = CalculateMathematicalViewportTransform(
                frame.bounds, viewport);
            assert(transform.valid);
            const auto projected = transform.MapRect(frame.bounds);
            assert(Contains(viewport, projected, 1.0e-7));
            assert(Near((projected.left + projected.right) * 0.5,
                (viewport.left + viewport.right) * 0.5, 1.0e-7));
            assert(Near((projected.top + projected.bottom) * 0.5,
                (viewport.top + viewport.bottom) * 0.5, 1.0e-7));
            if (&viewport == &viewports[0])
            {
                if (!stableLandscapeScale)
                    stableLandscapeScale = transform.scale;
                else assert(Near(transform.scale, *stableLandscapeScale));
            }
        }
    }
}

void TestSuperscriptOrder()
{
    const auto tree = SuperscriptTree();
    const auto geometry = BuildMathematicalGeometry(BuildMathLayout(tree));
    const auto plan = BuildFormulaConstructionPlan(tree, geometry);
    assert(plan.valid && plan.schedule.size() == 2);
    assert(plan.schedule[1].start >= plan.schedule[0].end);
}

void TestCorrespondenceDeterminism()
{
    auto sourceOptions = MathLayoutOptions{};
    sourceOptions.relationIdentity = 30;
    auto targetOptions = sourceOptions;
    const auto source = BuildMathematicalGeometry(BuildMathLayout(FractionTree(), sourceOptions));
    const auto target = BuildMathematicalGeometry(BuildMathLayout(SuperscriptTree(), targetOptions));
    const auto first = BuildMathematicalCorrespondence(source, target);
    const auto second = BuildMathematicalCorrespondence(source, target);
    assert(first.valid && second.valid && first.edges == second.edges);
    const auto plan = BuildMathematicalMotionPlan(first);
    assert(plan.valid);
    const auto at0 = EvaluateMathematicalMotion(source, target, plan,
        *Workflow::TemporalEvaluationContext::FromUnit(0.0));
    const auto at1 = EvaluateMathematicalMotion(source, target, plan,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(at0.valid && at1.valid);
}

void TestSimpleFormulaTransition()
{
    const auto source = BuildMathematicalGeometry(BuildMathLayout(SumTree(L"1")));
    const auto target = BuildMathematicalGeometry(BuildMathLayout(SumTree(L"2")));
    const auto mapping = BuildMathematicalCorrespondence(source, target);
    assert(mapping.valid);
    bool preservedX = false, disappearedOne = false, appearedTwo = false;
    for (const auto& edge : mapping.edges)
    {
        const auto* from = edge.sourceId ? source.Find(*edge.sourceId) : nullptr;
        const auto* to = edge.targetId ? target.Find(*edge.targetId) : nullptr;
        preservedX |= from && to && from->text == L"x" && to->text == L"x";
        disappearedOne |= from && !to && from->text == L"1";
        appearedTwo |= !from && to && to->text == L"2";
    }
    assert(preservedX && disappearedOne && appearedTwo);
}

void TestExplicitSplitMerge()
{
    MathPresentationTree a{Leaf(MathPresentationKind::Identifier, 1, L"x"), true};
    MathPresentationTree b;
    b.valid = true;
    b.root = {MathPresentationKind::Sequence, 2, L"", {
        Leaf(MathPresentationKind::Identifier, 3, L"x"),
        Leaf(MathPresentationKind::Identifier, 4, L"x")}};
    const auto ga = BuildMathematicalGeometry(BuildMathLayout(a));
    const auto gb = BuildMathematicalGeometry(BuildMathLayout(b));
    const auto sourceId = ga.elements.back().key.StableId();
    std::vector<std::uint64_t> targets;
    for (const auto& item : gb.elements)
        if (item.drawable == MathDrawableKind::Text) targets.push_back(item.key.StableId());
    const MathRewriteHint hint{77, {sourceId}, targets};
    const auto mapping = BuildMathematicalCorrespondence(ga, gb,
        std::span<const MathRewriteHint>(&hint, 1));
    assert(mapping.valid);
    std::size_t splits = 0;
    for (const auto& edge : mapping.edges)
        splits += edge.kind == MathCorrespondenceKind::Split;
    assert(splits == targets.size());
}

void TestMatrixConstruction()
{
    MatrixData matrix(2, 2, {1.0, 2.0, 3.0, 4.0});
    const auto presentation = BuildMatrixPresentation(matrix, 100);
    const auto geometry = BuildMatrixGeometry(presentation);
    assert(presentation.valid && geometry.valid);
    assert(geometry.elements[0].drawable == MathDrawableKind::VectorPath);
    assert(geometry.elements[1].drawable == MathDrawableKind::VectorPath);
    // Opposite path directions are part of the bracket animation contract.
    assert(geometry.elements[0].path.front().second > geometry.elements[0].path.back().second);
    assert(geometry.elements[1].path.front().second < geometry.elements[1].path.back().second);

    MatrixConstructionSettings settings;
    settings.frameElementOffset = 0.18;
    const auto plan = BuildMatrixConstructionPlan(presentation, geometry, settings);
    assert(plan.valid);
    assert(plan.root.kind == MathConstructionNodeKind::Parallel);
    for (const auto& action : plan.schedule) assert(action.start >= 0.0);
    const auto end = EvaluateConstruction(geometry, plan,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(end.valid);

    std::vector<MathPresentationTree> formulaCells(1, FractionTree());
    const auto nested = BuildMatrixPresentation(1, 1, formulaCells, 200);
    const auto nestedGeometry = BuildMatrixGeometry(nested);
    assert(nested.valid && nestedGeometry.valid);
    bool hasFractionBar = false;
    for (std::size_t i = 2; i < nestedGeometry.elements.size(); ++i)
        hasFractionBar |= nestedGeometry.elements[i].drawable == MathDrawableKind::VectorPath;
    assert(hasFractionBar);

    MatrixData three(3, 3, {1,2,3,4,5,6,7,8,9});
    const auto threePresentation = BuildMatrixPresentation(three, 101);
    const auto threeAgain = BuildMatrixPresentation(three, 101);
    assert(threePresentation.valid && threePresentation.cells.size() == 9);
    for (std::size_t i = 0; i < threePresentation.cells.size(); ++i)
        assert(threePresentation.cells[i].semanticId == threeAgain.cells[i].semanticId);

    MatrixConstructionSettings zero;
    const auto zeroPlan = BuildMatrixConstructionPlan(presentation, geometry, zero);
    assert(zeroPlan.schedule[0].start == 0.0);
    bool zeroCell = false;
    for (const auto& action : zeroPlan.schedule)
        if (action.action.kind == MathConstructionActionKind::Reveal)
            { zeroCell = action.start == 0.0; break; }
    assert(zeroCell);

    MatrixConstructionSettings positive;
    positive.frameElementOffset = 0.4;
    const auto positivePlan = BuildMatrixConstructionPlan(presentation, geometry, positive);
    double firstFrame = 999.0, firstCell = 999.0;
    for (const auto& action : positivePlan.schedule)
        if (action.action.kind == MathConstructionActionKind::VectorPathDraw)
            firstFrame = (std::min)(firstFrame, action.start);
        else if (action.action.kind == MathConstructionActionKind::Reveal)
            firstCell = (std::min)(firstCell, action.start);
    assert(firstFrame == 0.0 && firstCell >= 0.4);

    MatrixConstructionSettings negative;
    negative.frameElementOffset = -0.4;
    const auto negativePlan = BuildMatrixConstructionPlan(presentation, geometry, negative);
    firstFrame = 999.0; firstCell = 999.0;
    for (const auto& action : negativePlan.schedule)
        if (action.action.kind == MathConstructionActionKind::VectorPathDraw)
            firstFrame = (std::min)(firstFrame, action.start);
        else if (action.action.kind == MathConstructionActionKind::Reveal)
            firstCell = (std::min)(firstCell, action.start);
    assert(firstCell == 0.0 && firstFrame >= 0.4);
}

void TestBounds()
{
    std::vector<double> values(kMaximumMatrixCells + 1, 1.0);
    assert(!BuildMatrixPresentation(MatrixData(1, values.size(), values)).valid);
    MathPresentationTree invalid;
    assert(!BuildMathLayout(invalid).valid);
}

void TestPreviewFormalSharedEvaluation()
{
    const auto tree = FractionTree();
    const auto geometry = BuildMathematicalGeometry(BuildMathLayout(tree));
    const auto plan = BuildFormulaConstructionPlan(tree, geometry);
    const auto context = *Workflow::TemporalEvaluationContext::FromUnit(0.625);
    const auto evaluated = EvaluateConstruction(geometry, plan, context);
    RecordingBackend preview, formal;
    assert(RenderEvaluatedMathematicalGeometry(evaluated, preview));
    assert(RenderEvaluatedMathematicalGeometry(evaluated, formal));
    assert(preview.commands == formal.commands);
}

void TestExpressionValuedMatrices()
{
    const double pi=std::acos(-1.0);
    MatrixExpression2x2 rotation{L"cos(2*pi*t)",L"-sin(2*pi*t)",
        L"sin(2*pi*t)",L"cos(2*pi*t)"};
    assert(ValidateMatrixExpression2x2(rotation));
    assert(!ValidateMatrixExpression2x2({L"x",L"0",L"0",L"1"}));
    for(const auto sample:std::array<std::pair<double,double>,5>{{
        {0.0,0.0},{0.25,pi/2.0},{0.5,pi},{0.75,3.0*pi/2.0},{1.0,2.0*pi}}})
    {
        const auto matrix=EvaluateMatrixExpression2x2(rotation,sample.first);
        assert(matrix&&Near(matrix->a,std::cos(sample.second),1.0e-9)&&
            Near(matrix->b,-std::sin(sample.second),1.0e-9)&&
            Near(matrix->c,std::sin(sample.second),1.0e-9)&&
            Near(matrix->d,std::cos(sample.second),1.0e-9));
    }

    TemporalMatrixTransformationConfiguration config;
    config.source=MatrixTransformationSource::Custom;
    config.customExpressionsEnabled=true;
    config.customExpressions=rotation;
    config.view.showBasisGrid=false; config.view.showReferenceGrid=false;
    config.view.showReferenceAxes=false; config.view.showBasisVectors=false;
    config.view.showSourceGhost=false; config.object.type=MatrixTransformObjectType::Point;
    config.object.point={1.0,0.0};
    const auto quarter=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.25});
    assert(quarter.valid&&Near(quarter.matrix.a,0.0,1.0e-9)&&
        Near(quarter.matrix.c,1.0,1.0e-9));
    const auto start=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    const auto late=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.75});
    assert(start.valid&&late.valid&&Near(start.stableBound,late.stableBound)&&
        start.stableBound>static_cast<double>(config.gridExtent));
    const auto pointGeometry=BuildLinearTransformGeometry(config,quarter);
    assert(pointGeometry.valid&&!pointGeometry.elements.empty());
    config.object.type=MatrixTransformObjectType::Vector;
    assert(BuildLinearTransformGeometry(config,quarter).valid);
    config.object.type=MatrixTransformObjectType::FunctionCurve;
    config.object.functionExpression=L"x";
    assert(BuildLinearTransformGeometry(config,quarter).valid);
    config.object.type=MatrixTransformObjectType::Image;
    config.object.imagePath=L"operand.png";
    assert(BuildLinearTransformGeometry(config,quarter).valid);

    config.object.type=MatrixTransformObjectType::Point;
    config.customExpressions={L"2",L"0",L"0",L"3"};
    const auto staticHalf=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.5});
    assert(staticHalf.valid&&Near(staticHalf.matrix.a,1.5)&&
        Near(staticHalf.matrix.d,2.0));
    config.customExpressions={L"1/(t-0.5)",L"0",L"0",L"1"};
    assert(!EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.5}).valid);

    MatrixTransformationSequence sequence;
    MatrixTransformationStep dynamic;
    dynamic.id=1; dynamic.durationSeconds=1.0;
    dynamic.operation.source=MatrixTransformationSource::Custom;
    dynamic.operation.customExpressionsEnabled=true;
    dynamic.operation.customExpressions=rotation;
    MatrixTransformationStep shear;
    shear.id=2; shear.durationSeconds=1.0;
    shear.operation.source=MatrixTransformationSource::Shear;
    shear.operation.shearAxis=MatrixShearAxis::X;
    shear.operation.shearFactor=1.0;
    sequence.steps={dynamic,shear}; sequence.nextStepId=3;
    // Global 25% is local eased t=0.5 in the first one-second step.
    const auto first=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.25});
    assert(first.valid&&first.activeStepId==1&&Near(first.localProgress,0.5)&&
        Near(first.currentCumulative.a,-1.0,1.0e-9));
    const auto repeat=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.25});
    assert(repeat.valid&&Near(repeat.currentCumulative.a,
        first.currentCumulative.a));
}

void TestBoundedFormalTransport()
{
    using namespace FormalTransport;
    static_assert(sizeof(Header) <= 1024);
    static_assert(sizeof(Matrix) <= 1024);
    static_assert(sizeof(TransformObject) <= 1024);
    static_assert(sizeof(MatrixExpressions) <= 1024);
    static_assert(sizeof(SequenceHeader) <= 1024);
    static_assert(sizeof(SequenceStepChunk) <= 1024);
    static_assert(sizeof(SequenceExpressionChunk) <= 1024);
    MathematicalAnimationConfiguration config;
    config.mode = MathematicalAnimationMode::MatrixConstruction;
    config.constructionStyle = FormulaConstructionStyle::ElementReveal;
    config.durationSeconds = 4.5;
    config.matrixCellStepDelay = 0.2;
    config.frameElementOffset = -0.1;
    config.cellOrder = MatrixCellOrder::ColumnMajor;
    config.easing = 3;
    MatrixData matrix(2, 3, {1, 2, 3, 4, 5, 6});
    TransportSet encoded;
    assert(Encode(config, L"", L"", &matrix, 42, encoded));
    const auto decoded = Decode(encoded);
    assert(decoded.available && decoded.configuration.mode == config.mode);
    assert(decoded.configuration.cellOrder == config.cellOrder);
    assert(decoded.configuration.matrixCellStepDelay == 0.2);
    assert(decoded.matrix.Rows() == 2 && decoded.matrix.Columns() == 3);
    assert(decoded.matrix.Values() == matrix.Values());

    config.mode = MathematicalAnimationMode::LinearTransformation;
    config.linearTransformation.source = MatrixTransformationSource::Reflection;
    config.linearTransformation.reflectionAxis = MatrixReflectionAxis::Diagonal;
    config.linearTransformation.customTarget = {1.0, 2.0, 3.0, 4.0};
    config.linearTransformation.rotationDegrees = 135.0;
    config.linearTransformation.scaleX = -2.0;
    config.linearTransformation.view.showReferenceGrid = true;
    config.linearTransformation.view.showSourceGhost = false;
    config.linearTransformation.shape = LinearTransformShape::Triangle;
    config.linearTransformation.gridExtent = 6;
    config.linearTransformation.object.type=MatrixTransformObjectType::FunctionCurve;
    config.linearTransformation.object.functionExpression=L"sin(x)";
    config.linearTransformation.object.functionXMin=-3.0;
    config.linearTransformation.object.functionXMax=3.0;
    config.linearTransformation.source=MatrixTransformationSource::Custom;
    config.linearTransformation.customExpressionsEnabled=true;
    config.linearTransformation.customExpressions={L"cos(2*pi*t)",
        L"-sin(2*pi*t)",L"sin(2*pi*t)",L"cos(2*pi*t)"};
    assert(Encode(config,L"",L"",nullptr,47,encoded));
    const auto linear = Decode(encoded);
    assert(linear.available && linear.configuration.mode == config.mode &&
        linear.configuration.linearTransformation.source == config.linearTransformation.source &&
        linear.configuration.linearTransformation.customExpressionsEnabled &&
        linear.configuration.linearTransformation.customExpressions.a==L"cos(2*pi*t)" &&
        linear.configuration.linearTransformation.reflectionAxis == MatrixReflectionAxis::Diagonal &&
        linear.configuration.linearTransformation.customTarget.d == 4.0 &&
        linear.configuration.linearTransformation.view.showReferenceGrid &&
        !linear.configuration.linearTransformation.view.showSourceGhost &&
        linear.configuration.linearTransformation.shape == LinearTransformShape::Triangle &&
        linear.configuration.linearTransformation.gridExtent == 6 &&
        linear.configuration.linearTransformation.object.type ==
            MatrixTransformObjectType::FunctionCurve &&
        linear.configuration.linearTransformation.object.functionExpression==L"sin(x)");
    auto objectBoundary=config;
    objectBoundary.linearTransformation.object.functionExpression=
        std::wstring(127,L'x');
    assert(Encode(objectBoundary,L"",L"",nullptr,48,encoded));
    objectBoundary.linearTransformation.object.functionExpression.push_back(L'x');
    assert(!Encode(objectBoundary,L"",L"",nullptr,48,encoded));
    objectBoundary=config;
    objectBoundary.linearTransformation.object.type=MatrixTransformObjectType::Image;
    objectBoundary.linearTransformation.object.imagePath=std::wstring(319,L'p');
    assert(Encode(objectBoundary,L"",L"",nullptr,48,encoded));
    objectBoundary.linearTransformation.object.imagePath.push_back(L'p');
    assert(!Encode(objectBoundary,L"",L"",nullptr,48,encoded));
    assert(Encode(config,L"",L"",nullptr,47,encoded));
    auto corruptObject=encoded;
    ++corruptObject.object.generation;
    assert(!Decode(corruptObject).available);
    auto legacyObject=encoded;
    legacyObject.object={};
    const auto legacyDecoded=Decode(legacyObject);
    assert(legacyDecoded.available&&legacyDecoded.configuration.
        linearTransformation.object.type==MatrixTransformObjectType::BuiltInShape);
    auto legacyExpressions=encoded;
    legacyExpressions.expressions={};
    const auto legacyExpressionDecoded=Decode(legacyExpressions);
    assert(legacyExpressionDecoded.available&&
        !legacyExpressionDecoded.configuration.linearTransformation.
            customExpressionsEnabled);
    auto corruptExpressions=encoded;
    ++corruptExpressions.expressions.generation;
    assert(!Decode(corruptExpressions).available);
    auto expressionBoundary=config;
    std::wstring exactMatrixExpression=L"1";
    while(exactMatrixExpression.size()+2<kMatrixExpressionCharacters)
        exactMatrixExpression+=L"+0";
    assert(exactMatrixExpression.size()==kMatrixExpressionCharacters-1);
    expressionBoundary.linearTransformation.customExpressions.a=
        exactMatrixExpression;
    assert(Encode(expressionBoundary,L"",L"",nullptr,47,encoded));
    expressionBoundary.linearTransformation.customExpressions.a+=L"+0";
    assert(!Encode(expressionBoundary,L"",L"",nullptr,47,encoded));
    encoded.header.version++;
    assert(!Decode(encoded).available);

    auto unavailable = Unavailable(43);
    assert(!Decode(unavailable).available);
    encoded.header.generation++;
    assert(!Decode(encoded).available);
    std::wstring exact(kFormulaCharacters - 1, L'x');
    assert(Encode(config, exact, L"", nullptr, 44, encoded));
    exact.push_back(L'x');
    assert(!Encode(config, exact, L"", nullptr, 45, encoded));
    MatrixData over(1, kMatrixValues + 1,
        std::vector<double>(kMatrixValues + 1, 1.0));
    assert(!Encode(config, L"", L"", &over, 46, encoded));

    MatrixTransformationSequence sequence;
    sequence.presentation.view.showBasisGrid=false;
    sequence.presentation.view.showReferenceGrid=false;
    sequence.presentation.view.showReferenceAxes=false;
    sequence.presentation.view.showBasisVectors=false;
    sequence.presentation.view.showSourceGhost=false;
    sequence.presentation.gridExtent = 7;
    sequence.presentation.view.showSourceGhost = false;
    sequence.object.type=MatrixTransformObjectType::Image;
    sequence.object.imagePath=L"C:\\bounded\\operand.png";
    for (std::size_t index = 0; index < kMaximumMatrixTransformationSteps;
        ++index)
    {
        MatrixTransformationStep step;
        step.id = index + 1;
        step.durationSeconds = static_cast<double>(index + 1);
        step.easing = static_cast<std::int32_t>(index % 4);
        step.operation.source = index == 0
            ? MatrixTransformationSource::ConnectedMatrix
            : MatrixTransformationSource::Custom;
        step.operation.customTarget = {1.0, static_cast<double>(index) / 10.0,
            0.0, 1.0};
        if(index==1)
        {
            step.operation.customExpressionsEnabled=true;
            step.operation.customExpressions={L"cos(2*pi*t)",
                L"-sin(2*pi*t)",L"sin(2*pi*t)",L"cos(2*pi*t)"};
        }
        sequence.steps.push_back(step);
    }
    sequence.nextStepId = 17;
    SequenceTransportSet sequenceEncoded;
    MatrixData connected(2, 2, {1.0, 0.25, 0.0, 1.0});
    auto oneChunkSequence=sequence;
    oneChunkSequence.steps.resize(8);
    oneChunkSequence.nextStepId=9;
    assert(EncodeSequence(oneChunkSequence,&connected,49,sequenceEncoded));
    const auto oneChunkDecoded=DecodeSequence(sequenceEncoded);
    assert(oneChunkDecoded.available &&
        oneChunkDecoded.configuration.matrixTransformationSequence.steps.size()==8 &&
        sequenceEncoded.header.chunkCount==1);
    assert(EncodeSequence(sequence, &connected, 50, sequenceEncoded));
    const auto sequenceDecoded = DecodeSequence(sequenceEncoded);
    assert(sequenceDecoded.available &&
        sequenceDecoded.configuration.mode ==
            MathematicalAnimationMode::MatrixTransformationSequence &&
        sequenceDecoded.configuration.matrixTransformationSequence.steps.size() == 16 &&
        sequenceDecoded.configuration.matrixTransformationSequence.steps[8].id == 9 &&
        sequenceDecoded.configuration.matrixTransformationSequence.steps[1].
            operation.customExpressionsEnabled &&
        sequenceDecoded.configuration.matrixTransformationSequence.presentation.gridExtent == 7 &&
        !sequenceDecoded.configuration.matrixTransformationSequence.presentation.view.showSourceGhost &&
        sequenceDecoded.configuration.matrixTransformationSequence.object.type==
            MatrixTransformObjectType::Image &&
        sequenceDecoded.configuration.matrixTransformationSequence.object.imagePath==
            sequence.object.imagePath &&
        sequenceDecoded.matrix.Values() == connected.Values());

    auto legacySequenceExpressions=sequenceEncoded;
    legacySequenceExpressions.expressionChunks={};
    const auto legacySequenceDecoded=DecodeSequence(legacySequenceExpressions);
    assert(legacySequenceDecoded.available&&
        !legacySequenceDecoded.configuration.matrixTransformationSequence.
            steps[1].operation.customExpressionsEnabled);

    auto corrupt = sequenceEncoded;
    corrupt.chunks[1].magic = 0;
    assert(!DecodeSequence(corrupt).available);
    corrupt = sequenceEncoded;
    ++corrupt.chunks[1].generation;
    assert(!DecodeSequence(corrupt).available);
    corrupt = sequenceEncoded;
    --corrupt.header.stepCount;
    assert(!DecodeSequence(corrupt).available);
    corrupt = sequenceEncoded;
    corrupt.chunks[0].steps[0].source = 999;
    assert(!DecodeSequence(corrupt).available);
    corrupt = sequenceEncoded;
    ++corrupt.expressionChunks[0].generation;
    assert(!DecodeSequence(corrupt).available);
    auto sequenceExpressionOver=sequence;
    std::wstring exactSequenceExpression=L"1";
    while(exactSequenceExpression.size()+2<kSequenceMatrixExpressionCharacters)
        exactSequenceExpression+=L"+0";
    assert(exactSequenceExpression.size()==
        kSequenceMatrixExpressionCharacters-1);
    sequenceExpressionOver.steps[1].operation.customExpressions.a=
        exactSequenceExpression;
    assert(EncodeSequence(sequenceExpressionOver,&connected,51,sequenceEncoded));
    sequenceExpressionOver.steps[1].operation.customExpressions.a+=L"+0";
    assert(!EncodeSequence(sequenceExpressionOver,&connected,51,sequenceEncoded));
    auto overSequence = sequence;
    auto extra = overSequence.steps.back();
    extra.id = 17;
    overSequence.steps.push_back(extra);
    overSequence.nextStepId = 18;
    assert(!EncodeSequence(overSequence, &connected, 51, sequenceEncoded));
    const auto unavailableSequence = UnavailableSequence(52);
    assert(!DecodeSequence(unavailableSequence).available);

    std::cout << "Mathematical Formal descriptor sizes: header=" <<
        sizeof(Header) << " matrix=" << sizeof(Matrix) <<
        " object=" << sizeof(TransformObject) <<
        " expressions=" << sizeof(MatrixExpressions) <<
        " sequenceHeader=" << sizeof(SequenceHeader) <<
        " sequenceChunk=" << sizeof(SequenceStepChunk) <<
        " sequenceExpressions=" << sizeof(SequenceExpressionChunk) << '\n';
}

void TestTransformableObjects()
{
    const auto near=[](double left,double right)
    { return std::abs(left-right)<1.0e-6; };
    auto base=[]
    {
        TemporalMatrixTransformationConfiguration value;
        value.source=MatrixTransformationSource::Custom;
        value.customTarget={2.0,0.0,0.0,3.0};
        value.view.showBasisGrid=false;
        value.view.showReferenceGrid=false;
        value.view.showReferenceAxes=false;
        value.view.showBasisVectors=false;
        value.view.showSourceGhost=false;
        value.view.showObject=true;
        return value;
    };
    auto config=base();
    config.object.type=MatrixTransformObjectType::Point;
    config.object.point={1.0,2.0};
    auto frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    auto geometry=BuildLinearTransformGeometry(config,frame);
    assert(geometry.valid&&geometry.elements.size()==2);
    const auto& horizontal=geometry.elements[0].path;
    assert(near((horizontal[0].first+horizontal[1].first)*0.5,2.0)&&
        near((horizontal[0].second+horizontal[1].second)*0.5,-6.0));
    auto distant=config;
    distant.object.point={20.0,1.0};
    const auto distantStart=EvaluateTemporalMatrixTransformation(distant,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    const auto distantEnd=EvaluateTemporalMatrixTransformation(distant,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    assert(distantStart.valid&&distantEnd.valid&&
        distantStart.stableBound==distantEnd.stableBound&&
        distantStart.stableBound>40.0);

    config=base(); config.object.type=MatrixTransformObjectType::Vector;
    config.object.vector={1.0,2.0};
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    geometry=BuildLinearTransformGeometry(config,frame);
    assert(geometry.valid&&geometry.elements.size()==3&&
        near(geometry.elements[0].path.back().first,2.0)&&
        near(geometry.elements[0].path.back().second,-6.0));

    config=base(); config.object.type=MatrixTransformObjectType::FunctionCurve;
    config.object.functionExpression=L"x";
    config.object.functionXMin=1.0; config.object.functionXMax=2.0;
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    geometry=BuildLinearTransformGeometry(config,frame);
    assert(geometry.valid&&!geometry.elements.empty());
    assert(near(geometry.elements.front().path.front().first,2.0)&&
        near(geometry.elements.front().path.front().second,-3.0));
    config.object.functionExpression=L"sin(";
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.5});
    assert(frame.valid&&!BuildLinearTransformGeometry(config,frame).valid);

    config=base(); config.customTarget={1.0,1.0,0.0,1.0};
    config.object.type=MatrixTransformObjectType::Image;
    config.object.imagePath=L"operand.png";
    config.object.imageCenter={0.0,0.0};
    config.object.imageWidth=2.0; config.object.imageHeight=4.0;
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    geometry=BuildLinearTransformGeometry(config,frame);
    assert(geometry.valid&&geometry.images.size()==1);
    const auto& quad=geometry.images[0].quad;
    // TL (-1,2) shears to (1,2); logical renderer Y is inverted.
    assert(near(quad[0].first,1.0)&&near(quad[0].second,-2.0));
    assert(near(quad[1].first,3.0)&&near(quad[1].second,-2.0));
    assert(near(quad[2].first,-1.0)&&near(quad[2].second,2.0));
    RecordingBackend imageBackend;
    assert(RenderEvaluatedMathematicalGeometry(geometry,imageBackend));
    assert(imageBackend.images.size()==1&&
        imageBackend.images[0].resourcePath==L"operand.png"&&
        imageBackend.images[0].quad==quad);

    config.customTarget={0.0,0.0,0.0,0.0};
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    geometry=BuildLinearTransformGeometry(config,frame);
    assert(geometry.valid&&geometry.images.size()==1);
    for(const auto& point:geometry.images[0].quad)
        assert(near(point.first,0.0)&&near(point.second,0.0));
    config.object.imagePath.clear();
    frame=EvaluateTemporalMatrixTransformation(config,nullptr,
        Workflow::TemporalEvaluationContext{0.5});
    assert(frame.valid&&!BuildLinearTransformGeometry(config,frame).valid);

    MatrixTransformationSequence sequence;
    sequence.object.type=MatrixTransformObjectType::Point;
    sequence.presentation.view.showBasisGrid=false;
    sequence.presentation.view.showReferenceGrid=false;
    sequence.presentation.view.showReferenceAxes=false;
    sequence.presentation.view.showBasisVectors=false;
    sequence.presentation.view.showSourceGhost=false;
    sequence.object.point={1.0,0.5};
    MatrixTransformationStep rotation;
    rotation.operation.source=MatrixTransformationSource::Rotation;
    rotation.operation.rotationDegrees=90.0;
    MatrixTransformationStep shear;
    shear.operation.source=MatrixTransformationSource::Shear;
    shear.operation.shearAxis=MatrixShearAxis::X;
    shear.operation.shearFactor=1.0;
    (void)AddMatrixTransformationStep(sequence,rotation);
    (void)AddMatrixTransformationStep(sequence,shear);
    const auto sequenceFrame=EvaluateMatrixTransformationSequence(sequence,
        nullptr,Workflow::TemporalEvaluationContext{1.0});
    const auto expected=TransformVector(MultiplyMatrix2x2(
        *ResolveTargetMatrix(shear.operation),*ResolveTargetMatrix(rotation.operation)),
        sequence.object.point);
    const auto sequenceGeometry=BuildMatrixTransformationSequenceGeometry(
        sequence,sequenceFrame);
    assert(sequenceGeometry.valid&&sequenceGeometry.elements.size()==2);
    const auto& pointPath=sequenceGeometry.elements[0].path;
    assert(near((pointPath[0].first+pointPath[1].first)*0.5,expected.x)&&
        near((pointPath[0].second+pointPath[1].second)*0.5,-expected.y));
}

void TestSharedProductionEvaluator()
{
    const auto formulaA = FractionTree();
    const auto formulaB = SumTree(L"2");
    MathematicalAnimationConfiguration config;
    config.mode = MathematicalAnimationMode::FormulaConstruction;
    config.formulaStepDelay = 0.2;
    const auto at0 = EvaluateMathematicalAnimation(config, &formulaA,
        nullptr, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(0.0));
    const auto at1 = EvaluateMathematicalAnimation(config, &formulaA,
        nullptr, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(at0.valid && at1.valid && !at1.elements.empty());
    for (const auto& element : at1.elements) assert(element.opacity == 1.0);

    config.mode = MathematicalAnimationMode::FormulaTransition;
    const auto motion = EvaluateMathematicalAnimation(config, &formulaA,
        &formulaB, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(0.5));
    assert(motion.valid);

    MatrixData matrix(2, 2, {1, 2, 3, 4});
    config.mode = MathematicalAnimationMode::MatrixConstruction;
    for (double offset : {-0.3, 0.0, 0.3})
    {
        config.frameElementOffset = offset;
        const auto evaluated = EvaluateMathematicalAnimation(config, nullptr,
            nullptr, &matrix,
            *Workflow::TemporalEvaluationContext::FromUnit(0.5));
        assert(evaluated.valid);
    }
    config.mode = MathematicalAnimationMode::None;
    assert(!EvaluateMathematicalAnimation(config, nullptr, nullptr, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(0.5)).valid);
}

void TestTemporalLinearTransformation()
{
    const auto near = [](double a, double b)
    { return std::abs(a - b) < 1.0e-9; };
    const Matrix2x2 identity = Identity2x2();
    const auto unchanged = TransformVector(identity, {2.0, -3.0});
    assert(near(unchanged.x, 2.0) && near(unchanged.y, -3.0));

    TemporalMatrixTransformationConfiguration custom;
    custom.customTarget = {1.0, 1.0, 0.0, 1.0};
    std::optional<MathRectD> stableBounds;
    for (double progress : {0.0, 0.25, 0.5, 0.75, 1.0})
    {
        const auto frame = EvaluateTemporalMatrixTransformation(custom, nullptr,
            *Workflow::TemporalEvaluationContext::FromUnit(progress));
        assert(frame.valid && near(frame.matrix.a, 1.0) &&
            near(frame.matrix.b, progress) && near(frame.matrix.d, 1.0));
        const auto geometry = BuildLinearTransformGeometry(custom, frame);
        assert(geometry.valid && geometry.bounds.Width() > 0.0 &&
            geometry.elements.size() <= kMaximumMathElements);
        if (stableBounds) assert(geometry.bounds.left == stableBounds->left &&
            geometry.bounds.top == stableBounds->top &&
            geometry.bounds.right == stableBounds->right &&
            geometry.bounds.bottom == stableBounds->bottom);
        else stableBounds = geometry.bounds;
        for (const auto& element : geometry.elements)
            for (const auto& point : element.path)
                assert(std::isfinite(point.first) && std::isfinite(point.second));
    }

    TemporalMatrixTransformationConfiguration rotation;
    rotation.source = MatrixTransformationSource::Rotation;
    rotation.rotationDegrees = 90.0;
    const auto half = EvaluateTemporalMatrixTransformation(rotation, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(0.5));
    assert(half.valid && near(half.matrix.a, std::sqrt(0.5)) &&
        near(half.matrix.c, std::sqrt(0.5)) &&
        near(half.matrix.a * half.matrix.d - half.matrix.b * half.matrix.c, 1.0));
    const auto end = EvaluateTemporalMatrixTransformation(rotation, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(near(end.basisX.x, 0.0) && near(end.basisX.y, 1.0));
    const auto rotationStartGeometry = BuildLinearTransformGeometry(rotation,
        EvaluateTemporalMatrixTransformation(rotation,nullptr,
            *Workflow::TemporalEvaluationContext::FromUnit(0.0)));
    const auto rotationHalfGeometry = BuildLinearTransformGeometry(rotation,half);
    assert(rotationStartGeometry.bounds.left == rotationHalfGeometry.bounds.left &&
        rotationStartGeometry.bounds.right == rotationHalfGeometry.bounds.right);

    TemporalMatrixTransformationConfiguration scale;
    scale.source = MatrixTransformationSource::Scale;
    scale.scaleX = -2.0; scale.scaleY = 0.0;
    assert(EvaluateTemporalMatrixTransformation(scale, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0)).valid);
    TemporalMatrixTransformationConfiguration shear;
    shear.source = MatrixTransformationSource::Shear;
    shear.shearAxis = MatrixShearAxis::Y; shear.shearFactor = 2.0;
    const auto sheared = EvaluateTemporalMatrixTransformation(shear, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(near(sheared.basisX.y, 2.0));
    TemporalMatrixTransformationConfiguration reflection;
    reflection.source = MatrixTransformationSource::Reflection;
    reflection.reflectionAxis = MatrixReflectionAxis::Diagonal;
    const auto reflected = EvaluateTemporalMatrixTransformation(reflection, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0));
    assert(near(reflected.basisX.x, 0.0) && near(reflected.basisX.y, 1.0));

    MatrixData connected(2, 2, {0.0, 0.0, 0.0, 0.0});
    custom.source = MatrixTransformationSource::ConnectedMatrix;
    assert(EvaluateTemporalMatrixTransformation(custom, &connected,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0)).valid);
    MatrixData wrong(1, 4, {1, 0, 0, 1});
    assert(!EvaluateTemporalMatrixTransformation(custom, &wrong,
        *Workflow::TemporalEvaluationContext::FromUnit(1.0)).valid);
    custom.source = MatrixTransformationSource::Custom;
    custom.customTarget.a = std::numeric_limits<double>::quiet_NaN();
    assert(!EvaluateTemporalMatrixTransformation(custom, nullptr,
        *Workflow::TemporalEvaluationContext::FromUnit(0.5)).valid);
}

void TestMatrixTransformationSequence()
{
    const auto near = [](double a, double b)
    { return std::abs(a - b) < 1.0e-8; };
    MatrixTransformationSequence sequence;
    MatrixTransformationStep rotation;
    rotation.operation.source = MatrixTransformationSource::Rotation;
    rotation.operation.rotationDegrees = 90.0;
    rotation.durationSeconds = 1.0;
    const auto rotationId = AddMatrixTransformationStep(sequence, rotation);
    MatrixTransformationStep shear;
    shear.operation.source = MatrixTransformationSource::Shear;
    shear.operation.shearAxis = MatrixShearAxis::X;
    shear.operation.shearFactor = 1.0;
    shear.durationSeconds = 3.0;
    shear.easing = static_cast<int>(Animation::AnimationCurve::EaseIn);
    const auto shearId = AddMatrixTransformationStep(sequence, shear);
    assert(rotationId != 0 && shearId != 0 && rotationId != shearId &&
        ValidateMatrixTransformationSequence(sequence));

    const auto start = EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    const auto boundary = EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.25});
    const auto end = EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    assert(start.valid && start.activeStepId == rotationId &&
        near(start.localProgress,0.0));
    assert(boundary.valid && boundary.activeStepId == shearId &&
        near(boundary.localProgress,0.0) &&
        near(boundary.completedCumulative.a,0.0) &&
        near(boundary.completedCumulative.c,1.0));
    const auto easedShear=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.4375});
    assert(easedShear.valid && easedShear.activeStepId==shearId &&
        near(easedShear.linearProgress,0.25) &&
        near(easedShear.localProgress,0.0625));
    const Matrix2x2 expectedHR = MultiplyMatrix2x2(
        *ResolveTargetMatrix(shear.operation),
        *ResolveTargetMatrix(rotation.operation));
    assert(end.valid && near(end.finalCumulative.a,expectedHR.a) &&
        near(end.finalCumulative.b,expectedHR.b) &&
        near(end.finalCumulative.c,expectedHR.c) &&
        near(end.finalCumulative.d,expectedHR.d));
    const auto endGeometry = BuildMatrixTransformationSequenceGeometry(
        sequence,end);
    assert(endGeometry.valid && endGeometry.bounds.Width() > 0.0);
    for (double progress : {0.0,0.2,0.25,0.5,0.9,1.0,0.5,0.1})
    {
        const auto lhs=EvaluateMatrixTransformationSequence(sequence,nullptr,
            Workflow::TemporalEvaluationContext{progress});
        const auto rhs=EvaluateMatrixTransformationSequence(sequence,nullptr,
            Workflow::TemporalEvaluationContext{progress});
        assert(lhs.valid && rhs.valid && lhs.activeStepId==rhs.activeStepId &&
            near(lhs.currentCumulative.a,rhs.currentCumulative.a) &&
            near(lhs.stableBound,end.stableBound));
    }

    MatrixTransformationSequence reverse;
    (void)AddMatrixTransformationStep(reverse,shear);
    (void)AddMatrixTransformationStep(reverse,rotation);
    const auto reverseEnd=EvaluateMatrixTransformationSequence(reverse,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    assert(reverseEnd.valid && (!near(reverseEnd.finalCumulative.a,expectedHR.a) ||
        !near(reverseEnd.finalCumulative.b,expectedHR.b) ||
        !near(reverseEnd.finalCumulative.c,expectedHR.c) ||
        !near(reverseEnd.finalCumulative.d,expectedHR.d)));
    const auto hrPoint=TransformVector(end.finalCumulative,{1.0,0.5});
    const auto rhPoint=TransformVector(reverseEnd.finalCumulative,{1.0,0.5});
    assert(!near(hrPoint.x,rhPoint.x) || !near(hrPoint.y,rhPoint.y));

    MatrixTransformationSequence threeStep;
    MatrixTransformationStep custom;
    custom.operation.source=MatrixTransformationSource::Custom;
    custom.operation.customTarget={1.0,0.25,-0.5,1.0};
    MatrixTransformationStep singular;
    singular.operation.source=MatrixTransformationSource::Scale;
    singular.operation.scaleX=0.0;
    singular.operation.scaleY=2.0;
    MatrixTransformationStep reflection;
    reflection.operation.source=MatrixTransformationSource::Reflection;
    reflection.operation.reflectionAxis=MatrixReflectionAxis::Y;
    (void)AddMatrixTransformationStep(threeStep,custom);
    (void)AddMatrixTransformationStep(threeStep,singular);
    (void)AddMatrixTransformationStep(threeStep,reflection);
    const auto threeEnd=EvaluateMatrixTransformationSequence(threeStep,nullptr,
        Workflow::TemporalEvaluationContext{1.0});
    const auto expectedThree=MultiplyMatrix2x2(
        *ResolveTargetMatrix(reflection.operation),MultiplyMatrix2x2(
            *ResolveTargetMatrix(singular.operation),
            *ResolveTargetMatrix(custom.operation)));
    assert(threeEnd.valid && near(threeEnd.finalCumulative.a,expectedThree.a) &&
        near(threeEnd.finalCumulative.b,expectedThree.b) &&
        near(threeEnd.finalCumulative.c,expectedThree.c) &&
        near(threeEnd.finalCumulative.d,expectedThree.d));

    sequence.steps[0].enabled=false;
    const auto disabled=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    assert(disabled.valid && disabled.activeStepId==shearId &&
        near(disabled.totalDuration,3.0));
    sequence.steps[1].enabled=false;
    const auto allDisabled=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.75});
    assert(allDisabled.valid && !allDisabled.hasActiveStep &&
        near(allDisabled.currentCumulative.a,1.0));
    assert(ToggleMatrixTransformationStepEnabled(sequence,rotationId));
    const auto reenabled=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    assert(reenabled.valid && reenabled.hasActiveStep &&
        reenabled.activeStepId==rotationId && near(reenabled.totalDuration,1.0));
    assert(ToggleMatrixTransformationStepEnabled(sequence,rotationId));
    const auto disabledAgain=EvaluateMatrixTransformationSequence(sequence,nullptr,
        Workflow::TemporalEvaluationContext{0.0});
    assert(disabledAgain.valid && !disabledAgain.hasActiveStep &&
        near(disabledAgain.totalDuration,0.0));
    assert(!ToggleMatrixTransformationStepEnabled(sequence,999999));
    sequence.steps[1].enabled=true;
    sequence.steps[1].durationSeconds=0.0;
    assert(!ValidateMatrixTransformationSequence(sequence));

    sequence.steps[1].durationSeconds=1.0;
    const auto duplicate=DuplicateMatrixTransformationStep(sequence,shearId);
    assert(duplicate!=0 && duplicate!=shearId && sequence.steps.size()==3);
    assert(MoveMatrixTransformationStep(sequence,duplicate,-1));
    assert(sequence.steps[1].id==duplicate);
    assert(RemoveMatrixTransformationStep(sequence,duplicate));
    assert(sequence.steps.size()==2 && sequence.nextStepId>duplicate);

    std::vector<TemporalMatrixTransformationConfiguration> families;
    TemporalMatrixTransformationConfiguration family;
    family.source=MatrixTransformationSource::Custom;
    family.customTarget={1.0,0.4,-0.2,0.75}; families.push_back(family);
    family={}; family.source=MatrixTransformationSource::Rotation;
    family.rotationDegrees=73.0; families.push_back(family);
    family={}; family.source=MatrixTransformationSource::Scale;
    family.scaleX=2.0; family.scaleY=0.25; families.push_back(family);
    family={}; family.source=MatrixTransformationSource::Shear;
    family.shearAxis=MatrixShearAxis::Y; family.shearFactor=0.8;
    families.push_back(family);
    family={}; family.source=MatrixTransformationSource::Reflection;
    family.reflectionAxis=MatrixReflectionAxis::Diagonal;
    families.push_back(family);
    for(const auto& configuredFamily:families)
    {
        MathematicalAnimationConfiguration single;
        single.mode=MathematicalAnimationMode::LinearTransformation;
        single.easing=static_cast<int>(Animation::AnimationCurve::EaseInOut);
        single.linearTransformation=configuredFamily;
        MathematicalAnimationConfiguration oneStep=single;
        oneStep.mode=MathematicalAnimationMode::MatrixTransformationSequence;
        oneStep.matrixTransformationSequence=MakeSingleTransformationSequence(
            single.linearTransformation,1.0,single.easing);
        for(double progress:{0.0,0.25,0.5,0.75,1.0})
        {
            const auto a=EvaluateMathematicalAnimation(single,nullptr,nullptr,nullptr,
                Workflow::TemporalEvaluationContext{progress});
            const auto b=EvaluateMathematicalAnimation(oneStep,nullptr,nullptr,nullptr,
                Workflow::TemporalEvaluationContext{progress});
            assert(a.valid && b.valid && a.elements.size()==b.elements.size() &&
                near(a.bounds.left,b.bounds.left) && near(a.bounds.right,b.bounds.right));
            for(std::size_t i=0;i<a.elements.size();++i)
                assert(a.elements[i].path==b.elements[i].path);
        }
    }

    MatrixTransformationSequence maximum;
    for(std::size_t i=0;i<kMaximumMatrixTransformationSteps;++i)
        assert(AddMatrixTransformationStep(maximum)!=0);
    assert(AddMatrixTransformationStep(maximum)==0);
}

void TestNeutralTemporalStepTiming()
{
    using Animation::AnimationCurve;
    const std::array<Workflow::TemporalStepTiming, 3> steps{{
        {11, true, 1.0, AnimationCurve::Linear},
        {12, false, 100.0, AnimationCurve::EaseOut},
        {13, true, 3.0, AnimationCurve::EaseIn},
    }};
    const auto boundary = Workflow::ResolveTemporalStep(
        steps, Workflow::TemporalEvaluationContext{0.25});
    assert(boundary.valid && boundary.hasActiveStep &&
        boundary.id == 13 && boundary.sourceIndex == 2 &&
        boundary.exactBoundary && boundary.linearProgress == 0.0 &&
        boundary.easedProgress == 0.0 && boundary.totalDuration == 4.0);
    const auto middle = Workflow::ResolveTemporalStep(
        steps, Workflow::TemporalEvaluationContext{0.625});
    assert(middle.valid && middle.id == 13 &&
        std::abs(middle.linearProgress - 0.5) < 1.0e-12 &&
        std::abs(middle.easedProgress - 0.25) < 1.0e-7);
    const auto end = Workflow::ResolveTemporalStep(
        steps, Workflow::TemporalEvaluationContext{1.0});
    assert(end.valid && end.id == 13 && end.exactBoundary &&
        end.linearProgress == 1.0 && end.easedProgress == 1.0);

    const std::array<Workflow::TemporalStepTiming, 2> allDisabled{{
        {21, false, 0.0, AnimationCurve::Linear},
        {22, false, -1.0, AnimationCurve::EaseInOut},
    }};
    const auto empty = Workflow::ResolveTemporalStep(
        allDisabled, Workflow::TemporalEvaluationContext{0.5});
    assert(empty.valid && !empty.hasActiveStep && empty.totalDuration == 0.0);

    auto invalid = steps;
    invalid[0].duration = 0.0;
    assert(!Workflow::ResolveTemporalStep(
        invalid, Workflow::TemporalEvaluationContext{0.0}).valid);
}

void TestMatrixSequenceStableEnvelope()
{
    MatrixTransformationSequence rotationSequence;
    rotationSequence.presentation.gridExtent = 4.0;
    MatrixTransformationStep rotation;
    rotation.operation.source = MatrixTransformationSource::Rotation;
    rotation.operation.rotationDegrees = 90.0;
    assert(AddMatrixTransformationStep(rotationSequence, rotation) != 0);
    const auto rotationStart = EvaluateMatrixTransformationSequence(
        rotationSequence, nullptr, Workflow::TemporalEvaluationContext{0.0});
    const auto rotationMiddle = EvaluateMatrixTransformationSequence(
        rotationSequence, nullptr, Workflow::TemporalEvaluationContext{0.5});
    const auto rotationEnd = EvaluateMatrixTransformationSequence(
        rotationSequence, nullptr, Workflow::TemporalEvaluationContext{1.0});
    assert(rotationStart.valid && rotationMiddle.valid && rotationEnd.valid);
    assert(rotationStart.stableBound == rotationMiddle.stableBound &&
        rotationMiddle.stableBound == rotationEnd.stableBound);
    // A 45-degree intermediate square exceeds the endpoint AABB; the stable
    // envelope must conservatively include that expansion.
    assert(rotationMiddle.stableBound > 4.0 * std::sqrt(2.0));

    MatrixTransformationSequence combined;
    MatrixTransformationStep scale;
    scale.operation.source = MatrixTransformationSource::Scale;
    scale.operation.scaleX = 1.75;
    scale.operation.scaleY = 0.5;
    MatrixTransformationStep shear;
    shear.operation.source = MatrixTransformationSource::Shear;
    shear.operation.shearAxis = MatrixShearAxis::Y;
    shear.operation.shearFactor = -0.75;
    MatrixTransformationStep reflection;
    reflection.operation.source = MatrixTransformationSource::Reflection;
    reflection.operation.reflectionAxis = MatrixReflectionAxis::Diagonal;
    assert(AddMatrixTransformationStep(combined, scale) != 0);
    assert(AddMatrixTransformationStep(combined, shear) != 0);
    assert(AddMatrixTransformationStep(combined, reflection) != 0);
    std::optional<double> stable;
    for (const double progress : {0.0, 0.2, 0.4, 0.6, 0.8, 1.0})
    {
        const auto frame = EvaluateMatrixTransformationSequence(combined,
            nullptr, Workflow::TemporalEvaluationContext{progress});
        assert(frame.valid && std::isfinite(frame.stableBound) &&
            frame.stableBound > 0.0);
        if (stable) assert(frame.stableBound == *stable);
        else stable = frame.stableBound;
    }
}

void TestLinearTransformationSemanticLayersAndDirectVector()
{
    using Layer=EvaluatedMathematicalElement::SceneLayer;
    TemporalMatrixTransformationConfiguration config;
    config.source=MatrixTransformationSource::Custom;
    config.customTarget={2.0,0.0,0.0,1.0};
    config.gridExtent=2;
    config.view.showReferenceAxes=true;
    config.view.showReferenceGrid=true;
    config.view.showBasisVectors=true;
    config.view.showBasisGrid=true;
    config.view.showObject=true;
    config.view.showSourceGhost=false;
    config.object.type=MatrixTransformObjectType::Vector;
    config.object.vectorMode=VectorTransformationMode::DirectTransition;
    config.object.vectorTransition.source={1.0,0.0};
    config.object.vectorTransition.target={0.0,2.0};

    auto endpoint=[&](double progress)
    {
        const auto frame=EvaluateTemporalMatrixTransformation(config,nullptr,
            Workflow::TemporalEvaluationContext{progress});
        const auto geometry=BuildLinearTransformGeometry(config,frame);
        assert(geometry.valid);
        bool reference=false,basis=false;
        std::optional<std::pair<double,double>> objectEndpoint;
        for(const auto& element:geometry.elements)
        {
            reference=reference||element.sceneLayer==Layer::Reference;
            basis=basis||element.sceneLayer==Layer::Basis;
            if(element.sceneLayer==Layer::Object&&element.path.size()==2&&
                std::abs(element.path.front().first)<1.0e-12&&
                std::abs(element.path.front().second)<1.0e-12)
                objectEndpoint=element.path.back();
        }
        assert(reference&&basis&&objectEndpoint.has_value());
        return std::pair{*objectEndpoint,geometry.bounds};
    };
    const auto start=endpoint(0.0), middle=endpoint(0.5), end=endpoint(1.0);
    assert(std::abs(start.first.first-1.0)<1.0e-9&&
        std::abs(start.first.second)<1.0e-9);
    assert(std::abs(middle.first.first-0.5)<1.0e-9&&
        std::abs(middle.first.second+1.0)<1.0e-9);
    assert(std::abs(end.first.first)<1.0e-9&&
        std::abs(end.first.second+2.0)<1.0e-9);
    assert(start.second.left==middle.second.left&&
        middle.second.left==end.second.left&&
        start.second.right==end.second.right);

    config.object.vectorTransition.source={0.0,2.0};
    config.object.vectorTransition.target={1.0,0.0};
    const auto reverse=BuildLinearTransformGeometry(config,
        EvaluateTemporalMatrixTransformation(config,nullptr,
            Workflow::TemporalEvaluationContext{0.25}));
    bool found=false;
    for(const auto& element:reverse.elements)
        if(element.sceneLayer==Layer::Object&&element.path.size()==2&&
            std::abs(element.path.front().first)<1.0e-12&&
            std::abs(element.path.front().second)<1.0e-12)
        {
            assert(std::abs(element.path.back().first-0.25)<1.0e-9&&
                std::abs(element.path.back().second+1.5)<1.0e-9);
            found=true; break;
        }
    assert(found);
}

void TestLinearTransformationSemanticTransport()
{
    using namespace Mathematics::FormalTransport;
    MathematicalAnimationConfiguration config;
    config.mode=MathematicalAnimationMode::LinearTransformation;
    auto& linear=config.linearTransformation;
    linear.view.showReferenceAxes=false;
    linear.view.showReferenceGrid=true;
    linear.view.showBasisVectors=false;
    linear.view.showBasisGrid=false;
    linear.view.showObject=true;
    linear.view.showSourceGhost=false;
    linear.object.type=MatrixTransformObjectType::Vector;
    linear.object.vector={3.0,4.0};
    linear.object.vectorMode=VectorTransformationMode::DirectTransition;
    linear.object.vectorTransition={{-1.0,2.0},{5.0,-3.0}};
    TransportSet transport;
    assert(Encode(config,L"x",L"x",nullptr,42,transport));
    assert(sizeof(LinearTransformationSemanticState)<=1024);
    const auto decoded=Decode(transport);
    assert(decoded.available&&
        decoded.configuration.linearTransformation.object.vectorMode==
            VectorTransformationMode::DirectTransition&&
        decoded.configuration.linearTransformation.object.vectorTransition.target.x==5.0&&
        decoded.configuration.linearTransformation.view.showReferenceGrid&&
        !decoded.configuration.linearTransformation.view.showBasisGrid);

    // Missing v1 descriptor has a deterministic legacy mapping and retains
    // the old matrix-vector operation.
    transport.semantic={};
    const auto legacy=Decode(transport);
    assert(legacy.available&&
        legacy.configuration.linearTransformation.object.vectorMode==
            VectorTransformationMode::MatrixTransform&&
        legacy.configuration.linearTransformation.view.showReferenceGrid&&
        !legacy.configuration.linearTransformation.view.showBasisGrid);
    transport.semantic.valid=1;
    transport.semantic.generation=42;
    transport.semantic.vectorMode=999;
    assert(!Decode(transport).available);
}

void TestProductionFormalTransportPairReconstruction()
{
    using namespace Mathematics::FormalTransport;
    using Layer=EvaluatedMathematicalElement::SceneLayer;
    MathematicalAnimationConfiguration canonical;
    canonical.mode=MathematicalAnimationMode::LinearTransformation;
    canonical.easing=0;
    auto& linear=canonical.linearTransformation;
    linear.view.showReferenceAxes=false;
    linear.view.showReferenceGrid=true;
    linear.view.showBasisVectors=false;
    linear.view.showBasisGrid=false;
    linear.view.showSourceGhost=false;
    linear.object.type=MatrixTransformObjectType::Vector;
    linear.object.vector={1.0,0.0};
    linear.object.vectorMode=VectorTransformationMode::DirectTransition;
    linear.object.vectorTransition={{1.0,0.0},{0.0,2.0}};

    TransportSet single;
    assert(Encode(canonical,L"",L"",nullptr,73,single));
    auto sequence=UnavailableSequence(73);
    MirrorSingleSharedPayloadToSequence(single,sequence);
    assert(sequence.semantic.valid==1&&
        sequence.semantic.generation==single.header.generation&&
        std::memcmp(&sequence.semantic,&single.semantic,
            sizeof(single.semantic))==0);

    // Reproduce production write order: v2 commits first, then the inactive
    // sequence writer touches the shared descriptor before its unavailable
    // header. The effective Host descriptor must remain the active payload.
    TransportSet host=single;
    host.semantic=sequence.semantic;
    const auto reconstructed=Decode(host);
    assert(reconstructed.available&&
        reconstructed.configuration.linearTransformation.object.type==
            MatrixTransformObjectType::Vector&&
        reconstructed.configuration.linearTransformation.object.vectorMode==
            VectorTransformationMode::DirectTransition&&
        reconstructed.configuration.linearTransformation.object.
            vectorTransition.source.x==1.0&&
        reconstructed.configuration.linearTransformation.object.
            vectorTransition.target.y==2.0);
    const auto geometry=EvaluateMathematicalAnimation(
        reconstructed.configuration,nullptr,nullptr,nullptr,
        Workflow::TemporalEvaluationContext{0.5});
    bool endpointFound=false;
    for(const auto& element:geometry.elements)
        if(element.sceneLayer==Layer::Object&&element.path.size()==2&&
            std::abs(element.path.front().first)<1.0e-12&&
            std::abs(element.path.front().second)<1.0e-12&&
            std::abs(element.path.back().first-0.5)<1.0e-9&&
            std::abs(element.path.back().second+1.0)<1.0e-9)
        { endpointFound=true; break; }
    assert(geometry.valid&&endpointFound);

    canonical.linearTransformation.object.vectorMode=
        VectorTransformationMode::MatrixTransform;
    assert(Encode(canonical,L"",L"",nullptr,74,single));
    sequence=UnavailableSequence(74);
    MirrorSingleSharedPayloadToSequence(single,sequence);
    host=single; host.semantic=sequence.semantic;
    assert(Decode(host).configuration.linearTransformation.object.vectorMode==
        VectorTransformationMode::MatrixTransform);
}

void TestReferenceAndBasisGridSemantics()
{
    using Layer=EvaluatedMathematicalElement::SceneLayer;
    const auto near=[](double left,double right)
        { return std::abs(left-right)<1.0e-8; };
    const auto hasPath=[&](const EvaluatedMathematicalGeometry& geometry,
        Layer layer,Vector2 first,Vector2 last)
    {
        return std::any_of(geometry.elements.begin(),geometry.elements.end(),
            [&](const auto& element)
            {
                return element.sceneLayer==layer&&element.path.size()==2&&
                    near(element.path[0].first,first.x)&&
                    near(element.path[0].second,-first.y)&&
                    near(element.path[1].first,last.x)&&
                    near(element.path[1].second,-last.y);
            });
    };
    const auto geometryFor=[&](Matrix2x2 matrix)
    {
        TemporalMatrixTransformationConfiguration config;
        config.source=MatrixTransformationSource::Custom;
        config.customTarget=matrix;
        config.gridExtent=2;
        config.view.showReferenceAxes=false;
        config.view.showReferenceGrid=true;
        config.view.showBasisVectors=false;
        config.view.showBasisGrid=true;
        config.view.showObject=false;
        return BuildLinearTransformGeometry(config,
            EvaluateTemporalMatrixTransformation(config,nullptr,
                Workflow::TemporalEvaluationContext{1.0}));
    };
    for(const Matrix2x2 matrix:std::array<Matrix2x2,4>{
            Matrix2x2{0,-1,1,0}, Matrix2x2{1,1,0,1},
            Matrix2x2{-1,0,0,1}, Matrix2x2{1,0,0,0}})
    {
        const auto geometry=geometryFor(matrix);
        assert(geometry.valid&&hasPath(geometry,Layer::Reference,
            {-2,1},{2,1}));
        const auto transformedFirst=TransformVector(matrix,{-2,1});
        const auto transformedLast=TransformVector(matrix,{2,1});
        assert(hasPath(geometry,Layer::Basis,transformedFirst,transformedLast));
    }

    // The operation type is canonical: the same source vector follows the
    // matrix evaluator or direct A-to-B interpolation, never an inferred map.
    TemporalMatrixTransformationConfiguration matrixMode;
    matrixMode.source=MatrixTransformationSource::Rotation;
    matrixMode.rotationDegrees=90.0;
    matrixMode.view.showReferenceAxes=false;
    matrixMode.view.showReferenceGrid=false;
    matrixMode.view.showBasisVectors=false;
    matrixMode.view.showBasisGrid=false;
    matrixMode.view.showSourceGhost=false;
    matrixMode.object.type=MatrixTransformObjectType::Vector;
    matrixMode.object.vector={1,0};
    const auto matrixGeometry=BuildLinearTransformGeometry(matrixMode,
        EvaluateTemporalMatrixTransformation(matrixMode,nullptr,
            Workflow::TemporalEvaluationContext{1.0}));
    assert(hasPath(matrixGeometry,Layer::Object,{0,0},{0,1}));
    matrixMode.object.vectorMode=VectorTransformationMode::DirectTransition;
    matrixMode.object.vectorTransition={{1,0},{0,1}};
    const auto directGeometry=BuildLinearTransformGeometry(matrixMode,
        EvaluateTemporalMatrixTransformation(matrixMode,nullptr,
            Workflow::TemporalEvaluationContext{0.5}));
    assert(hasPath(directGeometry,Layer::Object,{0,0},{0.5,0.5}));
}
}

int main()
{
    TestBasicConstructionAndDelay();
    TestFractionConstruction();
    TestFractionBaselineAndGeometry();
    TestSharedViewportTransform();
    TestFormulaTransitionStableViewport();
    TestSuperscriptOrder();
    TestCorrespondenceDeterminism();
    TestSimpleFormulaTransition();
    TestExplicitSplitMerge();
    TestMatrixConstruction();
    TestBounds();
    TestPreviewFormalSharedEvaluation();
    TestExpressionValuedMatrices();
    TestBoundedFormalTransport();
    TestSharedProductionEvaluator();
    TestTemporalLinearTransformation();
    TestMatrixTransformationSequence();
    TestNeutralTemporalStepTiming();
    TestMatrixSequenceStableEnvelope();
    TestTransformableObjects();
    TestLinearTransformationSemanticLayersAndDirectVector();
    TestLinearTransformationSemanticTransport();
    TestProductionFormalTransportPairReconstruction();
    TestReferenceAndBasisGridSemantics();
    std::cout << "MathematicalAnimationTests passed\n";
}
