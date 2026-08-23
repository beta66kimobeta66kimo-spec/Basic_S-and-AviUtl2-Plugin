#pragma once

#include "DataImportModel.h"

#include <span>
#include <vector>

namespace DataImport
{
enum class CommitPreparationError
{
    None,
    InvalidDataset,
    InvalidRowCount,
    MismatchedCounts,
    YOutsideFloatRange,
    InvalidExplicitX
};

struct PreparedImportCommit
{
    std::vector<float> yValues;
    XData::State xState{};
    XData::SerializedXData100 xStorage{};
};

struct PrepareImportCommitResult
{
    PreparedImportCommit commit;
    CommitPreparationError error = CommitPreparationError::None;

    [[nodiscard]] bool Succeeded() const noexcept
    {
        return error == CommitPreparationError::None;
    }
};

struct ImportHostWritePlan
{
    XData::Mode finalMode = XData::Mode::Ordinal;
    bool writeExplicitXStorage = false;
};

// Host-neutral preflight. No UI or Host mutation is permitted here.
[[nodiscard]] PrepareImportCommitResult PrepareImportCommit(
    const ImportDataset& dataset) noexcept;

// Ordinal X is represented by the Host mode and never requires a physical
// X Data write. Explicit X replaces and confirms the serialized X storage.
[[nodiscard]] ImportHostWritePlan BuildImportHostWritePlan(
    const PreparedImportCommit& prepared) noexcept;

[[nodiscard]] bool MatchesImportedReadback(
    std::span<const float> readbackY,
    const XData::State& readbackX,
    const PreparedImportCommit& expected) noexcept;

[[nodiscard]] bool HasImportedRuntimeGeometryChange(
    std::span<const float> beforeY,
    const XData::State& beforeX,
    const PreparedImportCommit& after) noexcept;
}
