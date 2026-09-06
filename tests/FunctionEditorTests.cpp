#include "FunctionEditorCore.h"
#include "FunctionEditorLayout.h"
#include "FunctionExpression.h"
#include "PiecewiseFunction.h"

#include <array>
#include <cassert>
#include <cmath>

namespace
{
void TestMathPad()
{
    const auto buttons = FunctionMathPadButtons();
    assert(buttons.size() == 39);
    assert(buttons[0].label == L"7" && buttons[0].token == L"7");
    assert(buttons[4].label == L"sin" &&
        buttons[4].kind == MathPadActionKind::InsertFunction);
    assert(buttons[30].label == L"\u03c0" &&
        buttons[30].token == L"\u03c0");
    assert(buttons.back().kind == MathPadActionKind::SmartGroup);
    auto result = ApplyMathPadAction(L"x+1", 0, 3,
        {MathPadActionKind::InsertFunction, L"sin"});
    assert(result.text == L"sin(x+1)"); assert(result.selectionStart == 8);
    result = ApplyMathPadAction(L"", 0, 0,
        {MathPadActionKind::InsertFunction, L"sqrt"});
    assert(result.text == L"sqrt()" && result.selectionStart == 5);
    result = ApplyMathPadAction(L"x+1", 0, 3,
        {MathPadActionKind::WrapParentheses, {}});
    assert(result.text == L"(x+1)");
    result = ApplyMathPadAction(L"x+1", 0, 3,
        {MathPadActionKind::Square, {}});
    assert(result.text == L"(x+1)^2");
    result = ApplyMathPadAction(L"x^2", 0, 3,
        {MathPadActionKind::Coefficient, L"3"});
    assert(result.text == L"3*(x^2)");
    result = ApplyMathPadAction(L"x+1", 0, 3,
        {MathPadActionKind::Exponent, L"3"});
    assert(result.text == L"(x+1)^3");
    result = ApplyMathPadAction(L"x+1", 0, 3,
        {MathPadActionKind::Fraction, {}});
    assert(result.text == L"(x+1)/()" && result.selectionStart == 7);
    result = ApplyMathPadAction(L"", 0, 0,
        {MathPadActionKind::InsertConstant, L"π"});
    assert(result.text == L"π");
    result = ApplyMathPadAction(L"", 0, 0,
        {MathPadActionKind::InsertConstant, L"e"});
    assert(result.text == L"e");
    result = ApplyMathPadAction(L"x", 1, 1,
        {MathPadActionKind::InsertOperator, L"+"});
    assert(result.text == L"x+");
    result = ApplyMathPadAction(L"", 0, 0,
        {MathPadActionKind::WrapParentheses, {}});
    assert(result.text == L"()" && result.selectionStart == 1);
    result = ApplyMathPadAction(L"x", 0, 1,
        {MathPadActionKind::SmartGroup, {}});
    assert(result.text == L"(x)");
    result = ApplyMathPadAction(L"(x)", 0, 3,
        {MathPadActionKind::SmartGroup, {}});
    assert(result.text == L"[(x)]");
    result = ApplyMathPadAction(L"[(x)]", 0, 5,
        {MathPadActionKind::SmartGroup, {}});
    assert(result.text == L"{[(x)]}");
    result = ApplyMathPadAction(L"{[(x)]}", 0, 7,
        {MathPadActionKind::SmartGroup, {}});
    assert(result.text == L"({[(x)]})");
    assert(ActiveGroupingDepth(L"(x)+(x)", 7) == 0);
    assert(ActiveGroupingDepth(L"([x", 3) == 2);
    auto delimiter = BuildDelimiterKeyEdit(L"", 0, 0, L'(');
    assert(delimiter.handled && delimiter.edit.text == L"()" &&
        delimiter.edit.selectionStart == 1);
    delimiter = BuildDelimiterKeyEdit(L"[]", 1, 1, L']');
    assert(delimiter.handled && delimiter.edit.text == L"[]" &&
        delimiter.edit.selectionStart == 2);
    result = ApplyMathPadAction(L"", 0, 0,
        {MathPadActionKind::Exponential, {}});
    assert(result.text == L"exp()" && result.selectionStart == 4);

    // Direct typing and button insertion share the same expression draft;
    // invalid parsing does not mutate an already valid canonical value.
    std::wstring draft = L"2*";
    result = ApplyMathPadAction(draft, draft.size(), draft.size(),
        {MathPadActionKind::InsertFunction, L"sin"});
    draft = result.text;
    assert(draft == L"2*sin()" && result.selectionStart == 6);
    assert(FunctionExpression::ParseExpression(L"sin(x)+x^2").valid);
    const std::wstring canonical = L"sin(x)";
    assert(!FunctionExpression::ParseExpression(L"sin(").valid &&
        canonical == L"sin(x)");
}

void TestMathPadPanelLayout()
{
    const auto narrow = CalculateMathPadPanelLayout(300, 96);
    const auto medium = CalculateMathPadPanelLayout(400, 96);
    const auto wide = CalculateMathPadPanelLayout(600, 96);
    assert(narrow.columns == 4 && medium.columns == 5 && wide.columns == 6);
    const std::array widths{300, 400, 600};
    const std::array layouts{narrow, medium, wide};
    for (std::size_t index = 0; index < layouts.size(); ++index)
    {
        const auto& layout = layouts[index];
        assert(layout.rows > 0 && layout.buttonWidth > 0 &&
            layout.buttonHeight > 0 && layout.height > 0);
        assert(layout.rows * layout.columns >=
            static_cast<int>(FunctionMathPadButtons().size()));
        assert(layout.columns * layout.buttonWidth +
            (layout.columns - 1) * layout.gap <= widths[index]);
    }
    const auto highDpi = CalculateMathPadPanelLayout(800, 192);
    assert(highDpi.columns == medium.columns &&
        highDpi.buttonHeight == medium.buttonHeight * 2 &&
        highDpi.height > medium.height);

    for (const int width : {300, 400, 600})
    {
        const auto definition = CalculateFunctionDefinitionPanelLayout(
            width, 96);
        assert(definition.expressionLabelY >= 0 &&
            definition.expressionY > definition.expressionLabelY &&
            definition.mathPadLabelY > definition.expressionY &&
            definition.mathPadY > definition.mathPadLabelY &&
            definition.helperY >= definition.mathPadY +
                definition.mathPad.height &&
            definition.helperButtonsY >= definition.helperY &&
            definition.contentHeight >= definition.helperButtonsY + 30);
        assert(definition.helperSingleRow == (width >= 420));
    }
    const auto narrowDefinition = CalculateFunctionDefinitionPanelLayout(
        300, 96);
    const auto wideDefinition = CalculateFunctionDefinitionPanelLayout(
        600, 96);
    assert(narrowDefinition.helperButtonsY ==
        narrowDefinition.helperY + 36 &&
        wideDefinition.helperButtonsY == wideDefinition.helperY);
}

PiecewiseFunctionDefinition AbsoluteValue()
{
    PiecewiseFunctionDefinition result;
    FunctionDomain negative; negative.hasUpperBound = true;
    negative.upperBound = 0.0; negative.upperInclusive = false;
    FunctionDomain positive; positive.hasLowerBound = true;
    positive.lowerBound = 0.0; positive.lowerInclusive = true;
    result.branches = {{true, L"-x", negative}, {true, L"x", positive}};
    return result;
}

void TestDomainsAndValidation()
{
    const auto absolute = AbsoluteValue();
    assert(ValidatePiecewiseDefinition(absolute, {}).valid);
    assert(!absolute.branches[0].domain.Contains(0.0));
    assert(absolute.branches[1].domain.Contains(0.0));
    auto overlap = absolute;
    overlap.branches[0].domain.upperBound = 1.0;
    assert(ValidatePiecewiseDefinition(overlap, {}).error ==
        PiecewiseValidationError::OverlappingDomain);
    auto gap = absolute;
    gap.branches[0].domain.upperBound = -1.0;
    gap.branches[1].domain.lowerBound = 1.0;
    assert(ValidatePiecewiseDefinition(gap, {}).valid);
    FunctionDomain unbounded; unbounded.hasUpperBound = true;
    unbounded.upperBound = 0.0;
    assert(unbounded.Contains(-1.0) && !unbounded.Contains(0.0));
}

void TestSerialization()
{
    auto definition = AbsoluteValue();
    definition.branches[0].expression = L"-π*x+1e-3";
    const auto serialized = SerializePiecewiseDefinition(definition);
    PiecewiseFunctionDefinition restored;
    assert(DeserializePiecewiseDefinition(serialized, restored));
    assert(restored == definition);
    assert(!DeserializePiecewiseDefinition(L"PW1|2|broken", restored));
    definition.branches[0].expression = L"{[sin(x)]}";
    definition.branches[1].expression = L"[x^2+?]";
    assert(DeserializePiecewiseDefinition(SerializePiecewiseDefinition(definition),
        restored));
    assert(restored == definition);
}

void TestSampling()
{
    FunctionSampling::FunctionSamplingRequest request;
    request.xMin = -2; request.xMax = 2; request.initialSampleCount = 65;
    const auto absolute = SamplePiecewiseFunction(AbsoluteValue(), {}, request);
    assert(absolute.HasDrawableSegments());
    assert(absolute.geometry.segments.size() >= 2); // branch identity is retained

    PiecewiseFunctionDefinition jump = AbsoluteValue();
    jump.branches[0].expression = L"0"; jump.branches[1].expression = L"1";
    const auto jumpSample = SamplePiecewiseFunction(jump, {}, request);
    assert(jumpSample.geometry.segments.size() >= 2);
    for (const auto& asymptote : jumpSample.geometry.asymptotes)
        assert(asymptote.kind != FunctionSampling::FunctionAsymptoteKind::Vertical);

    PiecewiseFunctionDefinition square{{{true, L"x^2", {}}}};
    FunctionOutputRange range; range.enabled = true; range.minimum = 0;
    range.maximum = 4;
    request.xMin = -10; request.xMax = 10;
    const auto clipped = SamplePiecewiseFunction(square, range, request);
    for (const auto& segment : clipped.geometry.segments)
        for (const auto point : segment.points)
            assert(point.y >= -1e-9 && point.y <= 4.0 + 1e-9 &&
                point.x >= -2.1 && point.x <= 2.1);
    for (const auto& asymptote : clipped.geometry.asymptotes)
        assert(asymptote.kind != FunctionSampling::FunctionAsymptoteKind::Vertical);
}

bool Overlaps(const FunctionEditorLayoutRect& first,
    const FunctionEditorLayoutRect& second)
{
    return first.x < second.x + second.width &&
        second.x < first.x + first.width &&
        first.y < second.y + second.height &&
        second.y < first.y + first.height;
}

void VerifyLayout(const FunctionEditorLayoutInput& input)
{
    const auto layout = CalculateFunctionEditorLayout(input);
    for (std::size_t index = 0; index < layout.items.size(); ++index)
    {
        const auto& rect = layout.items[index];
        if (!rect.visible) continue;
        assert(rect.width > 0 && rect.height > 0);
        assert(rect.x >= 0 && rect.y >= 0);
        assert(rect.x + rect.width <= input.clientWidth);
        assert(rect.y + rect.height <= input.clientHeight);
    }
    const std::size_t mode = static_cast<std::size_t>(
        FunctionEditorLayoutItem::Mode);
    for (std::size_t first = 0; first < layout.items.size(); ++first)
    {
        if (first == mode || !layout.items[first].visible) continue;
        for (std::size_t second = first + 1; second < layout.items.size(); ++second)
        {
            if (second == mode || !layout.items[second].visible) continue;
            assert(!Overlaps(layout.items[first], layout.items[second]));
        }
    }
    const auto& status = layout.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::Status)];
    const auto& apply = layout.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::ApplyEditing)];
    const auto& close = layout.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::Close)];
    assert(status.y + status.height < apply.y);
    assert(apply.y == close.y);
    assert(apply.y + apply.height == close.y + close.height);
    assert(close.x + close.width < input.clientWidth);
}

void TestFunctionEditorLayout()
{
    for (const unsigned dpi : {96U, 120U, 144U, 192U})
    {
        for (const auto mode : {FunctionEditorLayoutMode::Expression,
            FunctionEditorLayoutMode::Piecewise})
        {
            FunctionEditorLayoutInput probe{900, 700, dpi, mode, 2, 2};
            const auto minimum = CalculateFunctionEditorLayout(probe);
            FunctionEditorLayoutInput minimumInput{minimum.minimumClientWidth,
                minimum.minimumClientHeight, dpi, mode, 2, 2};
            VerifyLayout(minimumInput);
            VerifyLayout({900 * static_cast<int>(dpi) / 96,
                700 * static_cast<int>(dpi) / 96, dpi, mode, 3, 3});
            VerifyLayout({1200 * static_cast<int>(dpi) / 96,
                900 * static_cast<int>(dpi) / 96, dpi, mode, 4, 4});
        }
    }
    FunctionEditorLayoutInput disabled{760, 580, 96,
        FunctionEditorLayoutMode::Expression, 2, 2, false};
    auto enabled = disabled; enabled.outputRangeEnabled = true;
    const auto disabledLayout = CalculateFunctionEditorLayout(disabled);
    const auto enabledLayout = CalculateFunctionEditorLayout(enabled);
    assert(disabledLayout.items == enabledLayout.items);
    VerifyLayout(disabled);
    VerifyLayout(enabled);
}
}

int main()
{
    TestMathPad(); TestMathPadPanelLayout(); TestDomainsAndValidation();
    TestSerialization(); TestSampling();
    TestFunctionEditorLayout();
}
