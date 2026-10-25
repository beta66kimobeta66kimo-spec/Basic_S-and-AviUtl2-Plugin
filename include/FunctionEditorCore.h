#pragma once

#include <cstddef>
#include <compare>
#include <optional>
#include <span>
#include <string>
#include <string_view>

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

struct MathPadButtonDefinition
{
    std::wstring_view label;
    MathPadActionKind kind = MathPadActionKind::InsertToken;
    std::wstring_view token;
};

enum class MathematicalExpressionTarget
{
    None,
    FunctionExpression,
    Matrix11,
    Matrix12,
    Matrix21,
    Matrix22,
};

struct MathPadPanelLayout
{
    int columns = 1;
    int rows = 0;
    int buttonWidth = 1;
    int buttonHeight = 1;
    int gap = 0;
    int height = 0;
};

// Shared vertical authority for the hosted Function definition section.
// All coordinates are relative to the section's content rectangle.
struct FunctionDefinitionPanelLayout
{
    int definitionLabelY = 0;
    int expressionLabelY = 0;
    int expressionY = 0;
    int mathPadLabelY = 0;
    int mathPadY = 0;
    int helperY = 0;
    int helperButtonsY = 0;
    int contentHeight = 0;
    bool helperSingleRow = false;
    MathPadPanelLayout mathPad;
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

enum class NaturalEditorNavigationMode
{
    Explicit,
    Piecewise,
    RelationSystem
};

enum class NaturalEditorField
{
    Expression,
    Condition
};

enum class NaturalEditorKey
{
    Other,
    Enter,
    Escape,
    Tab
};

enum class NaturalEditorKeyboardCommand
{
    None,
    Commit,
    Cancel,
    CommitNext,
    CommitPrevious
};

struct NaturalEditorPosition
{
    std::size_t row = 0;
    NaturalEditorField field = NaturalEditorField::Expression;

    auto operator<=>(const NaturalEditorPosition&) const = default;
};

// Returns the next contextual field after a successful commit. A missing
// result means keyboard navigation has reached the surface boundary.
[[nodiscard]] std::optional<NaturalEditorPosition> NavigateNaturalEditorField(
    NaturalEditorNavigationMode mode, std::size_t rowCount,
    NaturalEditorPosition current, bool forward) noexcept;

// Contextual editing owns plain Enter/Escape/Tab. Ctrl+Enter is deliberately
// left unhandled so it cannot become an implicit outer Apply shortcut.
[[nodiscard]] NaturalEditorKeyboardCommand ResolveNaturalEditorKeyboardCommand(
    NaturalEditorKey key, bool shift, bool control) noexcept;

MathPadEditResult ApplyMathPadAction(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd,
    const MathPadAction& action);
std::size_t ActiveGroupingDepth(const std::wstring& text,
    std::size_t caretPosition) noexcept;
DelimiterEditResult BuildDelimiterKeyEdit(const std::wstring& currentText,
    std::size_t selectionStart, std::size_t selectionEnd, wchar_t typedCharacter);
[[nodiscard]] std::span<const MathPadButtonDefinition>
FunctionMathPadButtons() noexcept;
[[nodiscard]] bool IsMathPadActionAllowed(
    MathematicalExpressionTarget target,
    const MathPadButtonDefinition& button) noexcept;
[[nodiscard]] MathPadPanelLayout CalculateMathPadPanelLayout(
    int availableWidth, int dpi = 96) noexcept;
[[nodiscard]] FunctionDefinitionPanelLayout
CalculateFunctionDefinitionPanelLayout(int availableWidth,
    int dpi = 96) noexcept;
