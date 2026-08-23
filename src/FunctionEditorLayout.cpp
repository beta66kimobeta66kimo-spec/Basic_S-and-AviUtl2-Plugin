#include "FunctionEditorLayout.h"

#include <algorithm>

namespace
{
int Scale(int value, unsigned dpi)
{
    const unsigned effectiveDpi = dpi == 0 ? 96 : dpi;
    return static_cast<int>((static_cast<long long>(value) * effectiveDpi + 48) / 96);
}

std::size_t Index(FunctionEditorLayoutItem item)
{
    return static_cast<std::size_t>(item);
}

void Set(FunctionEditorLayoutResult& result, FunctionEditorLayoutItem item,
    int x, int y, int width, int height, bool visible = true)
{
    result.items[Index(item)] = {x, y, width, height, visible};
}
}

FunctionEditorLayoutResult CalculateFunctionEditorLayout(
    const FunctionEditorLayoutInput& input)
{
    FunctionEditorLayoutResult result;
    const unsigned dpi = input.dpi == 0 ? 96 : input.dpi;
    const int margin = Scale(12, dpi);
    const int gap = Scale(8, dpi);
    const int smallGap = Scale(4, dpi);
    const int labelHeight = Scale(20, dpi);
    const int editHeight = Scale(26, dpi);
    const int buttonHeight = Scale(28, dpi);
    const int checkHeight = Scale(22, dpi);
    const int descriptionLineHeight = Scale(17, dpi);
    const int minimumDescriptionHeight = Scale(34, dpi);
    const int descriptionHeight = (std::max)(minimumDescriptionHeight,
        descriptionLineHeight * (std::max)(input.modeDescriptionLines, 1));
    const int specialHeight = (std::max)(labelHeight,
        descriptionLineHeight * (std::max)(input.specialConstantsLines, 1));
    const int actionHeight = Scale(30, dpi);
    const int statusHeight = Scale(38, dpi);
    const int leftMinimum = Scale(356, dpi);
    const int rightMinimum = Scale(286, dpi);
    const int minimumContentWidth = leftMinimum + gap + rightMinimum;

    result.minimumClientWidth = margin * 2 + minimumContentWidth;

    // Bottom actions are anchored first. The upper content flow may expand into
    // the remaining height, but never controls the action row's Y coordinate.
    const int bottomY = (std::max)(margin,
        input.clientHeight - margin - actionHeight);
    const int statusY = bottomY - gap - statusHeight;
    const int applyWidth = Scale(176, dpi);
    const int closeWidth = Scale(94, dpi);
    Set(result, FunctionEditorLayoutItem::Status, margin, statusY,
        (std::max)(1, input.clientWidth - margin * 2), statusHeight);
    Set(result, FunctionEditorLayoutItem::Close,
        input.clientWidth - margin - closeWidth, bottomY,
        closeWidth, actionHeight);
    Set(result, FunctionEditorLayoutItem::ApplyEditing,
        input.clientWidth - margin - closeWidth - gap - applyWidth, bottomY,
        applyWidth, actionHeight);

    const int contentWidth = (std::max)(minimumContentWidth,
        input.clientWidth - margin * 2);
    const int leftWidth = (std::max)(leftMinimum,
        (contentWidth - gap) * 56 / 100);
    const int rightWidth = contentWidth - gap - leftWidth;
    const int leftX = margin;
    const int rightX = leftX + leftWidth + gap;

    int y = margin;
    const int modeLabelWidth = Scale(104, dpi);
    const int modeWidth = (std::max)(Scale(190, dpi),
        leftWidth - modeLabelWidth - gap);
    Set(result, FunctionEditorLayoutItem::ModeLabel, leftX, y,
        modeLabelWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::Mode, leftX + modeLabelWidth + gap,
        y, modeWidth, Scale(220, dpi));
    Set(result, FunctionEditorLayoutItem::ModeDescription, rightX, y,
        rightWidth, descriptionHeight);
    y += (std::max)(editHeight, descriptionHeight) + gap;

    const bool piecewise = input.mode == FunctionEditorLayoutMode::Piecewise;
    if (!piecewise)
    {
        Set(result, FunctionEditorLayoutItem::Expression, leftX, y,
            contentWidth, editHeight, true);
        y += editHeight + gap;
    }
    else
    {
        const int branchListHeight = Scale(132, dpi);
        Set(result, FunctionEditorLayoutItem::BranchList, leftX, y,
            leftWidth, branchListHeight, true);
        int branchY = y;
        Set(result, FunctionEditorLayoutItem::BranchEnabled, rightX, branchY,
            rightWidth, checkHeight, true);
        branchY += checkHeight + smallGap;
        Set(result, FunctionEditorLayoutItem::BranchExpression, rightX, branchY,
            rightWidth, editHeight, true);
        branchY += editHeight + gap;
        const int boundLabelWidth = Scale(98, dpi);
        const int boundEditWidth = Scale(82, dpi);
        const int inclusiveX = rightX + boundLabelWidth + smallGap + boundEditWidth + smallGap;
        const int inclusiveWidth = (std::max)(Scale(70, dpi),
            rightWidth - (inclusiveX - rightX));
        Set(result, FunctionEditorLayoutItem::HasLower, rightX, branchY,
            boundLabelWidth, checkHeight, true);
        Set(result, FunctionEditorLayoutItem::Lower,
            rightX + boundLabelWidth + smallGap, branchY - Scale(2, dpi),
            boundEditWidth, editHeight, true);
        Set(result, FunctionEditorLayoutItem::LowerInclusive,
            inclusiveX, branchY, inclusiveWidth, checkHeight, true);
        branchY += editHeight + smallGap;
        Set(result, FunctionEditorLayoutItem::HasUpper, rightX, branchY,
            boundLabelWidth, checkHeight, true);
        Set(result, FunctionEditorLayoutItem::Upper,
            rightX + boundLabelWidth + smallGap, branchY - Scale(2, dpi),
            boundEditWidth, editHeight, true);
        Set(result, FunctionEditorLayoutItem::UpperInclusive,
            inclusiveX, branchY, inclusiveWidth, checkHeight, true);

        const int branchButtonWidth = (leftWidth - gap * 3) / 4;
        const int branchButtonsY = y + branchListHeight + smallGap;
        Set(result, FunctionEditorLayoutItem::AddBranch, leftX, branchButtonsY,
            branchButtonWidth, buttonHeight, true);
        Set(result, FunctionEditorLayoutItem::RemoveBranch,
            leftX + branchButtonWidth + gap, branchButtonsY,
            branchButtonWidth, buttonHeight, true);
        Set(result, FunctionEditorLayoutItem::MoveUp,
            leftX + (branchButtonWidth + gap) * 2, branchButtonsY,
            branchButtonWidth, buttonHeight, true);
        Set(result, FunctionEditorLayoutItem::MoveDown,
            leftX + (branchButtonWidth + gap) * 3, branchButtonsY,
            branchButtonWidth, buttonHeight, true);
        y = (std::max)(branchButtonsY + buttonHeight,
            branchY + editHeight) + gap;
    }

    Set(result, FunctionEditorLayoutItem::MathPadLabel, leftX, y,
        leftWidth, labelHeight);
    Set(result, FunctionEditorLayoutItem::SpecialConstantsLabel, rightX, y,
        rightWidth, specialHeight);
    const int helperY = y + (std::max)(labelHeight, specialHeight) + smallGap;

    constexpr int columns = 6;
    constexpr int buttonCount = 39;
    constexpr int rows = (buttonCount + columns - 1) / columns;
    const int mathGap = Scale(4, dpi);
    const int mathButtonWidth = (leftWidth - mathGap * (columns - 1)) / columns;
    for (int index = 0; index < buttonCount; ++index)
    {
        const int column = index % columns;
        const int row = index / columns;
        Set(result, static_cast<FunctionEditorLayoutItem>(
            static_cast<int>(FunctionEditorLayoutItem::MathButtonFirst) + index),
            leftX + column * (mathButtonWidth + mathGap),
            helperY + row * (buttonHeight + mathGap),
            mathButtonWidth, buttonHeight);
    }
    const int mathBottom = helperY + rows * buttonHeight + (rows - 1) * mathGap;

    const int contextWidth = Scale(74, dpi);
    const int helperButtonWidth = (rightWidth - contextWidth - gap * 2) / 2;
    Set(result, FunctionEditorLayoutItem::ContextNumber, rightX, helperY,
        contextWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::Coefficient,
        rightX + contextWidth + gap, helperY,
        helperButtonWidth, buttonHeight);
    Set(result, FunctionEditorLayoutItem::Exponent,
        rightX + contextWidth + gap + helperButtonWidth + gap, helperY,
        helperButtonWidth, buttonHeight);

    int outputY = helperY + buttonHeight + gap;
    Set(result, FunctionEditorLayoutItem::OutputEnabled, rightX, outputY,
        rightWidth, checkHeight);
    outputY += checkHeight + smallGap;
    const int outputLabelWidth = Scale(94, dpi);
    const int outputEditWidth = Scale(82, dpi);
    const int outputInclusiveX = rightX + outputLabelWidth + smallGap + outputEditWidth + smallGap;
    const int outputInclusiveWidth = (std::max)(Scale(70, dpi),
        rightWidth - (outputInclusiveX - rightX));
    Set(result, FunctionEditorLayoutItem::OutputHasMin, rightX, outputY,
        outputLabelWidth, checkHeight);
    Set(result, FunctionEditorLayoutItem::OutputMin,
        rightX + outputLabelWidth + smallGap, outputY - Scale(2, dpi),
        outputEditWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::OutputMinInclusive,
        outputInclusiveX, outputY, outputInclusiveWidth, checkHeight);
    outputY += editHeight + smallGap;
    Set(result, FunctionEditorLayoutItem::OutputHasMax, rightX, outputY,
        outputLabelWidth, checkHeight);
    Set(result, FunctionEditorLayoutItem::OutputMax,
        rightX + outputLabelWidth + smallGap, outputY - Scale(2, dpi),
        outputEditWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::OutputMaxInclusive,
        outputInclusiveX, outputY, outputInclusiveWidth, checkHeight);
    const int outputBottom = outputY + editHeight;

    result.minimumClientHeight = (std::max)(mathBottom, outputBottom) + gap +
        statusHeight + gap + actionHeight + margin;

    // Inactive mode controls have no layout ownership and cannot occupy space.
    for (const auto item : {FunctionEditorLayoutItem::BranchList,
        FunctionEditorLayoutItem::BranchEnabled,
        FunctionEditorLayoutItem::BranchExpression,
        FunctionEditorLayoutItem::HasLower, FunctionEditorLayoutItem::Lower,
        FunctionEditorLayoutItem::LowerInclusive,
        FunctionEditorLayoutItem::HasUpper, FunctionEditorLayoutItem::Upper,
        FunctionEditorLayoutItem::UpperInclusive,
        FunctionEditorLayoutItem::AddBranch,
        FunctionEditorLayoutItem::RemoveBranch,
        FunctionEditorLayoutItem::MoveUp,
        FunctionEditorLayoutItem::MoveDown})
        if (!piecewise) result.items[Index(item)].visible = false;
    if (piecewise)
        result.items[Index(FunctionEditorLayoutItem::Expression)].visible = false;

    return result;
}
