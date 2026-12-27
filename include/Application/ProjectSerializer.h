#pragma once

#include "Application/EditorApplicationServices.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace Application
{
enum class ProjectSerializerStatus
{
    Success,
    InvalidSnapshot,
    UnsupportedPersistentState,
    WrongMagic,
    UnsupportedSchema,
    Malformed,
    LimitExceeded,
    InvalidValue,
    IoError
};

struct ProjectSerializerResult
{
    ProjectSerializerStatus status = ProjectSerializerStatus::Malformed;
    std::string diagnostic;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == ProjectSerializerStatus::Success; }
};

class ProjectSerializer
{
public:
    static constexpr std::uint32_t kLegacySchemaVersion = 1;
    static constexpr std::uint32_t kDatasetSchemaVersion = 2;
    static constexpr std::uint32_t kExtendedMappingSchemaVersion = 3;
    static constexpr std::uint32_t kSemanticPresentationSchemaVersion = 4;
    static constexpr std::uint32_t kParallelPresentationSchemaVersion = 5;
    static constexpr std::uint32_t kStandaloneDatasetSchemaVersion = 6;
    static constexpr std::uint32_t kDataViewSchemaVersion = 7;
    static constexpr std::uint32_t kAnalysisOperationsSchemaVersion = 8;
    static constexpr std::uint32_t kAnalysisChartSourceSchemaVersion = 9;
    static constexpr std::uint32_t kChartStyleSchemaVersion = 10;
    static constexpr std::uint32_t kDashboardSchemaVersion = 11;
    static constexpr std::uint32_t kAnimationRefinementSchemaVersion = 12;
    static constexpr std::uint32_t kAdvancedPresentationSchemaVersion = 13;
    static constexpr std::uint32_t kDatasetRegistrySchemaVersion = 14;
    static constexpr std::uint32_t kDashboardWorkspaceSchemaVersion = 15;
    static constexpr std::uint32_t kDashboardResizableSchemaVersion = 16;
    static constexpr std::uint32_t kDashboardTimelineSchemaVersion = 17;
    static constexpr std::uint32_t kTransformationPipelineSchemaVersion = 18;
    static constexpr std::uint32_t kWorkflowAnalysisSchemaVersion = 19;
    static constexpr std::uint32_t kRelationalTemporalSchemaVersion = 20;
    static constexpr std::uint32_t kMindMapSchemaVersion = 21;
    static constexpr std::uint32_t kMindMapAdvancedSchemaVersion = 22;
    static constexpr std::uint32_t kMindMapConnectorOverridesSchemaVersion = 23;
    static constexpr std::uint32_t kMindMapPagesSchemaVersion = 24;
    static constexpr std::uint32_t kAnalysisRecordSchemaVersion = 25;
    static constexpr std::uint32_t kDashboardPredicatesSchemaVersion = 26;
    static constexpr std::uint32_t kProbeSchemaVersion = 27;
    static constexpr std::uint32_t kChartProbeSchemaVersion = 28;
    static constexpr std::uint32_t kBoardContentSchemaVersion = 29;
    static constexpr std::uint32_t kViewportSchemaVersion = 30;
    static constexpr std::uint32_t kScientificSchemaVersion = 31;
    static constexpr std::uint32_t kSchemaVersion = 35;

    [[nodiscard]] static ProjectSerializerResult Encode(
        const BasicSDocumentSnapshot& snapshot, std::vector<std::byte>& bytes);
    // Explicit compatibility export used by migrations and frozen-format
    // regression tests. It rejects state that the requested schema cannot
    // represent instead of silently discarding it.
    [[nodiscard]] static ProjectSerializerResult EncodeCompatible(
        const BasicSDocumentSnapshot& snapshot, std::uint32_t schemaVersion,
        std::vector<std::byte>& bytes);
    [[nodiscard]] static ProjectSerializerResult Decode(
        std::span<const std::byte> bytes, BasicSDocumentSnapshot& snapshot);
    [[nodiscard]] static ProjectSerializerResult Save(
        const BasicSDocumentSnapshot& snapshot,
        const std::filesystem::path& path);
    [[nodiscard]] static ProjectSerializerResult Load(
        const std::filesystem::path& path, BasicSDocumentSnapshot& snapshot);
};
}
