#pragma once

#include "FunctionSampling.h"

#include <cstddef>
#include <string>
#include <vector>

enum class FunctionInputMode { Expression = 0, Piecewise = 1 };

struct FunctionDomain
{
    bool hasLowerBound = false;
    double lowerBound = 0.0;
    bool lowerInclusive = false;
    bool hasUpperBound = false;
    double upperBound = 0.0;
    bool upperInclusive = false;

    bool Contains(double value) const noexcept;
    bool operator==(const FunctionDomain&) const = default;
};

struct FunctionOutputRange
{
    bool enabled = false;
    bool hasMinimum = true;
    double minimum = -10.0;
    bool minimumInclusive = true;
    bool hasMaximum = true;
    double maximum = 10.0;
    bool maximumInclusive = true;

    bool Contains(double value) const noexcept;
    bool operator==(const FunctionOutputRange&) const = default;
};

struct PiecewiseBranch
{
    bool enabled = true;
    std::wstring expression = L"x";
    FunctionDomain domain;
    bool operator==(const PiecewiseBranch&) const = default;
};

struct PiecewiseFunctionDefinition
{
    std::vector<PiecewiseBranch> branches;
    bool operator==(const PiecewiseFunctionDefinition&) const = default;
};

enum class PiecewiseValidationError
{
    None, NoEnabledBranches, InvalidExpression, InvalidDomain,
    OverlappingDomain, TooManyBranches, InvalidOutputRange
};

struct PiecewiseValidationResult
{
    bool valid = false;
    PiecewiseValidationError error = PiecewiseValidationError::None;
    std::size_t branchIndex = 0;
    std::size_t expressionErrorPosition = 0;
};

inline constexpr std::size_t kMaximumPiecewiseBranches = 16;

PiecewiseValidationResult ValidatePiecewiseDefinition(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange);
std::wstring SerializePiecewiseDefinition(
    const PiecewiseFunctionDefinition& definition);
bool DeserializePiecewiseDefinition(const std::wstring& serialized,
    PiecewiseFunctionDefinition& definition);
std::wstring FormatFunctionDomain(const FunctionDomain& domain);
FunctionSampling::FunctionSampleResult SamplePiecewiseFunction(
    const PiecewiseFunctionDefinition& definition,
    const FunctionOutputRange& outputRange,
    const FunctionSampling::FunctionSamplingRequest& request);
