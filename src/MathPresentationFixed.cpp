#include "MathPresentation.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace Mathematics
{
namespace
{
std::uint64_t ChildId(std::uint64_t parent, std::uint64_t ordinal)
{
    return (parent ^ (ordinal + 0x9e3779b97f4a7c15ull +
        (parent << 6) + (parent >> 2))) * 1099511628211ull;
}

std::wstring Number(double value)
{
    std::wostringstream stream;
    stream << std::setprecision(12) << value;
    return stream.str();
}

std::wstring Variable(FunctionExpression::VariableIdentifier value)
{
    using V = FunctionExpression::VariableIdentifier;
    switch (value) { case V::X:return L"x"; case V::Y:return L"y";
    case V::Z:return L"z"; case V::T:return L"t"; }
    return L"?";
}

std::wstring FunctionName(FunctionExpression::FunctionKind value)
{
    using F = FunctionExpression::FunctionKind;
    if(auto name=FunctionExpression::SpecialName(value))return name;
    switch (value) { case F::Sin:return L"sin"; case F::Cos:return L"cos";
    case F::Tan:return L"tan"; case F::Asin:return L"asin";
    case F::Acos:return L"acos"; case F::Atan:return L"atan";
    case F::Atan2:return L"atan2"; case F::Sinh:return L"sinh";
    case F::Cosh:return L"cosh"; case F::Tanh:return L"tanh";
    case F::Asinh:return L"asinh"; case F::Acosh:return L"acosh"; case F::Atanh:return L"atanh";
    case F::Minimum:return L"min"; case F::Maximum:return L"max";
    case F::Sqrt:return L"sqrt"; case F::Abs:return L"abs";
    case F::Exp:return L"exp"; case F::Ln:return L"ln";
    case F::Expm1:return L"expm1"; case F::Log1p:return L"log1p";
    case F::Cbrt:return L"cbrt"; case F::Log2:return L"log2";
    case F::Log10:return L"log"; }
    return L"?";
}

MathPresentationNode FromAst(const FunctionExpression::AstNode* ast,
    std::uint64_t id)
{
    if (!ast) return {};
    using Kind = FunctionExpression::AstNode::Kind;
    using Op = FunctionExpression::BinaryOperator;
    MathPresentationNode node;
    node.semanticId = id;
    if (ast->kind == Kind::Constant)
    { node.kind = MathPresentationKind::Number; node.text = Number(ast->constant); }
    else if (ast->kind == Kind::Variable)
    { node.kind = MathPresentationKind::Identifier; node.text = Variable(ast->variable); }
    else if (ast->kind == Kind::Unary)
    {
        node.kind = MathPresentationKind::Unary;
        node.text = ast->unary == FunctionExpression::UnaryOperator::Minus ?
            L"\u2212" : L"+";
        node.children.push_back(FromAst(ast->left.get(), ChildId(id, 0)));
    }
    else if (ast->kind == Kind::FunctionCall)
    {
        node.kind = ast->function == FunctionExpression::FunctionKind::Sqrt ?
            MathPresentationKind::Radical : MathPresentationKind::FunctionCall;
        node.text = FunctionName(ast->function);
        node.children.push_back(FromAst(ast->left.get(), ChildId(id, 0)));
        if(ast->right)node.children.push_back(FromAst(ast->right.get(), ChildId(id, 1)));
    }
    else
    {
        node.kind = ast->binary == Op::Power ? MathPresentationKind::Superscript :
            ast->binary == Op::Divide ? MathPresentationKind::Fraction :
            MathPresentationKind::Binary;
        switch (ast->binary) { case Op::Add:node.text=L"+";break;
        case Op::Subtract:node.text=L"\u2212";break;
        case Op::Multiply:node.text=L"\u00b7";break;
        case Op::Divide:node.text=L"/";break;
        case Op::Power:node.text=L"^";break; }
        node.children.push_back(FromAst(ast->left.get(), ChildId(id, 0)));
        node.children.push_back(FromAst(ast->right.get(), ChildId(id, 1)));
    }
    return node;
}

MathPresentationNode Clause(const RelationClause& clause, std::uint64_t id)
{
    MathPresentationNode node{MathPresentationKind::Sequence, id};
    node.children.push_back(FromAst(clause.left.ast.root.get(), ChildId(id, 0)));
    node.children.push_back({MathPresentationKind::RelationOperator,
        ChildId(id, 1), L"="});
    node.children.push_back(FromAst(clause.right.ast.root.get(), ChildId(id, 2)));
    return node;
}
}

std::wstring FormatMathematicalDomain(const MathematicalDomain& domain,
    FunctionExpression::VariableIdentifier variable)
{
    std::wstring result = Variable(variable) + L" \u2208 ";
    if (domain.includedIntervals.empty()) result += L"\u2205";
    for (std::size_t index = 0; index < domain.includedIntervals.size(); ++index)
    {
        if (index) result += L" \u222a ";
        const auto& interval = domain.includedIntervals[index];
        result += interval.hasLower ? (interval.lowerClosed ? L"[" : L"(") :
            L"(\u2212\u221e, ";
        if (interval.hasLower) result += Number(interval.lower) + L", ";
        result += interval.hasUpper ? Number(interval.upper) : L"\u221e";
        result += interval.hasUpper ? (interval.upperClosed ? L"]" : L")") : L")";
    }
    if (!domain.exclusions.empty())
    {
        result += L" \\ {";
        bool first = true;
        for (const auto& exclusion : domain.exclusions)
        {
            if (exclusion.kind != DomainExclusionKind::Point) continue;
            if (!first) result += L", ";
            result += Number(exclusion.point);
            first = false;
        }
        result += L"}";
    }
    return result;
}

std::wstring FlattenMathPresentation(const MathPresentationNode& node)
{
    if (node.children.empty()) return node.text;
    if (node.kind == MathPresentationKind::Radical)
        return L"\u221a(" + FlattenMathPresentation(node.children.front()) + L")";
    if (node.kind == MathPresentationKind::FunctionCall)
        return node.text + L"(" + FlattenMathPresentation(node.children.front()) +
            (node.children.size()==2 ? L", "+FlattenMathPresentation(node.children[1]) : L"") + L")";
    if (node.kind == MathPresentationKind::Superscript)
    {
        const auto exponent = FlattenMathPresentation(node.children[1]);
        const wchar_t* superscript = exponent == L"2" ? L"\u00b2" :
            exponent == L"3" ? L"\u00b3" : exponent == L"4" ? L"\u2074" :
            exponent == L"5" ? L"\u2075" : nullptr;
        return FlattenMathPresentation(node.children[0]) +
            (superscript ? std::wstring(superscript) : L"^(" + exponent + L")");
    }
    if (node.kind == MathPresentationKind::Fraction)
        return L"(" + FlattenMathPresentation(node.children[0]) + L")/(" +
            FlattenMathPresentation(node.children[1]) + L")";
    if (node.kind == MathPresentationKind::Unary)
        return node.text + FlattenMathPresentation(node.children.front());
    if (node.kind == MathPresentationKind::Binary && node.children.size() == 2)
        return FlattenMathPresentation(node.children[0]) + L" " + node.text +
            L" " + FlattenMathPresentation(node.children[1]);
    if (node.kind == MathPresentationKind::BraceGroup)
        return L"{ " + FlattenMathPresentation(node.children.front());
    std::wstring result;
    for (std::size_t index = 0; index < node.children.size(); ++index)
    {
        if (index && (node.kind == MathPresentationKind::SystemRows ||
                node.kind == MathPresentationKind::PiecewiseRows))
            result += L"\r\n  ";
        else if (index) result += L" ";
        result += FlattenMathPresentation(node.children[index]);
    }
    return result;
}

MathPresentationTree BuildMathPresentation(const MathematicalRelation& relation)
{
    MathPresentationTree tree;
    tree.root.semanticId = 1;
    if (relation.kind == RelationKind::Piecewise)
    {
        tree.root.kind = MathPresentationKind::BraceGroup;
        MathPresentationNode rows{MathPresentationKind::PiecewiseRows, 2};
        for (std::size_t index = 0; index < relation.branches.size(); ++index)
        {
            if (!relation.branches[index].enabled) continue;
            MathPresentationNode row{MathPresentationKind::Sequence, ChildId(2, index)};
            row.children.push_back(Clause(relation.branches[index].relation,
                ChildId(row.semanticId, 0)));
            row.children.push_back({MathPresentationKind::DomainNotation,
                ChildId(row.semanticId, 1), FormatMathematicalDomain(
                    relation.branches[index].domain,
                    ResolveRelationProjectionContext(relation).independentVariable)});
            rows.children.push_back(std::move(row));
        }
        tree.root.children.push_back(std::move(rows));
        tree.valid = !tree.root.children.front().children.empty();
    }
    else if (!relation.clauses.empty())
    { tree.root = Clause(relation.clauses.front(), 1); tree.valid = true; }
    return tree;
}

MathPresentationTree BuildMathPresentation(const RelationSystem& system)
{
    MathPresentationTree tree;
    tree.root = {MathPresentationKind::BraceGroup, 1, L"{"};
    MathPresentationNode rows{MathPresentationKind::SystemRows, 2};
    for (const auto& entry : system.relations)
    {
        if (entry.relation.clauses.empty()) continue;
        auto row = Clause(entry.relation.clauses.front(), entry.id);
        row.semanticId = entry.id;
        rows.children.push_back(std::move(row));
    }
    tree.root.children.push_back(std::move(rows));
    tree.valid = !tree.root.children.front().children.empty();
    return tree;
}

MathBraceGroupLayout LayoutMathBraceGroup(
    const std::vector<MathBraceRowMeasure>& measures,
    int left, int top, int availableWidth, int minimumRowHeight,
    int rowGap, int braceWidth, int expressionWidth, int columnGap)
{
    MathBraceGroupLayout result;
    if (measures.empty() || availableWidth <= 0) return result;
    minimumRowHeight = (std::max)(minimumRowHeight, 1);
    rowGap = (std::max)(rowGap, 0);
    braceWidth = (std::clamp)(braceWidth, 1, availableWidth);
    const int contentLeft = left + braceWidth;
    const int contentWidth = (std::max)(1, availableWidth - braceWidth);
    expressionWidth = (std::clamp)(expressionWidth, 1, contentWidth);
    columnGap = (std::max)(columnGap, 0);
    int cursor = top;
    result.rows.reserve(measures.size());
    for (const auto& measure : measures)
    {
        const int rowHeight = (std::max)({minimumRowHeight,
            measure.expressionHeight, measure.conditionHeight});
        MathBraceRowLayout row;
        row.semanticId = measure.semanticId;
        row.bounds = {contentLeft, cursor, left + availableWidth,
            cursor + rowHeight};
        const int conditionLeft = contentLeft + expressionWidth + columnGap;
        row.expressionBounds = {contentLeft, cursor,
            (std::min)(left + availableWidth, contentLeft + expressionWidth),
            cursor + rowHeight};
        row.conditionBounds = {(std::min)(conditionLeft,
            left + availableWidth), cursor, left + availableWidth,
            cursor + rowHeight};
        result.rows.push_back(row);
        cursor += rowHeight + rowGap;
    }
    cursor -= rowGap;
    result.braceBounds = {left, top, contentLeft, cursor};
    result.bounds = {left, top, left + availableWidth, cursor};
    return result;
}

MathBraceHit HitTestMathBraceGroup(const MathBraceGroupLayout& layout,
    int x, int y) noexcept
{
    for (std::size_t index = 0; index < layout.rows.size(); ++index)
    {
        const auto& row = layout.rows[index];
        if (!row.bounds.Contains(x, y)) continue;
        const auto kind = row.expressionBounds.Contains(x, y) ?
            MathBraceHitKind::Expression : row.conditionBounds.Contains(x, y) ?
            MathBraceHitKind::Condition : MathBraceHitKind::Row;
        return {kind, index, row.semanticId};
    }
    return {};
}
}
