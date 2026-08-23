#pragma once

#include <cstddef>
#include <string>

enum class MathPadActionKind
{
    InsertToken,
    InsertOperator,
    InsertConstant,
    InsertFunction,
    WrapParentheses,
    WrapBrackets,
    WrapBraces,
    SmartGroup,
    Square,
    Cube,
    Coefficient,
    Exponent,
    Fraction,
    Exponential
};

struct MathPadAction
{
    MathPadActionKind kind = MathPadActionKind::InsertToken;
    std::wstring text;
};

struct MathPadEditResult
{
    std::wstring text;
    std::size_t selectionStart = 0;
    std::size_t selectionEnd = 0;
};

struct DelimiterEditResult
{
    bool handled = false;
    MathPadEditResult edit;
};

MathPadEditResult ApplyMathPadAction(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd,
    const MathPadAction& action);
std::size_t ActiveGroupingDepth(const std::wstring& text,
    std::size_t caretPosition) noexcept;
DelimiterEditResult BuildDelimiterKeyEdit(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd, wchar_t typedCharacter);
