#pragma once

#include "MathematicalRelationAnalysis.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Mathematics
{
enum class ParameterHandleRole { Start, End, AnalysisPoint };
enum class ParameterMarkerKind { ManualSplit, Structural, SpecialPoint };

struct ParameterTrackRange
{
    double minimum = -1.0;
    double maximum = 1.0;
    FunctionExpression::VariableIdentifier variable =
        FunctionExpression::VariableIdentifier::X;
    [[nodiscard]] bool IsValid() const noexcept;
};

struct ParameterHandle
{
    std::string id;
    double value = 0.0;
    ParameterHandleRole role = ParameterHandleRole::Start;
    bool draggable = true;
};

struct ParameterMarker
{
    std::string id;
    double value = 0.0;
    ParameterMarkerKind kind = ParameterMarkerKind::ManualSplit;
    bool editable = true;
};

struct ParameterInterval
{
    double start = 0.0;
    double end = 0.0;
    IntegralResult result;
};

struct MathematicalParameterTrack
{
    ParameterTrackRange range;
    std::vector<ParameterHandle> handles;
    std::vector<ParameterMarker> markers;
    std::vector<ParameterInterval> intervals;

    [[nodiscard]] bool IsValid() const noexcept;
};

[[nodiscard]] std::optional<double> MapParameterToScreen(
    const ParameterTrackRange& range, double value,
    double screenStart, double screenEnd) noexcept;
[[nodiscard]] std::optional<double> MapScreenToParameter(
    const ParameterTrackRange& range, double screen,
    double screenStart, double screenEnd) noexcept;
[[nodiscard]] bool SetParameterHandleValue(MathematicalParameterTrack& track,
    std::string_view id, double value) noexcept;
[[nodiscard]] bool AddManualSplitMarker(MathematicalParameterTrack& track,
    double value);
[[nodiscard]] bool RemoveManualSplitMarker(MathematicalParameterTrack& track,
    std::string_view id) noexcept;
[[nodiscard]] std::vector<double> OrderedParameterMarkers(
    const MathematicalParameterTrack& track);
}
