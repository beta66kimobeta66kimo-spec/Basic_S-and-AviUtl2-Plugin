#include "FunctionEditorCore.h"

#include <algorithm>
#include <array>
#include <vector>

namespace
{
constexpr std::array kFunctionMathPadButtons{
    MathPadButtonDefinition{L"7",MathPadActionKind::InsertToken,L"7"},
    MathPadButtonDefinition{L"8",MathPadActionKind::InsertToken,L"8"},
    MathPadButtonDefinition{L"9",MathPadActionKind::InsertToken,L"9"},
    MathPadButtonDefinition{L"/",MathPadActionKind::InsertOperator,L"/"},
    MathPadButtonDefinition{L"sin",MathPadActionKind::InsertFunction,L"sin"},
    MathPadButtonDefinition{L"asin",MathPadActionKind::InsertFunction,L"asin"},
    MathPadButtonDefinition{L"4",MathPadActionKind::InsertToken,L"4"},
    MathPadButtonDefinition{L"5",MathPadActionKind::InsertToken,L"5"},
    MathPadButtonDefinition{L"6",MathPadActionKind::InsertToken,L"6"},
    MathPadButtonDefinition{L"*",MathPadActionKind::InsertOperator,L"*"},
    MathPadButtonDefinition{L"cos",MathPadActionKind::InsertFunction,L"cos"},
    MathPadButtonDefinition{L"acos",MathPadActionKind::InsertFunction,L"acos"},
    MathPadButtonDefinition{L"1",MathPadActionKind::InsertToken,L"1"},
    MathPadButtonDefinition{L"2",MathPadActionKind::InsertToken,L"2"},
    MathPadButtonDefinition{L"3",MathPadActionKind::InsertToken,L"3"},
    MathPadButtonDefinition{L"-",MathPadActionKind::InsertOperator,L"-"},
    MathPadButtonDefinition{L"tan",MathPadActionKind::InsertFunction,L"tan"},
    MathPadButtonDefinition{L"atan",MathPadActionKind::InsertFunction,L"atan"},
    MathPadButtonDefinition{L"0",MathPadActionKind::InsertToken,L"0"},
    MathPadButtonDefinition{L".",MathPadActionKind::InsertToken,L"."},
    MathPadButtonDefinition{L"x",MathPadActionKind::InsertToken,L"x"},
    MathPadButtonDefinition{L"y",MathPadActionKind::InsertToken,L"y"},
    MathPadButtonDefinition{L"z",MathPadActionKind::InsertToken,L"z"},
    MathPadButtonDefinition{L"t",MathPadActionKind::InsertToken,L"t"},
    MathPadButtonDefinition{L"=",MathPadActionKind::InsertOperator,L"="},
    MathPadButtonDefinition{L"+",MathPadActionKind::InsertOperator,L"+"},
    MathPadButtonDefinition{L"sqrt",MathPadActionKind::InsertFunction,L"sqrt"},
    MathPadButtonDefinition{L"abs",MathPadActionKind::InsertFunction,L"abs"},
    MathPadButtonDefinition{L"(",MathPadActionKind::InsertToken,L"("},
    MathPadButtonDefinition{L")",MathPadActionKind::InsertToken,L")"},
    MathPadButtonDefinition{L"^",MathPadActionKind::InsertOperator,L"^"},
    MathPadButtonDefinition{L"( )",MathPadActionKind::WrapParentheses,L""},
    MathPadButtonDefinition{L"exp",MathPadActionKind::Exponential,L""},
    MathPadButtonDefinition{L"ln",MathPadActionKind::InsertFunction,L"ln"},
    MathPadButtonDefinition{L"\u03c0",MathPadActionKind::InsertConstant,L"\u03c0"},
    MathPadButtonDefinition{L"e",MathPadActionKind::InsertConstant,L"e"},
    MathPadButtonDefinition{L"x^2",MathPadActionKind::Square,L""},
    MathPadButtonDefinition{L"x^3",MathPadActionKind::Cube,L""},
    MathPadButtonDefinition{L"a/b",MathPadActionKind::Fraction,L""},
    MathPadButtonDefinition{L"log",MathPadActionKind::InsertFunction,L"log"},
    MathPadButtonDefinition{L"[ ]",MathPadActionKind::WrapBrackets,L""},
    MathPadButtonDefinition{L"{ }",MathPadActionKind::WrapBraces,L""},
    MathPadButtonDefinition{L"Smart",MathPadActionKind::SmartGroup,L""}
};

MathPadEditResult Replace(const std::wstring& source, std::size_t begin,
    std::size_t end, const std::wstring& replacement, std::size_t caretOffset)
{
    begin = (std::min)(begin, source.size());
    end = (std::min)((std::max)(begin, end), source.size());
    MathPadEditResult result;
    result.text = source.substr(0, begin) + replacement + source.substr(end);
    result.selectionStart = result.selectionEnd = begin +
        (std::min)(caretOffset, replacement.size());
    return result;
}
}

std::span<const MathPadButtonDefinition> FunctionMathPadButtons() noexcept
{
    return kFunctionMathPadButtons;
}

bool IsMathPadActionAllowed(MathematicalExpressionTarget target,
    const MathPadButtonDefinition& button) noexcept
{
    if (target == MathematicalExpressionTarget::None) return false;
    if (button.kind != MathPadActionKind::InsertToken &&
        button.kind != MathPadActionKind::InsertOperator) return true;
    if (button.token == L"=") return false;
    if (target == MathematicalExpressionTarget::FunctionExpression)
        return button.token != L"y" && button.token != L"z" &&
            button.token != L"t";
    return button.token != L"x" && button.token != L"y" &&
        button.token != L"z";
}

MathPadPanelLayout CalculateMathPadPanelLayout(int availableWidth,
    int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    const int width = (std::max)(availableWidth, 1);
    const int gap = scale(6);
    int columns = width >= scale(520) ? 6 : width >= scale(340) ? 5 : 4;
    columns = (std::max)(columns, 1);
    const int rows = static_cast<int>((kFunctionMathPadButtons.size() +
        static_cast<std::size_t>(columns) - 1) /
        static_cast<std::size_t>(columns));
    const int buttonWidth = (std::max)(
        (width - gap * (columns - 1)) / columns, 1);
    const int buttonHeight = scale(30);
    return {columns, rows, buttonWidth, buttonHeight, gap,
        rows * buttonHeight + (std::max)(rows - 1, 0) * gap};
}

FunctionDefinitionPanelLayout CalculateFunctionDefinitionPanelLayout(
    int availableWidth, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    FunctionDefinitionPanelLayout result;
    result.expressionLabelY = scale(30);
    result.expressionY = result.expressionLabelY + scale(28);
    result.mathPadLabelY = result.expressionY + scale(74);
    result.mathPadY = result.mathPadLabelY + scale(30);
    result.mathPad = CalculateMathPadPanelLayout(availableWidth, safeDpi);
    result.helperY = result.mathPadY + result.mathPad.height + scale(8);
    result.helperSingleRow = availableWidth >= scale(420);
    result.helperButtonsY = result.helperSingleRow
        ? result.helperY : result.helperY + scale(36);
    result.contentHeight = result.helperButtonsY + scale(30);
    return result;
}

std::optional<NaturalEditorPosition> NavigateNaturalEditorField(
    NaturalEditorNavigationMode mode, std::size_t rowCount,
    NaturalEditorPosition current, bool forward) noexcept
{
    if (mode == NaturalEditorNavigationMode::Explicit)
        return std::nullopt;
    if (rowCount == 0 || current.row >= rowCount)
        return std::nullopt;
    if (mode == NaturalEditorNavigationMode::RelationSystem)
    {
        if (forward)
            return current.row + 1 < rowCount ?
                std::optional<NaturalEditorPosition>{{current.row + 1,
                    NaturalEditorField::Expression}} : std::nullopt;
        return current.row > 0 ?
            std::optional<NaturalEditorPosition>{{current.row - 1,
                NaturalEditorField::Expression}} : std::nullopt;
    }
    if (forward)
    {
        if (current.field == NaturalEditorField::Expression)
            return NaturalEditorPosition{current.row,
                NaturalEditorField::Condition};
        return current.row + 1 < rowCount ?
            std::optional<NaturalEditorPosition>{{current.row + 1,
                NaturalEditorField::Expression}} : std::nullopt;
    }
    if (current.field == NaturalEditorField::Condition)
        return NaturalEditorPosition{current.row,
            NaturalEditorField::Expression};
    return current.row > 0 ?
        std::optional<NaturalEditorPosition>{{current.row - 1,
            NaturalEditorField::Condition}} : std::nullopt;
}

NaturalEditorKeyboardCommand ResolveNaturalEditorKeyboardCommand(
    NaturalEditorKey key, bool shift, bool control) noexcept
{
    switch (key)
    {
    case NaturalEditorKey::Enter:
        return control ? NaturalEditorKeyboardCommand::None :
            NaturalEditorKeyboardCommand::Commit;
    case NaturalEditorKey::Escape:
        return NaturalEditorKeyboardCommand::Cancel;
    case NaturalEditorKey::Tab:
        return shift ? NaturalEditorKeyboardCommand::CommitPrevious :
            NaturalEditorKeyboardCommand::CommitNext;
    default:
        return NaturalEditorKeyboardCommand::None;
    }
}

MathPadEditResult ApplyMathPadAction(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd,
    const MathPadAction& action)
{
    selectionStart = (std::min)(selectionStart, currentText.size());
    selectionEnd = (std::min)((std::max)(selectionStart, selectionEnd),
        currentText.size());
    const std::wstring selected = currentText.substr(selectionStart,
        selectionEnd - selectionStart);
    const bool hasSelection = selectionStart != selectionEnd;
    std::wstring replacement;
    std::size_t caret = 0;
    switch (action.kind)
    {
    case MathPadActionKind::InsertToken:
    case MathPadActionKind::InsertOperator:
    case MathPadActionKind::InsertConstant:
        replacement = action.text; caret = replacement.size(); break;
    case MathPadActionKind::InsertFunction:
        replacement = action.text + L"(" + selected + L")";
        caret = hasSelection ? replacement.size() : action.text.size() + 1; break;
    case MathPadActionKind::WrapParentheses:
    case MathPadActionKind::WrapBrackets:
    case MathPadActionKind::WrapBraces:
    case MathPadActionKind::SmartGroup:
    {
        wchar_t opening = L'(', closing = L')';
        if (action.kind == MathPadActionKind::WrapBrackets)
            opening = L'[', closing = L']';
        else if (action.kind == MathPadActionKind::WrapBraces)
            opening = L'{', closing = L'}';
        else if (action.kind == MathPadActionKind::SmartGroup)
        {
            std::size_t depth = ActiveGroupingDepth(currentText, selectionStart);
            if (hasSelection)
            {
                std::wstring_view probe(selected);
                while (probe.size() >= 2)
                {
                    const wchar_t first = probe.front(), last = probe.back();
                    const bool pair = (first == L'(' && last == L')') ||
                        (first == L'[' && last == L']') ||
                        (first == L'{' && last == L'}');
                    if (!pair) break;
                    ++depth; probe.remove_prefix(1); probe.remove_suffix(1);
                }
            }
            if (depth % 3 == 1) opening = L'[', closing = L']';
            else if (depth % 3 == 2) opening = L'{', closing = L'}';
        }
        replacement = std::wstring(1, opening) + selected + closing;
        caret = hasSelection ? replacement.size() : 1; break;
    }
    case MathPadActionKind::Square:
    case MathPadActionKind::Cube:
    {
        const wchar_t exponent = action.kind == MathPadActionKind::Square ? L'2' : L'3';
        replacement = hasSelection ? L"(" + selected + L")^" + exponent :
            std::wstring(L"^") + exponent;
        caret = replacement.size(); break;
    }
    case MathPadActionKind::Coefficient:
        replacement = action.text + L"*(" + selected + L")";
        if (!hasSelection) replacement = action.text + L"*()";
        caret = hasSelection ? replacement.size() : action.text.size() + 2; break;
    case MathPadActionKind::Exponent:
        replacement = hasSelection ? L"(" + selected + L")^" + action.text :
            L"^" + action.text;
        caret = replacement.size(); break;
    case MathPadActionKind::Fraction:
        replacement = hasSelection ? L"(" + selected + L")/()" : L"1/()";
        caret = replacement.size() - 1; break;
    case MathPadActionKind::Exponential:
        replacement = L"exp(" + selected + L")";
        caret = hasSelection ? replacement.size() : 4; break;
    }
    return Replace(currentText, selectionStart, selectionEnd, replacement, caret);
}

std::size_t ActiveGroupingDepth(const std::wstring& text,
    std::size_t caretPosition) noexcept
{
    caretPosition = (std::min)(caretPosition, text.size());
    std::vector<wchar_t> stack;
    stack.reserve(16);
    const auto matches = [](wchar_t opening, wchar_t closing)
    {
        return (opening == L'(' && closing == L')') ||
            (opening == L'[' && closing == L']') ||
            (opening == L'{' && closing == L'}');
    };
    for (std::size_t index = 0; index < caretPosition; ++index)
    {
        const wchar_t character = text[index];
        if (character == L'(' || character == L'[' || character == L'{')
            stack.push_back(character);
        else if (character == L')' || character == L']' || character == L'}')
        {
            if (!stack.empty() && matches(stack.back(), character)) stack.pop_back();
            else stack.clear();
        }
    }
    return stack.size();
}

DelimiterEditResult BuildDelimiterKeyEdit(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd, wchar_t typedCharacter)
{
    selectionStart = (std::min)(selectionStart, currentText.size());
    selectionEnd = (std::min)((std::max)(selectionStart, selectionEnd), currentText.size());
    if (typedCharacter == L'(' || typedCharacter == L'[' || typedCharacter == L'{')
    {
        const wchar_t closing = typedCharacter == L'(' ? L')' :
            typedCharacter == L'[' ? L']' : L'}';
        const std::wstring selected = currentText.substr(selectionStart,
            selectionEnd - selectionStart);
        const std::wstring replacement = std::wstring(1, typedCharacter) + selected + closing;
        return {true, Replace(currentText, selectionStart, selectionEnd, replacement,
            selected.empty() ? 1 : replacement.size())};
    }
    if ((typedCharacter == L')' || typedCharacter == L']' || typedCharacter == L'}') &&
        selectionStart == selectionEnd && selectionStart < currentText.size() &&
        currentText[selectionStart] == typedCharacter)
    {
        MathPadEditResult edit{currentText, selectionStart + 1, selectionStart + 1};
        return {true, std::move(edit)};
    }
    return {};
}
