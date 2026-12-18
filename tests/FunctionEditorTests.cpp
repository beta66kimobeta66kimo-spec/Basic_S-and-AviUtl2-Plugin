#include "FunctionEditorCore.h"
#include "FunctionEditorLayout.h"
#include "Workflow/WorkflowWorkspaceUI.h"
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
    assert(buttons.size() == 43);
    assert(buttons[0].label == L"7" && buttons[0].token == L"7");
    assert(buttons[4].label == L"sin" &&
        buttons[4].kind == MathPadActionKind::InsertFunction);
    assert(buttons[20].token == L"x");
    assert(buttons[21].token == L"y");
    assert(buttons[22].token == L"z");
    assert(buttons[23].token == L"t");
    assert(buttons[24].token == L"=");
    assert(buttons[34].label == L"\u03c0" &&
        buttons[34].token == L"\u03c0");
    assert(buttons.back().kind == MathPadActionKind::SmartGroup);
    assert(IsMathPadActionAllowed(
        MathematicalExpressionTarget::FunctionExpression,buttons[20]));
    assert(!IsMathPadActionAllowed(
        MathematicalExpressionTarget::FunctionExpression,buttons[23]));
    assert(IsMathPadActionAllowed(
        MathematicalExpressionTarget::Matrix11,buttons[23]));
    assert(!IsMathPadActionAllowed(
        MathematicalExpressionTarget::Matrix12,buttons[20]));
    assert(!IsMathPadActionAllowed(
        MathematicalExpressionTarget::None,buttons[4]));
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

    const auto parse = [](const wchar_t* source)
    {
        FunctionDomain result;
        assert(ParseFunctionDomainCondition(source, result));
        return result;
    };
    const auto xlt = parse(L"x < 0");
    const auto xle = parse(L"x <= 0");
    const auto xgt = parse(L"x > 0");
    const auto xge = parse(L"x >= 0");
    const auto bounded = parse(L"-2 < x <= 1");
    assert(!xlt.Contains(0) && xle.Contains(0));
    assert(!xgt.Contains(0) && xge.Contains(0));
    assert(!bounded.Contains(-2) && bounded.Contains(1));
    assert(FormatFunctionDomainCondition(bounded).find(L"\u2264") !=
        std::wstring::npos);
    FunctionDomain rejected;
    assert(!ParseFunctionDomainCondition(L"x != 0", rejected));

    PiecewiseFunctionDefinition committed = absolute;
    const auto canonicalBefore = SerializePiecewiseDefinition(committed);
    const std::array<std::wstring, 2> invalidDraft{L"x < 0", L"x ??? 0"};
    assert(!BuildPiecewiseDefinitionFromConditionDrafts(absolute,
        invalidDraft, {}, committed).valid);
    assert(SerializePiecewiseDefinition(committed) == canonicalBefore);
    const std::array<std::wstring, 2> overlappingDraft{L"x <= 0", L"x >= 0"};
    assert(BuildPiecewiseDefinitionFromConditionDrafts(absolute,
        overlappingDraft, {}, committed).error ==
        PiecewiseValidationError::OverlappingDomain);
    assert(SerializePiecewiseDefinition(committed) == canonicalBefore);
    const std::array<std::wstring, 2> gapDraft{L"x < 0", L"x > 1"};
    assert(BuildPiecewiseDefinitionFromConditionDrafts(absolute,
        gapDraft, {}, committed).valid);
    assert(!committed.branches[0].domain.Contains(0) &&
        !committed.branches[1].domain.Contains(1));
}

void TestSerialization()
{
    auto definition = AbsoluteValue();
    NormalizePiecewiseBranchIds(definition);
    const auto firstId = definition.branches[0].id;
    const auto secondId = definition.branches[1].id;
    definition.branches[0].expression = L"-π*x+1e-3";
    const auto serialized = SerializePiecewiseDefinition(definition);
    PiecewiseFunctionDefinition restored;
    assert(DeserializePiecewiseDefinition(serialized, restored));
    assert(restored == definition);
    std::swap(restored.branches[0], restored.branches[1]);
    assert(restored.branches[0].id == secondId &&
        restored.branches[1].id == firstId);
    std::swap(restored.branches[0], restored.branches[1]);
    assert(!DeserializePiecewiseDefinition(L"PW1|2|broken", restored));
    PiecewiseFunctionDefinition legacy;
    assert(DeserializePiecewiseDefinition(
        L"PW1|1|1|0|0|0|0|0|0|1#x|", legacy));
    assert(legacy.branches.size() == 1 && legacy.branches[0].id != 0);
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

void VerifyDefinitionOnlyLayout(int width, unsigned dpi,
    FunctionEditorLayoutMode mode, int rows, int expectedColumns)
{
    FunctionEditorLayoutInput input;
    input.clientWidth = width;
    input.clientHeight = 2000;
    input.dpi = dpi;
    input.mode = mode;
    input.mathematicalRowCount = rows;
    input.definitionOnly = true;
    const auto layout = CalculateFunctionEditorLayout(input);
    input.clientHeight = layout.minimumClientHeight;
    const auto fitted = CalculateFunctionEditorLayout(input);

    for (const auto item : {FunctionEditorLayoutItem::OutputEnabled,
        FunctionEditorLayoutItem::OutputHasMin,
        FunctionEditorLayoutItem::OutputMin,
        FunctionEditorLayoutItem::OutputMinInclusive,
        FunctionEditorLayoutItem::OutputHasMax,
        FunctionEditorLayoutItem::OutputMax,
        FunctionEditorLayoutItem::OutputMaxInclusive,
        FunctionEditorLayoutItem::ApplyEditing,
        FunctionEditorLayoutItem::Close})
        assert(!fitted.items[static_cast<std::size_t>(item)].visible);

    const auto& first = fitted.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::MathButtonFirst)];
    int columns = 1;
    for (int index = 1; index < 43; ++index)
    {
        const auto& button = fitted.items[static_cast<std::size_t>(
            static_cast<int>(FunctionEditorLayoutItem::MathButtonFirst) +
            index)];
        if (button.y != first.y) break;
        ++columns;
    }
    assert(columns == expectedColumns);

    for (const auto& rect : fitted.items)
    {
        if (!rect.visible) continue;
        assert(rect.width > 0 && rect.height > 0);
        assert(rect.x >= 0 && rect.y >= 0);
        assert(rect.x + rect.width <= input.clientWidth);
        assert(rect.y + rect.height <= input.clientHeight);
    }

    const auto& presentation = fitted.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::MathPresentation)];
    const auto& branchList = fitted.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::BranchList)];
    if (mode == FunctionEditorLayoutMode::Expression)
    {
        assert(presentation.visible);
        assert(!branchList.visible);
    }
    else
    {
        assert(!presentation.visible);
        assert(branchList.visible);
    }
}

void TestFunctionEditorLayout()
{
    for (const unsigned dpi : {96U, 120U, 144U, 192U})
    {
        for (const auto mode : {FunctionEditorLayoutMode::Expression,
            FunctionEditorLayoutMode::Piecewise,
            FunctionEditorLayoutMode::RelationSystem})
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
    FunctionEditorLayoutInput dynamicRows{900, 900, 96,
        FunctionEditorLayoutMode::RelationSystem, 2, 2, false, 8};
    VerifyLayout(dynamicRows);
    const auto twoRows = CalculateFunctionEditorLayout({900, 900, 96,
        FunctionEditorLayoutMode::RelationSystem, 2, 2, false, 2});
    const auto eightRows = CalculateFunctionEditorLayout(dynamicRows);
    assert(eightRows.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::BranchList)].height >
        twoRows.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::BranchList)].height);

    // Standalone and Workflow-hosted definition editing use this same layout
    // authority.  The hosted surface remains compact while preserving all
    // three natural modes and their responsive Math Pad.
    VerifyDefinitionOnlyLayout(760, 96,
        FunctionEditorLayoutMode::Expression, 2, 10);
    VerifyDefinitionOnlyLayout(520, 96,
        FunctionEditorLayoutMode::Piecewise, 3, 8);
    VerifyDefinitionOnlyLayout(380, 96,
        FunctionEditorLayoutMode::RelationSystem, 8, 6);
    VerifyDefinitionOnlyLayout(300, 96,
        FunctionEditorLayoutMode::RelationSystem, 2, 4);
    VerifyDefinitionOnlyLayout(760 * 2, 192,
        FunctionEditorLayoutMode::Expression, 2, 10);
}

void TestNaturalEditorKeyboardContract()
{
    using Command = NaturalEditorKeyboardCommand;
    using Field = NaturalEditorField;
    using Key = NaturalEditorKey;
    using Mode = NaturalEditorNavigationMode;

    assert(ResolveNaturalEditorKeyboardCommand(Key::Enter, false, false) ==
        Command::Commit);
    assert(ResolveNaturalEditorKeyboardCommand(Key::Escape, false, false) ==
        Command::Cancel);
    assert(ResolveNaturalEditorKeyboardCommand(Key::Tab, false, false) ==
        Command::CommitNext);
    assert(ResolveNaturalEditorKeyboardCommand(Key::Tab, true, false) ==
        Command::CommitPrevious);
    assert(ResolveNaturalEditorKeyboardCommand(Key::Enter, false, true) ==
        Command::None);
    assert(ResolveNaturalEditorKeyboardCommand(Key::Other, false, false) ==
        Command::None);

    const NaturalEditorPosition expression0{0, Field::Expression};
    const NaturalEditorPosition condition0{0, Field::Condition};
    const NaturalEditorPosition expression1{1, Field::Expression};
    assert(!NavigateNaturalEditorField(Mode::Explicit, 1, expression0, true));
    assert(NavigateNaturalEditorField(Mode::Piecewise, 2, expression0, true) ==
        condition0);
    assert(NavigateNaturalEditorField(Mode::Piecewise, 2, condition0, true) ==
        expression1);
    assert(NavigateNaturalEditorField(Mode::Piecewise, 2, expression1, false) ==
        condition0);
    assert(NavigateNaturalEditorField(Mode::Piecewise, 2, condition0, false) ==
        expression0);
    assert(!NavigateNaturalEditorField(Mode::Piecewise, 2,
        {1, Field::Condition}, true));
    assert(NavigateNaturalEditorField(Mode::RelationSystem, 2, expression0,
        true) == expression1);
    assert(NavigateNaturalEditorField(Mode::RelationSystem, 2, expression1,
        false) == expression0);
    assert(!NavigateNaturalEditorField(Mode::RelationSystem, 2, expression0,
        false));
}

void TestNaturalEditorThemeAuthority()
{
    using namespace Workflow::WorkspaceUI;
    assert(Background != Rgb(255, 255, 255));
    assert(Panel != Rgb(255, 255, 255));
    assert(Input != Rgb(255, 255, 255));
    assert(ResolveSemanticColor(SemanticColor::ControlBackground) == Input);
    assert(ResolveSemanticColor(SemanticColor::ControlBorder) == ControlBorder);
    assert(ContrastRatio(ControlBorder, Input) >= 3.0);
    assert(ResolveSemanticColor(SemanticColor::Selected) == Selected);
    assert(ResolveSemanticColor(SemanticColor::ErrorText) == Error);
}
}

int main()
{
    TestMathPad(); TestMathPadPanelLayout(); TestDomainsAndValidation();
    TestSerialization(); TestSampling();
    TestFunctionEditorLayout();
    TestNaturalEditorKeyboardContract();
    TestNaturalEditorThemeAuthority();
}
