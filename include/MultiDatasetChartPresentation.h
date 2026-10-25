#pragma once

#include "Application/DatasetRegistry.h"
#include "ChartType.h"
#include "ResolvedChartPresentation.h"
#include "PolarGeometry.h"

#include <span>

namespace DataModel
{
enum class MultiDatasetPresentationMode : std::uint8_t
{
    Overlay, Faceted, Grouped, Stacked, PercentStacked,
    SideBySidePies, ConcentricRings, CommonBins, Difference
};

struct MultiDatasetSourceSelection
{
    Application::DatasetId datasetId;
    DatasetChartMapping mapping;
    auto operator<=>(const MultiDatasetSourceSelection&) const = default;
};

struct ChartMultiDatasetCapability
{
    ChartType chartType=ChartType::Bar;
    std::vector<MultiDatasetPresentationMode> supportedModes;
    bool requiresAlignedCategories=false;
    bool requiresCompatibleUnits=false;
    bool supportsAnimation=false;
};

enum class MultiDatasetResolutionStatus : std::uint8_t
{
    Ready,TooFewSources,MissingDataset,InvalidMapping,UnsupportedMode,
    UnalignedCategories,IncompatibleUnits,InvalidPercentageDomain,
    MissingCommonBins,InvalidSourceCount,AmbiguousDifference
};

enum class MultiDatasetRenderAdapter : std::uint8_t
{
    Combined, Faceted, ConcentricRings
};

struct ResolvedMultiDatasetPresentation
{
    MultiDatasetResolutionStatus status=MultiDatasetResolutionStatus::TooFewSources;
    ChartType chartType=ChartType::Bar;
    MultiDatasetPresentationMode mode=MultiDatasetPresentationMode::Overlay;
    std::vector<Application::DatasetId> datasetIds;
    std::vector<std::wstring> sourceLabels;
    std::vector<ResolvedChartPresentation> sources;
    std::string diagnostic;
    [[nodiscard]] bool IsReady()const noexcept
    {return status==MultiDatasetResolutionStatus::Ready;}
};

// Derived presentation plan only. It retains one independently resolved
// presentation per panel/ring when flattening would change the data meaning.
struct ResolvedMultiDatasetRenderPlan
{
    MultiDatasetResolutionStatus status=
        MultiDatasetResolutionStatus::UnsupportedMode;
    MultiDatasetRenderAdapter adapter=MultiDatasetRenderAdapter::Combined;
    std::vector<ResolvedChartPresentation> presentations;
    std::vector<Application::DatasetId> datasetIds;
    std::vector<std::wstring> sourceLabels;
    std::string diagnostic;
    [[nodiscard]] bool IsReady()const noexcept
    {return status==MultiDatasetResolutionStatus::Ready&&!presentations.empty();}
};

struct MultiDatasetPolarSourceGeometry
{
    Application::DatasetId datasetId;
    std::wstring sourceLabel;
    float viewportLeft=0.0f,viewportTop=0.0f,viewportRight=0.0f,
        viewportBottom=0.0f;
    float labelX=0.0f,labelY=0.0f;
    float centerX=0.0f,centerY=0.0f,innerRadius=0.0f,outerRadius=0.0f;
    std::vector<PolarSector> sectors;
};

struct MultiDatasetPolarGeometry
{
    MultiDatasetResolutionStatus status=
        MultiDatasetResolutionStatus::UnsupportedMode;
    std::vector<MultiDatasetPolarSourceGeometry> sources;
    std::vector<ResolvedChartCategory> categories;
    std::string diagnostic;
    [[nodiscard]] bool IsReady()const noexcept
    {return status==MultiDatasetResolutionStatus::Ready&&!sources.empty();}
};

[[nodiscard]] ChartMultiDatasetCapability MultiDatasetCapabilityFor(
    ChartType chartType,int polarStyle=0);
[[nodiscard]] ResolvedMultiDatasetPresentation ResolveMultiDatasetPresentation(
    const Application::DatasetRegistry& registry,ChartType chartType,
    int polarStyle,MultiDatasetPresentationMode mode,
    std::span<const MultiDatasetSourceSelection> selections);

// Legacy aligned combination entry point retained for callers that explicitly
// require one Cartesian presentation. Family-specific adapters are selected
// by BuildMultiDatasetRenderPlan without mutating canonical Dataset state.
[[nodiscard]] ResolvedChartPresentation CombineAlignedMultiDatasetPresentation(
    const ResolvedMultiDatasetPresentation& source);
[[nodiscard]] ResolvedMultiDatasetRenderPlan BuildMultiDatasetRenderPlan(
    const ResolvedMultiDatasetPresentation& source);
[[nodiscard]] MultiDatasetPolarGeometry BuildMultiDatasetPolarGeometry(
    const ResolvedMultiDatasetRenderPlan& plan,
    MultiDatasetPresentationMode mode,int width,int height,
    std::span<const Color> categoryColors,float startAngleDegrees=0.0f,
    bool clockwise=true,bool borderEnabled=true,
    Color borderColor={0,0,0,1},float borderWidth=1.0f,
    float topReserve=0.0f);
}
