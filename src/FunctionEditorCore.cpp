#include "FunctionEditorCore.h"

#include <algorithm>
#include <vector>

namespace
{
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
