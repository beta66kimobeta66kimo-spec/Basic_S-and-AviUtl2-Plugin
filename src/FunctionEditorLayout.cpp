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

    result.minimumClientWidth = input.definitionOnly ? Scale(300, dpi) :
        margin * 2 + minimumContentWidth;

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

    const int contentWidth = input.definitionOnly ?
        (std::max)(1, input.clientWidth - margin * 2) :
        (std::max)(minimumContentWidth, input.clientWidth - margin * 2);
    const bool twoColumns = contentWidth >= Scale(560, dpi);
    const int leftWidth = twoColumns ? (contentWidth - gap) * 56 / 100 :
        contentWidth;
    const int rightWidth = twoColumns ? contentWidth - gap - leftWidth :
        contentWidth;
    const int leftX = margin;
    const int rightX = twoColumns ? leftX + leftWidth + gap : leftX;

    int y = margin;
    const int modeLabelWidth = Scale(104, dpi);
    const int modeWidth = (std::max)(1,
        leftWidth - modeLabelWidth - gap);
    Set(result, FunctionEditorLayoutItem::ModeLabel, leftX, y,
        modeLabelWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::Mode, leftX + modeLabelWidth + gap,
        y, modeWidth, Scale(220, dpi));
    const int descriptionY = twoColumns ? y : y + editHeight + smallGap;
    Set(result, FunctionEditorLayoutItem::ModeDescription, rightX, descriptionY,
        twoColumns ? rightWidth : contentWidth, descriptionHeight);
    y = descriptionY + descriptionHeight + gap;

    const bool piecewise = input.mode == FunctionEditorLayoutMode::Piecewise;
    const bool relationSystem = input.mode ==
        FunctionEditorLayoutMode::RelationSystem;
    const int presentationHeight = Scale(relationSystem || piecewise ? 62 : 38,
        dpi);
    if (!piecewise && !relationSystem)
    {
        Set(result, FunctionEditorLayoutItem::Expression, leftX, y,
            contentWidth, presentationHeight, false);
        Set(result, FunctionEditorLayoutItem::MathPresentation, leftX, y,
            contentWidth, presentationHeight, true);
        y += presentationHeight + gap;
    }
    else
    {
        Set(result, FunctionEditorLayoutItem::MathPresentation, leftX, y,
            contentWidth, 1, false);
        const int requestedRows = (std::max)(input.mathematicalRowCount, 2);
        const int branchListHeight = (std::clamp)(
            Scale(24 + requestedRows * 34, dpi), Scale(132, dpi),
            Scale(relationSystem ? 300 : 360, dpi));
        Set(result, FunctionEditorLayoutItem::BranchList, leftX, y,
            contentWidth, branchListHeight, true);
        Set(result, FunctionEditorLayoutItem::BranchExpression, leftX, y,
            1, 1, false);
        Set(result, FunctionEditorLayoutItem::BranchCondition, leftX, y,
            1, 1, false);
        for (const auto item : {FunctionEditorLayoutItem::HasLower,
            FunctionEditorLayoutItem::Lower,
            FunctionEditorLayoutItem::LowerInclusive,
            FunctionEditorLayoutItem::HasUpper,
            FunctionEditorLayoutItem::Upper,
            FunctionEditorLayoutItem::UpperInclusive})
            Set(result, item, leftX, y, 1, 1, false);

        const int branchButtonWidth = (contentWidth - gap * 4) / 5;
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
        Set(result, FunctionEditorLayoutItem::BranchEnabled,
            leftX + (branchButtonWidth + gap) * 4, branchButtonsY,
            branchButtonWidth, buttonHeight, piecewise);
        y = branchButtonsY + buttonHeight + gap;
    }

    Set(result, FunctionEditorLayoutItem::MathPadLabel, leftX, y,
        leftWidth, labelHeight);
    const int specialY = twoColumns ? y : 0;
    Set(result, FunctionEditorLayoutItem::SpecialConstantsLabel, rightX,
        specialY, twoColumns ? rightWidth : contentWidth, specialHeight,
        twoColumns);
    const int helperY = y + (twoColumns ?
        (std::max)(labelHeight, specialHeight) : labelHeight) + smallGap;

    constexpr int buttonCount = 43;
    const int columns = contentWidth >= Scale(650, dpi) ? 10 :
        contentWidth >= Scale(460, dpi) ? 8 :
        contentWidth >= Scale(320, dpi) ? 6 : 4;
    const int rows = (buttonCount + columns - 1) / columns;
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

    const int helperTop = twoColumns ? helperY : mathBottom + gap;
    if (!twoColumns)
        Set(result, FunctionEditorLayoutItem::SpecialConstantsLabel, rightX,
            helperTop, contentWidth, specialHeight, true);
    const int helperControlsY = twoColumns ? helperTop : helperTop + specialHeight + smallGap;
    const int helperAreaWidth = twoColumns ? rightWidth : contentWidth;
    const int contextWidth = Scale(74, dpi);
    const int helperButtonWidth = (helperAreaWidth - contextWidth - gap * 2) / 2;
    Set(result, FunctionEditorLayoutItem::ContextNumber, rightX, helperControlsY,
        contextWidth, editHeight);
    Set(result, FunctionEditorLayoutItem::Coefficient,
        rightX + contextWidth + gap, helperControlsY,
        helperButtonWidth, buttonHeight);
    Set(result, FunctionEditorLayoutItem::Exponent,
        rightX + contextWidth + gap + helperButtonWidth + gap, helperControlsY,
        helperButtonWidth, buttonHeight);

    int outputY = helperControlsY + buttonHeight + gap;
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

    const int definitionBottom = (std::max)(mathBottom,
        helperControlsY + buttonHeight);
    if (input.definitionOnly)
        Set(result, FunctionEditorLayoutItem::Status, margin,
            definitionBottom + smallGap, contentWidth, statusHeight, true);
    result.minimumClientHeight = input.definitionOnly ?
        definitionBottom + smallGap + statusHeight + margin :
        (std::max)(mathBottom, outputBottom) + gap + statusHeight + gap +
            actionHeight + margin;

    if (input.definitionOnly)
    {
        for (const auto item : {FunctionEditorLayoutItem::OutputEnabled,
            FunctionEditorLayoutItem::OutputHasMin,
            FunctionEditorLayoutItem::OutputMin,
            FunctionEditorLayoutItem::OutputMinInclusive,
            FunctionEditorLayoutItem::OutputHasMax,
            FunctionEditorLayoutItem::OutputMax,
            FunctionEditorLayoutItem::OutputMaxInclusive,
            FunctionEditorLayoutItem::ApplyEditing,
            FunctionEditorLayoutItem::Close})
            result.items[Index(item)].visible = false;
    }

    // Inactive mode controls have no layout ownership and cannot occupy space.
    for (const auto item : {FunctionEditorLayoutItem::BranchList,
        FunctionEditorLayoutItem::BranchEnabled,
        FunctionEditorLayoutItem::BranchExpression,
        FunctionEditorLayoutItem::BranchCondition,
        FunctionEditorLayoutItem::HasLower, FunctionEditorLayoutItem::Lower,
        FunctionEditorLayoutItem::LowerInclusive,
        FunctionEditorLayoutItem::HasUpper, FunctionEditorLayoutItem::Upper,
        FunctionEditorLayoutItem::UpperInclusive,
        FunctionEditorLayoutItem::AddBranch,
        FunctionEditorLayoutItem::RemoveBranch,
        FunctionEditorLayoutItem::MoveUp,
        FunctionEditorLayoutItem::MoveDown})
        if (!piecewise && !relationSystem)
            result.items[Index(item)].visible = false;
    if (piecewise || relationSystem)
        result.items[Index(FunctionEditorLayoutItem::Expression)].visible = false;

    return result;
}
