#include "MathPresentation.h"
#include "PiecewiseFunction.h"

#include <cassert>
#include <string_view>

namespace
{
Mathematics::MathematicalRelation Relation(const wchar_t* source)
{
    auto parsed = Mathematics::ParseMathematicalRelation(source);
    assert(parsed.valid);
    return std::move(parsed.relation);
}
}

int main()
{
    for (const auto* source : {L"y=x^2", L"y=sqrt(x)", L"y=x/2",
        L"y=sin(x)", L"y=3x", L"y=pi"})
    {
        const auto relation = Relation(source);
        const auto presentation = Mathematics::BuildMathPresentation(relation);
        assert(presentation.valid);
        const auto formatted = Mathematics::FlattenMathPresentation(
            presentation.root);
        assert(!formatted.empty());
        if (std::wstring_view(source) == L"y=x^2")
            assert(formatted.find(L"\u00b2") != std::wstring::npos);
        if (std::wstring_view(source) == L"y=sqrt(x)")
            assert(formatted.find(L"\u221a") != std::wstring::npos);
        if (std::wstring_view(source) == L"y=x/2")
            assert(formatted.find(L"/") != std::wstring::npos);
        if (std::wstring_view(source) == L"y=3x")
            assert(formatted.find(L"\u00b7") != std::wstring::npos);
        assert(relation.sourceRepresentation == source);
    }

    for(auto example:{L"atan2(x, 1)", L"max(x, 2)", L"min(x, 3)", L"asinh(x)"}){
        auto source=std::wstring(L"y=")+example;
        const auto presentation=Mathematics::BuildMathPresentation(Relation(source.c_str()));
        assert(presentation.valid);
        assert(Mathematics::FlattenMathPresentation(presentation.root).find(example)!=std::wstring::npos);
    }
    auto domainRelation = Relation(L"y=x");
    domainRelation.domain.includedIntervals = {
        {true, -10.0, true, true, 0.0, false},
        {true, 0.0, false, true, 10.0, true}};
    domainRelation.domain.exclusions.push_back(
        {Mathematics::DomainExclusionKind::Point, 1.0, {}});
    const auto domain = Mathematics::FormatMathematicalDomain(
        domainRelation.domain, FunctionExpression::VariableIdentifier::X);
    assert(domain.find(L"\u2208") != std::wstring::npos);
    assert(domain.find(L"\u222a") != std::wstring::npos);
    assert(domain.find(L"{1}") != std::wstring::npos);

    PiecewiseFunctionDefinition piecewise;
    FunctionDomain negative; negative.hasUpperBound = true;
    FunctionDomain nonnegative; nonnegative.hasLowerBound = true;
    nonnegative.lowerInclusive = true;
    piecewise.branches = {{true, L"-x", negative},
        {true, L"x", nonnegative}};
    const auto piecewiseRelation = Mathematics::BuildPiecewiseMathematicalRelation(
        piecewise, {});
    assert(piecewiseRelation.valid);
    const auto piecewisePresentation = Mathematics::BuildMathPresentation(
        piecewiseRelation.relation);
    assert(piecewisePresentation.valid);
    assert(piecewisePresentation.root.kind ==
        Mathematics::MathPresentationKind::BraceGroup);
    assert(piecewisePresentation.root.children.front().children.size() == 2);
    assert(Mathematics::FlattenMathPresentation(
        piecewisePresentation.root).find(L"\r\n") != std::wstring::npos);

    Mathematics::RelationSystem system;
    system.relations.push_back({11, Relation(L"y=x^2")});
    system.relations.push_back({12, Relation(L"y=2x+1")});
    system.relations.push_back({13, Relation(L"y=1")});
    const auto systemPresentation = Mathematics::BuildMathPresentation(system);
    assert(systemPresentation.valid);
    assert(systemPresentation.root.kind ==
        Mathematics::MathPresentationKind::BraceGroup);
    assert(systemPresentation.root.children.front().children.size() == 3);
    assert(systemPresentation.root.children.front().children[0].semanticId == 11);
    assert(systemPresentation.root.children.front().children[1].semanticId == 12);
    assert(systemPresentation.root.children.front().children[2].semanticId == 13);
    const auto formattedSystem = Mathematics::FlattenMathPresentation(
        systemPresentation.root);
    assert(formattedSystem.starts_with(L"{"));
    assert(formattedSystem.find(L"\r\n") != std::wstring::npos);

    const std::vector<Mathematics::MathBraceRowMeasure> measured = {
        {11, 100, 20, 80, 20}, {12, 120, 44, 70, 20},
        {13, 90, 26, 95, 30}};
    const auto group = Mathematics::LayoutMathBraceGroup(measured,
        10, 12, 360, 24, 6, 22, 170, 12);
    assert(group.rows.size() == 3);
    assert(group.braceBounds.top == group.rows.front().bounds.top);
    assert(group.braceBounds.bottom == group.rows.back().bounds.bottom);
    assert(group.rows[1].bounds.Height() == 44);
    assert(group.rows[0].semanticId == 11 && group.rows[2].semanticId == 13);
    const auto expressionHit = Mathematics::HitTestMathBraceGroup(group,
        group.rows[1].expressionBounds.left + 1,
        group.rows[1].expressionBounds.top + 1);
    assert(expressionHit.kind == Mathematics::MathBraceHitKind::Expression &&
        expressionHit.semanticId == 12);
    const auto conditionHit = Mathematics::HitTestMathBraceGroup(group,
        group.rows[2].conditionBounds.left + 1,
        group.rows[2].conditionBounds.top + 1);
    assert(conditionHit.kind == Mathematics::MathBraceHitKind::Condition);

    // Brace geometry is derived from measured content for every supported
    // group size, rather than from rowCount * a fixed row height.
    for (const std::size_t rowCount : {std::size_t{2}, std::size_t{3},
        std::size_t{5}})
    {
        std::vector<Mathematics::MathBraceRowMeasure> rows;
        for (std::size_t index = 0; index < rowCount; ++index)
        {
            const auto height = index == 1 ? 48 : 22;
            rows.push_back({100 + index, 80, height, 80, height - 2});
        }
        const auto sizedGroup = Mathematics::LayoutMathBraceGroup(rows,
            8, 10, 320, 20, 5, 20, 150, 10);
        assert(sizedGroup.rows.size() == rowCount);
        assert(sizedGroup.braceBounds.top == sizedGroup.rows.front().bounds.top);
        assert(sizedGroup.braceBounds.bottom == sizedGroup.rows.back().bounds.bottom);
        assert(sizedGroup.rows[1].bounds.Height() == 48);
        if (rowCount > 2)
            assert(sizedGroup.rows.back().bounds.bottom >
                sizedGroup.rows[1].bounds.bottom);
    }
}
