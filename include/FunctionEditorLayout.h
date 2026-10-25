#pragma once

#include <array>
#include <cstddef>

enum class FunctionEditorLayoutMode
{
    Expression,
    Piecewise,
    RelationSystem
};

enum class FunctionEditorLayoutItem
{
    ModeLabel,
    Mode,
    ModeDescription,
    Expression,
    MathPresentation,
    BranchList,
    BranchEnabled,
    BranchExpression,
    BranchCondition,
    HasLower,
    Lower,
    LowerInclusive,
    HasUpper,
    Upper,
    UpperInclusive,
    AddBranch,
    RemoveBranch,
    MoveUp,
    MoveDown,
    MathPadLabel,
    MathButtonFirst,
    SpecialConstantsLabel = MathButtonFirst + 43,
    ContextNumber,
    Coefficient,
    Exponent,
    OutputEnabled,
    OutputHasMin,
    OutputMin,
    OutputMinInclusive,
    OutputHasMax,
    OutputMax,
    OutputMaxInclusive,
    Status,
    ApplyEditing,
    Close,
    Count
};

struct FunctionEditorLayoutRect
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool visible = true;

    bool operator==(const FunctionEditorLayoutRect&) const = default;
};

struct FunctionEditorLayoutInput
{
    int clientWidth = 0;
    int clientHeight = 0;
    unsigned dpi = 96;
    FunctionEditorLayoutMode mode = FunctionEditorLayoutMode::Expression;
    int modeDescriptionLines = 2;
    int specialConstantsLines = 2;
    bool outputRangeEnabled = false;
    int mathematicalRowCount = 2;
    bool definitionOnly = false;
};

struct FunctionEditorLayoutResult
{
    static constexpr std::size_t kItemCount =
        static_cast<std::size_t>(FunctionEditorLayoutItem::Count);
    std::array<FunctionEditorLayoutRect, kItemCount> items{};
    int minimumClientWidth = 0;
    int minimumClientHeight = 0;
};

FunctionEditorLayoutResult CalculateFunctionEditorLayout(
    const FunctionEditorLayoutInput& input);
