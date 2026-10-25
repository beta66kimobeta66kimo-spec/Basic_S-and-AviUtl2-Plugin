#pragma once

#include "MathematicalRelation.h"
#include "RelationSystem.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Mathematics
{
enum class MathPresentationKind
{
    Identifier, Number, Operator, Unary, Binary, FunctionCall,
    Superscript, Fraction, Radical, Parentheses, RelationOperator,
    Sequence, BraceGroup, PiecewiseRows, SystemRows, DomainNotation
};

struct MathPresentationNode
{
    MathPresentationKind kind = MathPresentationKind::Sequence;
    std::uint64_t semanticId = 0;
    std::wstring text;
    std::vector<MathPresentationNode> children;
};

struct MathPresentationTree
{
    MathPresentationNode root;
    bool valid = false;
};

struct MathPresentationRect
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    [[nodiscard]] int Width() const noexcept { return right - left; }
    [[nodiscard]] int Height() const noexcept { return bottom - top; }
    [[nodiscard]] bool Contains(int x, int y) const noexcept
    { return x >= left && x < right && y >= top && y < bottom; }
    bool operator==(const MathPresentationRect&) const = default;
};

struct MathBraceRowMeasure
{
    std::uint64_t semanticId = 0;
    int expressionWidth = 0;
    int expressionHeight = 0;
    int conditionWidth = 0;
    int conditionHeight = 0;
};

struct MathBraceRowLayout
{
    std::uint64_t semanticId = 0;
    MathPresentationRect bounds;
    MathPresentationRect expressionBounds;
    MathPresentationRect conditionBounds;
};

struct MathBraceGroupLayout
{
    MathPresentationRect bounds;
    MathPresentationRect braceBounds;
    std::vector<MathBraceRowLayout> rows;
};

enum class MathBraceHitKind { None, Row, Expression, Condition };

struct MathBraceHit
{
    MathBraceHitKind kind = MathBraceHitKind::None;
    std::size_t rowIndex = 0;
    std::uint64_t semanticId = 0;
};

[[nodiscard]] MathBraceGroupLayout LayoutMathBraceGroup(
    const std::vector<MathBraceRowMeasure>& rows,
    int left, int top, int availableWidth, int minimumRowHeight,
    int rowGap, int braceWidth, int expressionWidth, int columnGap);
[[nodiscard]] MathBraceHit HitTestMathBraceGroup(
    const MathBraceGroupLayout& layout, int x, int y) noexcept;

[[nodiscard]] MathPresentationTree BuildMathPresentation(
    const MathematicalRelation& relation);
[[nodiscard]] MathPresentationTree BuildMathPresentation(
    const RelationSystem& system);
[[nodiscard]] std::wstring FlattenMathPresentation(
    const MathPresentationNode& node);
[[nodiscard]] std::wstring FormatMathematicalDomain(
    const MathematicalDomain& domain,
    FunctionExpression::VariableIdentifier variable);
}
