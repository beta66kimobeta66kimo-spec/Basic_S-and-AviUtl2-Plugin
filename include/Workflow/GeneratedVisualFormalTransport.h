#pragma once

#include "Animation/AnimationTypes.h"
#include "CrossVisualTransitionRuntime.h"
#include "TransitionState.h"
#include "TemporalVisualSequence.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace Workflow::GeneratedVisualFormalTransport
{
inline constexpr std::size_t kHostDataPayloadLimit = 1024;
inline constexpr std::size_t kMaximumElements = 16;
inline constexpr std::size_t kEndpointCount = 4;
inline constexpr std::size_t kPointChunkCount = 7;
inline constexpr std::size_t kPointsPerChunk = 120;
inline constexpr std::size_t kMaximumPoints =
    kPointChunkCount * kPointsPerChunk;
inline constexpr std::uint32_t kSchemaVersion = 4;
inline constexpr std::uint32_t kCommitMarker = 0x54495657u; // "WVIT"

inline constexpr const wchar_t* kHeaderItemName =
    L"Workflow Generated Header";
inline constexpr std::array<const wchar_t*, kEndpointCount> kEndpointItemNames{
    L"Workflow Generated Source", L"Workflow Generated Target",
    L"Workflow Generated Sequence Endpoint 3",
    L"Workflow Generated Sequence Endpoint 4"};
inline constexpr std::array<const wchar_t*, kPointChunkCount> kPointItemNames{
    L"Workflow Generated Points 1", L"Workflow Generated Points 2",
    L"Workflow Generated Points 3", L"Workflow Generated Points 4",
    L"Workflow Generated Sequence Points 5",
    L"Workflow Generated Sequence Points 6",
    L"Workflow Generated Sequence Points 7"};

inline constexpr std::uint32_t kHeaderMagic = 0x48564757u;
inline constexpr std::uint32_t kEndpointMagic = 0x45564757u;
inline constexpr std::uint32_t kPointMagic = 0x50564757u;

struct SegmentRecord
{
    std::int32_t mode = 0;
    std::int32_t easing = 0;
    std::int32_t strategySelection = 0;
    std::int32_t appearanceMode = 0;
    std::int32_t quality = 0;
    std::uint32_t sourceEndpointIndex = 0;
    std::uint32_t targetEndpointIndex = 0;
    double duration = 1.0;
    double fluidity = 0.5;
    double splitMergeEventProgress = 0.5;
};

// Appended rather than inserted into SegmentRecord so the complete v2 prefix
// remains byte-for-byte readable.
struct MotionRecord
{
    std::int32_t profile = static_cast<std::int32_t>(MotionProfile::Balanced);
    double stagger = 0.15;
    double travelArc = 0.10;
    double settle = 0.08;
};

struct Header
{
    std::uint32_t magic = kHeaderMagic;
    std::uint32_t schemaVersion = kSchemaVersion;
    std::uint64_t generation = 0;
    std::uint32_t valid = 0;
    std::uint32_t commitMarker = 0;
    std::int32_t logicalWidth = 600;
    std::int32_t logicalHeight = 400;
    float viewportX = 0.0f;
    float viewportY = 0.0f;
    float viewportWidth = 600.0f;
    float viewportHeight = 400.0f;
    std::uint32_t pointCount = 0;
    std::int32_t mode = 0;
    std::int32_t easing = 0;
    std::int32_t strategySelection = 0;
    std::int32_t appearanceMode = 0;
    std::int32_t quality = 0;
    double fluidity = 0.5;
    double splitMergeEventProgress = 0.5;
    std::uint32_t keyVisualCount = 0;
    std::uint32_t segmentCount = 0;
    std::array<SegmentRecord, kMaximumTemporalSequenceSegments> segments{};
    std::array<MotionRecord, kMaximumTemporalSequenceSegments> motion{};
};

struct ElementRecord
{
    float anchorX = 0.0f;
    float anchorY = 0.0f;
    std::uint32_t color = 0;
    std::uint32_t boundaryOffset = 0;
    std::uint32_t boundaryCount = 0;
};

struct Endpoint
{
    std::uint32_t magic = kEndpointMagic;
    std::uint32_t schemaVersion = kSchemaVersion;
    std::uint64_t generation = 0;
    std::uint32_t endpointIndex = 0;
    std::uint32_t valid = 0;
    std::int32_t kind = 0;
    std::uint32_t representations = 0;
    std::uint32_t topology = 0;
    std::uint32_t elementCount = 0;
    std::uint32_t curveOffset = 0;
    std::uint32_t curveCount = 0;
    std::array<ElementRecord, kMaximumElements> elements{};
};

struct PointRecord
{
    float x = 0.0f;
    float y = 0.0f;
};

struct PointChunk
{
    std::uint32_t magic = kPointMagic;
    std::uint32_t schemaVersion = kSchemaVersion;
    std::uint64_t generation = 0;
    std::uint32_t chunkIndex = 0;
    std::uint32_t count = 0;
    std::array<PointRecord, kPointsPerChunk> points{};
};

struct TransportSet
{
    Header header{};
    std::array<Endpoint, kEndpointCount> endpoints{};
    std::array<PointChunk, kPointChunkCount> pointChunks{};
};

enum class ValidationError
{
    None,
    Unavailable,
    InvalidHeader,
    GenerationMismatch,
    InvalidEndpoint,
    TooManyElements,
    TooManyPoints,
    InvalidPoint,
    InvalidTransition,
    InvalidSequence,
};

struct Decoded
{
    ValidationError error = ValidationError::Unavailable;
    Header header{};
    std::array<TransitionGeometryInput, kEndpointCount> endpoints;
    std::array<TransitionNodeState, kMaximumTemporalSequenceSegments> transitions;
    std::array<double, kMaximumTemporalSequenceSegments> durations{};
    std::size_t keyVisualCount = 0;
    std::size_t segmentCount = 0;
    // Compatibility aliases for the first segment.
    TransitionGeometryInput source;
    TransitionGeometryInput target;
    TransitionNodeState transition;

    [[nodiscard]] bool IsAvailable() const noexcept
    {
        return error == ValidationError::None;
    }
};

template<typename T>
inline constexpr bool IsHostDescriptor =
    std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> &&
    sizeof(T) <= kHostDataPayloadLimit;

static_assert(IsHostDescriptor<Header>);
static_assert(IsHostDescriptor<Endpoint>);
static_assert(IsHostDescriptor<PointChunk>);

template<typename T>
[[nodiscard]] inline std::string EncodeHostDataHex(const T& value)
{
    static_assert(std::is_trivially_copyable_v<T>);
    static constexpr char digits[] = "0123456789ABCDEF";
    const auto* bytes = reinterpret_cast<const unsigned char*>(&value);
    std::string result;
    result.reserve(sizeof(T) * 2);
    for (std::size_t index = 0; index < sizeof(T); ++index)
    {
        result.push_back(digits[bytes[index] >> 4]);
        result.push_back(digits[bytes[index] & 15]);
    }
    return result;
}

[[nodiscard]] inline int HexDigit(char value) noexcept
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

template<typename T>
[[nodiscard]] inline bool DecodeHostDataHex(std::string_view encoded,
    T& value) noexcept
{
    static_assert(std::is_trivially_copyable_v<T>);
    if (encoded.size() != sizeof(T) * 2) return false;
    auto* bytes = reinterpret_cast<unsigned char*>(&value);
    for (std::size_t index = 0; index < sizeof(T); ++index)
    {
        const int high = HexDigit(encoded[index * 2]);
        const int low = HexDigit(encoded[index * 2 + 1]);
        if (high < 0 || low < 0) return false;
        bytes[index] = static_cast<unsigned char>((high << 4) | low);
    }
    return true;
}

template<typename T>
[[nodiscard]] inline bool HostDataReadbackMatches(std::string_view encoded,
    const T& expected) noexcept
{
    T actual{};
    return DecodeHostDataHex(encoded, actual) &&
        std::memcmp(&actual, &expected, sizeof(T)) == 0;
}

[[nodiscard]] inline TransportSet MakeUnavailable(
    std::uint64_t generation) noexcept
{
    TransportSet result;
    result.header.generation = generation;
    for (std::size_t index = 0; index < result.endpoints.size(); ++index)
    {
        result.endpoints[index].generation = generation;
        result.endpoints[index].endpointIndex =
            static_cast<std::uint32_t>(index);
    }
    for (std::size_t index = 0; index < result.pointChunks.size(); ++index)
    {
        result.pointChunks[index].generation = generation;
        result.pointChunks[index].chunkIndex =
            static_cast<std::uint32_t>(index);
    }
    return result;
}

[[nodiscard]] ValidationError Encode(const TransitionGeometryInput& source,
    const TransitionGeometryInput& target, const TransitionNodeState& transition,
    int logicalWidth, int logicalHeight, std::uint64_t generation,
    TransportSet& result) noexcept;

[[nodiscard]] ValidationError EncodeSequence(
    const std::vector<TransitionGeometryInput>& keyVisuals,
    const std::vector<TransitionNodeState>& transitions,
    const std::vector<double>& durations, int logicalWidth, int logicalHeight,
    std::uint64_t generation, TransportSet& result) noexcept;

[[nodiscard]] Decoded Decode(const TransportSet& transport) noexcept;
}
