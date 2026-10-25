#pragma once

#include <array>
#include <cstddef>

namespace Workflow::ProjectionControlIds
{
// IDs through 25199 belong to the pre-existing Workflow Projection page,
// including its generated label IDs and Matrix Math Pad controls.  Calculation
// Sequence owns two dedicated, non-overlapping blocks: interactive controls in
// 25200..25299 and their generated labels in 25300..25399.
inline constexpr int kLegacyProjectionControlIdCeiling = 25199;
inline constexpr int kCalculationControlIdBase = 25200;
inline constexpr int kCalculationLabelIdOffset = 100;

inline constexpr int kCalculationSequenceListId =
    kCalculationControlIdBase + 0;
inline constexpr int kCalculationSequenceAddId =
    kCalculationControlIdBase + 1;
inline constexpr int kCalculationSequenceDeleteId =
    kCalculationControlIdBase + 2;
inline constexpr int kCalculationSequenceDuplicateId =
    kCalculationControlIdBase + 3;
inline constexpr int kCalculationSequenceUpId =
    kCalculationControlIdBase + 4;
inline constexpr int kCalculationSequenceDownId =
    kCalculationControlIdBase + 5;
inline constexpr int kCalculationSequenceEnabledId =
    kCalculationControlIdBase + 6;
inline constexpr int kCalculationVectorSourceId =
    kCalculationControlIdBase + 7;
inline constexpr int kCalculationDurationId =
    kCalculationControlIdBase + 8;
inline constexpr int kCalculationEasingId =
    kCalculationControlIdBase + 9;
inline constexpr int kCalculationSummaryId =
    kCalculationControlIdBase + 10;
inline constexpr int kCalculationOperationTypeId =
    kCalculationControlIdBase + 11;
inline constexpr int kCalculationMatrixARowsId = kCalculationControlIdBase + 12;
inline constexpr int kCalculationMatrixAColumnsId = kCalculationControlIdBase + 13;
inline constexpr int kCalculationMatrixBRowsId = kCalculationControlIdBase + 14;
inline constexpr int kCalculationMatrixBColumnsId = kCalculationControlIdBase + 15;
inline constexpr int kCalculationMatrixACellBaseId = kCalculationControlIdBase + 16;
inline constexpr int kCalculationMatrixBCellBaseId = kCalculationControlIdBase + 32;
inline constexpr int kCalculationMatrixALeftBracketId = kCalculationControlIdBase + 48;
inline constexpr int kCalculationMatrixARightBracketId = kCalculationControlIdBase + 49;
inline constexpr int kCalculationMatrixBLeftBracketId = kCalculationControlIdBase + 50;
inline constexpr int kCalculationMatrixBRightBracketId = kCalculationControlIdBase + 51;
inline constexpr int kCalculationMatrixASourceId = kCalculationControlIdBase + 52;
inline constexpr int kCalculationPowerExponentId = kCalculationControlIdBase + 53;
inline constexpr int kCalculationSwapOperandsId = kCalculationControlIdBase + 54;
inline constexpr int kCalculationScalarSourceId = kCalculationControlIdBase + 55;
inline constexpr int kCalculationScalarValueId = kCalculationControlIdBase + 56;
inline constexpr int kCalculationScalarSourceLabelId = kCalculationControlIdBase + 155;
inline constexpr int kCalculationScalarValueLabelId = kCalculationControlIdBase + 156;

inline constexpr std::array kCalculationInteractiveControlIds{
    kCalculationSequenceListId,
    kCalculationSequenceAddId,
    kCalculationSequenceDeleteId,
    kCalculationSequenceDuplicateId,
    kCalculationSequenceUpId,
    kCalculationSequenceDownId,
    kCalculationSequenceEnabledId,
    kCalculationVectorSourceId,
    kCalculationDurationId,
    kCalculationEasingId,
    kCalculationSummaryId,
    kCalculationOperationTypeId,
    kCalculationMatrixARowsId,
    kCalculationMatrixAColumnsId,
    kCalculationMatrixBRowsId,
    kCalculationMatrixBColumnsId,
    kCalculationMatrixACellBaseId+0,kCalculationMatrixACellBaseId+1,
    kCalculationMatrixACellBaseId+2,kCalculationMatrixACellBaseId+3,
    kCalculationMatrixACellBaseId+4,kCalculationMatrixACellBaseId+5,
    kCalculationMatrixACellBaseId+6,kCalculationMatrixACellBaseId+7,
    kCalculationMatrixACellBaseId+8,kCalculationMatrixACellBaseId+9,
    kCalculationMatrixACellBaseId+10,kCalculationMatrixACellBaseId+11,
    kCalculationMatrixACellBaseId+12,kCalculationMatrixACellBaseId+13,
    kCalculationMatrixACellBaseId+14,kCalculationMatrixACellBaseId+15,
    kCalculationMatrixBCellBaseId+0,kCalculationMatrixBCellBaseId+1,
    kCalculationMatrixBCellBaseId+2,kCalculationMatrixBCellBaseId+3,
    kCalculationMatrixBCellBaseId+4,kCalculationMatrixBCellBaseId+5,
    kCalculationMatrixBCellBaseId+6,kCalculationMatrixBCellBaseId+7,
    kCalculationMatrixBCellBaseId+8,kCalculationMatrixBCellBaseId+9,
    kCalculationMatrixBCellBaseId+10,kCalculationMatrixBCellBaseId+11,
    kCalculationMatrixBCellBaseId+12,kCalculationMatrixBCellBaseId+13,
    kCalculationMatrixBCellBaseId+14,kCalculationMatrixBCellBaseId+15,
    kCalculationMatrixALeftBracketId,kCalculationMatrixARightBracketId,
    kCalculationMatrixBLeftBracketId,kCalculationMatrixBRightBracketId,
    kCalculationMatrixASourceId,kCalculationPowerExponentId,
    kCalculationSwapOperandsId,
    kCalculationScalarSourceId,kCalculationScalarValueId,
};

inline constexpr std::array kCalculationLabelControlIds{
    kCalculationOperationTypeId + kCalculationLabelIdOffset,
    kCalculationVectorSourceId + kCalculationLabelIdOffset,
    kCalculationDurationId + kCalculationLabelIdOffset,
    kCalculationEasingId + kCalculationLabelIdOffset,
    kCalculationMatrixARowsId + kCalculationLabelIdOffset,
    kCalculationMatrixBRowsId + kCalculationLabelIdOffset,
    kCalculationMatrixASourceId + kCalculationLabelIdOffset,
    kCalculationPowerExponentId + kCalculationLabelIdOffset,
    kCalculationScalarSourceLabelId,kCalculationScalarValueLabelId,
};

template<std::size_t N>
[[nodiscard]] constexpr bool AreUnique(const std::array<int, N>& ids) noexcept
{
    for (std::size_t left = 0; left < ids.size(); ++left)
        for (std::size_t right = left + 1; right < ids.size(); ++right)
            if (ids[left] == ids[right]) return false;
    return true;
}

[[nodiscard]] constexpr bool CalculationControlIdsAreCollisionFree() noexcept
{
    if (kCalculationControlIdBase <= kLegacyProjectionControlIdCeiling ||
        !AreUnique(kCalculationInteractiveControlIds) ||
        !AreUnique(kCalculationLabelControlIds)) return false;
    for (const int interactive : kCalculationInteractiveControlIds)
    {
        if (interactive < kCalculationControlIdBase ||
            interactive >= kCalculationControlIdBase +
                kCalculationLabelIdOffset) return false;
        for (const int label : kCalculationLabelControlIds)
            if (interactive == label) return false;
    }
    for (const int label : kCalculationLabelControlIds)
        if (label < kCalculationControlIdBase + kCalculationLabelIdOffset ||
            label >= kCalculationControlIdBase +
                2 * kCalculationLabelIdOffset) return false;
    return true;
}

static_assert(CalculationControlIdsAreCollisionFree());
}
