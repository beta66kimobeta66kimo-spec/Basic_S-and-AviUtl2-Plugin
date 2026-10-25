#include "MathematicalParameterTrack.h"

#include <algorithm>
#include <cmath>

namespace Mathematics
{
bool ParameterTrackRange::IsValid() const noexcept
{
    return std::isfinite(minimum) && std::isfinite(maximum) && maximum > minimum;
}

bool MathematicalParameterTrack::IsValid() const noexcept
{
    if (!range.IsValid()) return false;
    for (const auto& handle : handles)
        if (handle.id.empty() || !std::isfinite(handle.value)) return false;
    for (const auto& marker : markers)
        if (marker.id.empty() || !std::isfinite(marker.value)) return false;
    return true;
}

std::optional<double> MapParameterToScreen(const ParameterTrackRange& range,
    double value, double screenStart, double screenEnd) noexcept
{
    if (!range.IsValid() || !std::isfinite(value) ||
        !std::isfinite(screenStart) || !std::isfinite(screenEnd) ||
        screenStart == screenEnd) return std::nullopt;
    return screenStart + (value - range.minimum) /
        (range.maximum - range.minimum) * (screenEnd - screenStart);
}

std::optional<double> MapScreenToParameter(const ParameterTrackRange& range,
    double screen, double screenStart, double screenEnd) noexcept
{
    if (!range.IsValid() || !std::isfinite(screen) ||
        !std::isfinite(screenStart) || !std::isfinite(screenEnd) ||
        screenStart == screenEnd) return std::nullopt;
    const double normalized = (screen - screenStart) / (screenEnd - screenStart);
    return range.minimum + normalized * (range.maximum - range.minimum);
}

bool SetParameterHandleValue(MathematicalParameterTrack& track,
    std::string_view id, double value) noexcept
{
    if (!std::isfinite(value)) return false;
    const auto found = std::find_if(track.handles.begin(), track.handles.end(),
        [id](const auto& item) { return item.id == id; });
    if (found == track.handles.end() || !found->draggable) return false;
    found->value = value;
    return true;
}

bool AddManualSplitMarker(MathematicalParameterTrack& track, double value)
{
    if (!std::isfinite(value)) return false;
    constexpr double epsilon = 1.0e-10;
    for (const auto& marker : track.markers)
        if (std::abs(marker.value - value) <= epsilon) return false;
    std::uint64_t ordinal = 1;
    std::string id;
    do id = "manual.split." + std::to_string(ordinal++);
    while (std::any_of(track.markers.begin(), track.markers.end(),
        [&id](const auto& marker) { return marker.id == id; }));
    track.markers.push_back({std::move(id), value,
        ParameterMarkerKind::ManualSplit, true});
    std::stable_sort(track.markers.begin(), track.markers.end(),
        [](const auto& left, const auto& right)
        { return left.value < right.value; });
    return true;
}

bool RemoveManualSplitMarker(MathematicalParameterTrack& track,
    std::string_view id) noexcept
{
    const auto found = std::find_if(track.markers.begin(), track.markers.end(),
        [id](const auto& marker)
        { return marker.id == id && marker.kind == ParameterMarkerKind::ManualSplit && marker.editable; });
    if (found == track.markers.end()) return false;
    track.markers.erase(found);
    return true;
}

std::vector<double> OrderedParameterMarkers(
    const MathematicalParameterTrack& track)
{
    std::vector<double> values;
    for (const auto& marker : track.markers)
        if (std::isfinite(marker.value)) values.push_back(marker.value);
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end(), [](double a, double b)
        { return std::abs(a - b) <= 1.0e-10; }), values.end());
    return values;
}
}
