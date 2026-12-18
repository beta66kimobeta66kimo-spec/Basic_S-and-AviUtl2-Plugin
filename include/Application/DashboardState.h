#pragma once

#include "DatasetChartAdapter.h"
#include "DatasetStatistics.h"
#include "EditorState.h"
#include "MultiDatasetChartPresentation.h"
#include "Application/DatasetRegistry.h"
#include "Animation/AnimationTypes.h"
#include "BezierCurve.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Application
{
enum class DashboardLayout : std::uint8_t
{
    OneByTwo, TwoByTwo, TwoByOne, Single,
    ThreeAboveTwoBelow, TwoAboveThreeBelow, MainWithSideCharts, Research
};

struct DashboardGridPlacement
{
    std::uint32_t row = 0, column = 0, rowSpan = 1, columnSpan = 1;
    auto operator<=>(const DashboardGridPlacement&) const = default;
};

enum class BoardContent : std::uint8_t { Chart, Table, Value, Note, Math };

struct DashboardCard
{
    std::string stableId;
    std::uint32_t slot = 0;
    bool visible = true;
    std::wstring title;
    EditorState chart;
    DataModel::DatasetChartMapping mapping;
    // Stable CardId is independent from this grid placement. Presets derive
    // placement from slot; a future custom layout may persist this value.
    DashboardGridPlacement placement;
    bool usesExplicitPlacement = false;
    DataModel::MultiDatasetPresentationMode multiDatasetMode =
        DataModel::MultiDatasetPresentationMode::Grouped;
    std::vector<DataModel::MultiDatasetSourceSelection> multiDatasetSources;
    // Predicates are scoped to one registry source. Never propagate row IDs
    // to a different data binding. Both predicates operate before rendering.
    DatasetId predicateSource;
    std::optional<DataModel::DatasetFilterSpecification> boardFilter,localFilter;
    BoardContent content=BoardContent::Chart;
    std::wstring annotation;
    std::optional<std::uint64_t> valueRow;
};

enum class DashboardAnimationType : std::uint8_t
{
    None, Fade, Grow, Reveal, Slide
};

// A clip is persisted semantic state.  Runtime progress and frame surfaces
// are deliberately excluded.  The vector-shaped track contract permits a
// later multi-clip extension while PR #113 validates at most one clip.
struct DashboardAnimationClip
{
    std::string stableId;
    double startSeconds = 0.0;
    double durationSeconds = 1.0;
    DashboardAnimationType type = DashboardAnimationType::Fade;
    Animation::AnimationCurve easing = Animation::AnimationCurve::Linear;
    bool enabled = true;
    bool useCustomCurve = false;
    SerializedAnimationCurve customCurve = DefaultAnimationCurve();
    auto operator<=>(const DashboardAnimationClip&) const = default;
};

struct DashboardAnimationTrack
{
    std::string cardId;
    std::vector<DashboardAnimationClip> clips;
    auto operator<=>(const DashboardAnimationTrack&) const = default;
};

struct DashboardState
{
    DashboardLayout layout = DashboardLayout::OneByTwo;
    int width = 1200;
    int height = 700;
    std::uint32_t backgroundColor = 0x0018181Bu;
    double staggerFraction = 0.0;
    int staggerOrder = 0;
    // Absent means the preset's historical default. Values are normalized and
    // never encode a window-size-specific pixel position.
    std::optional<double> columnSplitRatio;
    std::optional<double> rowSplitRatio;
    double timelineDurationSeconds = 3.0;
    bool timelineLoop = false;
    std::vector<DashboardAnimationTrack> animationTracks;
    std::vector<DashboardCard> cards;
};

enum class DashboardTimelineStatus : std::uint8_t
{
    Ready, InvalidTime, InvalidDuration, DuplicateTrack, MissingCard,
    InvalidClip, UnsupportedAnimation
};

struct EvaluatedDashboardCardAnimation
{
    std::string cardId;
    DashboardAnimationType type = DashboardAnimationType::None;
    double linearProgress = 1.0;
    double easedProgress = 1.0;
    bool visible = true;
    bool beforeStart = false;
    bool afterEnd = true;
    auto operator<=>(const EvaluatedDashboardCardAnimation&) const = default;
};

struct EvaluatedDashboardTimeline
{
    DashboardTimelineStatus status = DashboardTimelineStatus::InvalidTime;
    double timeSeconds = 0.0;
    std::vector<EvaluatedDashboardCardAnimation> cards;
    std::wstring diagnostic;
    [[nodiscard]] bool IsReady() const noexcept
    { return status == DashboardTimelineStatus::Ready; }
};

[[nodiscard]] bool IsDashboardAnimationSupported(
    const DashboardCard& card, DashboardAnimationType type) noexcept;
[[nodiscard]] EvaluatedDashboardTimeline EvaluateDashboardAtTime(
    const DashboardState& dashboard, double timeSeconds);

enum class DashboardDividerKind : std::uint8_t
{
    Column, Row
};

struct DashboardDividerLayout
{
    DashboardDividerKind kind=DashboardDividerKind::Column;
    int x=0,y=0,width=0,height=0;
};

struct DashboardCardLayout
{
    std::string stableId;
    int x = 0, y = 0, width = 0, height = 0;
};

[[nodiscard]] bool ValidateDashboardState(const DashboardState& dashboard,
    const std::optional<DataModel::TypedDataset>& dataset,
    std::wstring& diagnostic);
// Multi-Dataset validation resolves each visible card through its canonical
// DatasetId binding.  The legacy overload remains for single-Dataset callers.
[[nodiscard]] bool ValidateDashboardState(const DashboardState& dashboard,
    const DatasetRegistry& datasets,
    const DatasetConsumerBindings& bindings,
    std::wstring& diagnostic);
[[nodiscard]] std::vector<DashboardCardLayout> ResolveDashboardLayout(
    const DashboardState& dashboard, int width, int height,
    int padding = 12, int gap = 12);
[[nodiscard]] std::size_t DashboardLayoutCapacity(DashboardLayout layout) noexcept;
[[nodiscard]] DashboardGridPlacement ResolveDashboardCardPlacement(
    DashboardLayout layout, std::uint32_t slot) noexcept;
[[nodiscard]] std::vector<DashboardDividerLayout> ResolveDashboardDividers(
    const DashboardState& dashboard,int width,int height,
    int padding=12,int gap=12);
[[nodiscard]] bool SetDashboardDividerRatio(DashboardState& dashboard,
    DashboardDividerKind divider,int coordinate,int width,int height,
    int padding=12,int gap=12,int minimumCardSize=96) noexcept;
void ResetDashboardDividerRatio(DashboardState& dashboard,
    DashboardDividerKind divider) noexcept;
}
