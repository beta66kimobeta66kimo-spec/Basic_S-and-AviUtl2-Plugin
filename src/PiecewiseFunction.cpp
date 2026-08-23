#include "PiecewiseFunction.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace
{
bool ValidBound(double value) noexcept { return std::isfinite(value); }

bool ValidDomain(const FunctionDomain& domain) noexcept
{
    if ((domain.hasLowerBound && !ValidBound(domain.lowerBound)) ||
        (domain.hasUpperBound && !ValidBound(domain.upperBound))) return false;
    if (domain.hasLowerBound && domain.hasUpperBound)
        return domain.lowerBound < domain.upperBound;
    return true;
}

bool DomainsOverlap(const FunctionDomain& left, const FunctionDomain& right) noexcept
{
    const double lower = left.hasLowerBound && right.hasLowerBound ?
        (std::max)(left.lowerBound, right.lowerBound) :
        left.hasLowerBound ? left.lowerBound : right.hasLowerBound ? right.lowerBound :
        -std::numeric_limits<double>::infinity();
    const double upper = left.hasUpperBound && right.hasUpperBound ?
        (std::min)(left.upperBound, right.upperBound) :
        left.hasUpperBound ? left.upperBound : right.hasUpperBound ? right.upperBound :
        std::numeric_limits<double>::infinity();
    if (lower < upper) return true;
    if (lower > upper || !std::isfinite(lower)) return false;
    return left.Contains(lower) && right.Contains(lower);
}

void AppendDouble(std::wostringstream& stream, double value)
{
    stream << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
}

bool ReadToken(const std::wstring& text, std::size_t& position, std::wstring& token)
{
    const std::size_t end = text.find(L'|', position);
    if (end == std::wstring::npos) return false;
    token = text.substr(position, end - position); position = end + 1; return true;
}

bool ParseFlag(const std::wstring& token, bool& value)
{
    if (token == L"0") { value = false; return true; }
    if (token == L"1") { value = true; return true; }
    return false;
}

bool ParseDouble(const std::wstring& token, double& value)
{
    wchar_t* end = nullptr; value = std::wcstod(token.c_str(), &end);
    return end != token.c_str() && *end == L'\0' && std::isfinite(value);
}

bool ParseSize(const std::wstring& token, std::size_t& value)
{
    if (token.empty()) return false;
    value = 0;
    for (const wchar_t ch : token)
    {
        if (ch < L'0' || ch > L'9' || value > 1000000) return false;
        value = value * 10 + static_cast<std::size_t>(ch - L'0');
    }
    return true;
}

FunctionSampling::FunctionCurveGeometry ClipToOutputRange(
    const FunctionSampling::FunctionCurveGeometry& source,
    const FunctionOutputRange& range)
{
    if (!range.enabled) return source;
    FunctionSampling::FunctionCurveGeometry output;
    output.asymptotes = source.asymptotes;
    const double low = range.hasMinimum ? range.minimum :
        -std::numeric_limits<double>::infinity();
    const double high = range.hasMaximum ? range.maximum :
        std::numeric_limits<double>::infinity();
    for (const auto& segment : source.segments)
    {
        FunctionSampling::FunctionCurveSegment current;
        const auto finish = [&]
        {
            if (current.points.size() >= 2) output.segments.push_back(std::move(current));
            current = {};
        };
        for (std::size_t index = 1; index < segment.points.size(); ++index)
        {
            const CurvePoint a = segment.points[index - 1];
            const CurvePoint b = segment.points[index];
            double t0 = 0.0, t1 = 1.0;
            const double dy = b.y - a.y;
            if (dy == 0.0)
            {
                if (a.y < low || a.y > high) { finish(); continue; }
            }
            else
            {
                double ta = (low - a.y) / dy, tb = (high - a.y) / dy;
                if (ta > tb) std::swap(ta, tb);
                t0 = (std::max)(0.0, ta); t1 = (std::min)(1.0, tb);
                if (t0 > t1) { finish(); continue; }
            }
            const auto interpolate = [&](double t)
            { return CurvePoint{a.x + (b.x - a.x) * t, a.y + dy * t}; };
            const CurvePoint first = interpolate(t0), last = interpolate(t1);
            if (current.points.empty() || current.points.back().x != first.x ||
                current.points.back().y != first.y) current.points.push_back(first);
            if (current.points.back().x != last.x || current.points.back().y != last.y)
                current.points.push_back(last);
            if (t1 < 1.0) finish();
        }
        finish();
    }
    return output;
}
}

bool FunctionDomain::Contains(double value) const noexcept
{
    if (!std::isfinite(value)) return false;
    if (hasLowerBound && (value < lowerBound ||
        (value == lowerBound && !lowerInclusive))) return false;
    if (hasUpperBound && (value > upperBound ||
        (value == upperBound && !upperInclusive))) return false;
    return true;
}

bool FunctionOutputRange::Contains(double value) const noexcept
{
    if (!enabled) return std::isfinite(value);
    if (!std::isfinite(value)) return false;
    if (hasMinimum && (value < minimum ||
        (value == minimum && !minimumInclusive))) return false;
    if (hasMaximum && (value > maximum ||
        (value == maximum && !maximumInclusive))) return false;
    return true;
}

PiecewiseValidationResult ValidatePiecewiseDefinition(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange)
{
    if (definition.branches.size() > kMaximumPiecewiseBranches)
        return {false, PiecewiseValidationError::TooManyBranches};
    if (outputRange.enabled)
    {
        if ((outputRange.hasMinimum && !ValidBound(outputRange.minimum)) ||
            (outputRange.hasMaximum && !ValidBound(outputRange.maximum)) ||
            (outputRange.hasMinimum && outputRange.hasMaximum &&
                !(outputRange.minimum < outputRange.maximum)))
            return {false, PiecewiseValidationError::InvalidOutputRange};
    }
    std::vector<std::size_t> enabled;
    for (std::size_t index = 0; index < definition.branches.size(); ++index)
    {
        const auto& branch = definition.branches[index];
        if (!branch.enabled) continue;
        enabled.push_back(index);
        if (!ValidDomain(branch.domain))
            return {false, PiecewiseValidationError::InvalidDomain, index};
        const auto parsed = FunctionExpression::ParseExpression(branch.expression);
        if (!parsed.valid)
            return {false, PiecewiseValidationError::InvalidExpression, index,
                parsed.errorPosition};
    }
    if (enabled.empty()) return {false, PiecewiseValidationError::NoEnabledBranches};
    for (std::size_t a = 0; a < enabled.size(); ++a)
        for (std::size_t b = a + 1; b < enabled.size(); ++b)
            if (DomainsOverlap(definition.branches[enabled[a]].domain,
                definition.branches[enabled[b]].domain))
                return {false, PiecewiseValidationError::OverlappingDomain, enabled[b]};
    return {true};
}

std::wstring SerializePiecewiseDefinition(const PiecewiseFunctionDefinition& definition)
{
    std::wostringstream stream; stream << L"PW1|" << definition.branches.size() << L'|';
    for (const auto& branch : definition.branches)
    {
        stream << (branch.enabled ? 1 : 0) << L'|' <<
            (branch.domain.hasLowerBound ? 1 : 0) << L'|';
        AppendDouble(stream, branch.domain.lowerBound); stream << L'|' <<
            (branch.domain.lowerInclusive ? 1 : 0) << L'|' <<
            (branch.domain.hasUpperBound ? 1 : 0) << L'|';
        AppendDouble(stream, branch.domain.upperBound); stream << L'|' <<
            (branch.domain.upperInclusive ? 1 : 0) << L'|' <<
            branch.expression.size() << L'#' << branch.expression << L'|';
    }
    return stream.str();
}

bool DeserializePiecewiseDefinition(const std::wstring& serialized,
    PiecewiseFunctionDefinition& definition)
{
    if (!serialized.starts_with(L"PW1|")) return false;
    std::size_t position = 4; std::wstring token; std::size_t branchCount = 0;
    if (!ReadToken(serialized, position, token) || !ParseSize(token, branchCount) ||
        branchCount > kMaximumPiecewiseBranches) return false;
    PiecewiseFunctionDefinition candidate;
    for (std::size_t index = 0; index < branchCount; ++index)
    {
        PiecewiseBranch branch;
        if (!ReadToken(serialized, position, token) || !ParseFlag(token, branch.enabled) ||
            !ReadToken(serialized, position, token) || !ParseFlag(token, branch.domain.hasLowerBound) ||
            !ReadToken(serialized, position, token) || !ParseDouble(token, branch.domain.lowerBound) ||
            !ReadToken(serialized, position, token) || !ParseFlag(token, branch.domain.lowerInclusive) ||
            !ReadToken(serialized, position, token) || !ParseFlag(token, branch.domain.hasUpperBound) ||
            !ReadToken(serialized, position, token) || !ParseDouble(token, branch.domain.upperBound) ||
            !ReadToken(serialized, position, token) || !ParseFlag(token, branch.domain.upperInclusive)) return false;
        const std::size_t hash = serialized.find(L'#', position);
        if (hash == std::wstring::npos) return false;
        std::size_t expressionLength = 0;
        if (!ParseSize(serialized.substr(position, hash - position), expressionLength)) return false;
        position = hash + 1;
        if (expressionLength > 512 || position + expressionLength >= serialized.size()) return false;
        branch.expression = serialized.substr(position, expressionLength); position += expressionLength;
        if (serialized[position++] != L'|') return false;
        candidate.branches.push_back(std::move(branch));
    }
    if (position != serialized.size()) return false;
    definition = std::move(candidate); return true;
}

std::wstring FormatFunctionDomain(const FunctionDomain& domain)
{
    std::wostringstream stream;
    stream << (domain.hasLowerBound ? (domain.lowerInclusive ? L"[" : L"(") : L"(")
        << (domain.hasLowerBound ? std::to_wstring(domain.lowerBound) : L"\u2212\u221e") << L", "
        << (domain.hasUpperBound ? std::to_wstring(domain.upperBound) : L"+\u221e")
        << (domain.hasUpperBound ? (domain.upperInclusive ? L"]" : L")") : L")");
    return stream.str();
}

FunctionSampling::FunctionSampleResult SamplePiecewiseFunction(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange,
    const FunctionSampling::FunctionSamplingRequest& request)
{
    FunctionSampling::FunctionSampleResult combined;
    const auto validation = ValidatePiecewiseDefinition(definition, outputRange);
    if (!validation.valid || !FunctionSampling::IsValidFunctionSamplingRequest(request))
        return combined;
    combined.requestValid = true;
    combined.metadata.xMin = request.xMin; combined.metadata.xMax = request.xMax;
    for (const auto& branch : definition.branches)
    {
        if (!branch.enabled) continue;
        const auto parsed = FunctionExpression::ParseExpression(branch.expression);
        FunctionSampling::FunctionSamplingRequest branchRequest = request;
        const auto inheritedFilter = request.domainFilter;
        branchRequest.domainFilter = [domain = branch.domain, inheritedFilter](double x)
        { return domain.Contains(x) && (!inheritedFilter || inheritedFilter(x)); };
        auto sampled = FunctionSampling::SampleFunction(parsed.ast, branchRequest);
        auto clipped = ClipToOutputRange(sampled.geometry, outputRange);
        for (auto& segment : clipped.segments)
            combined.geometry.segments.push_back(std::move(segment));
        for (const auto& asymptote : clipped.asymptotes)
        {
            if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Vertical &&
                !branch.domain.Contains(asymptote.value)) continue;
            if (asymptote.kind == FunctionSampling::FunctionAsymptoteKind::Horizontal)
            {
                const bool directionAllowed = asymptote.direction == FunctionSampling::FunctionAsymptoteDirection::Both ?
                    (!branch.domain.hasLowerBound && !branch.domain.hasUpperBound) :
                    asymptote.direction == FunctionSampling::FunctionAsymptoteDirection::PositiveInfinity ?
                    !branch.domain.hasUpperBound : !branch.domain.hasLowerBound;
                if (!directionAllowed) continue;
            }
            combined.geometry.asymptotes.push_back(asymptote);
        }
        combined.diagnostics.evaluationCount += sampled.diagnostics.evaluationCount;
        combined.diagnostics.validPointCount += sampled.diagnostics.validPointCount;
        combined.diagnostics.invalidPointCount += sampled.diagnostics.invalidPointCount;
    }
    combined.diagnostics.segmentCount = combined.geometry.segments.size();
    return combined;
}
