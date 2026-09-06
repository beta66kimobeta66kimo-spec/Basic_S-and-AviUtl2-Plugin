#pragma once

#include "WorkflowCanvasModel.h"
#include "WorkflowCanvasPresentation.h"
#include "WorkflowCanvasScene.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Workflow
{
enum class WorkflowExportFormat { Png, Svg };
enum class WorkflowExportBackground { Editor, Transparent };
enum class WorkflowExportRange { FullWorkflow };

struct WorkflowExportOptions
{
    WorkflowExportFormat format = WorkflowExportFormat::Png;
    WorkflowExportBackground background = WorkflowExportBackground::Editor;
    bool showGrid = true;
    int rasterScale = 1;
    WorkflowExportRange range = WorkflowExportRange::FullWorkflow;
};

[[nodiscard]] bool IsWorkflowExportRasterScaleEnabled(
    const WorkflowExportOptions& options) noexcept;
[[nodiscard]] int EffectiveWorkflowExportRasterScale(
    const WorkflowExportOptions& options) noexcept;
[[nodiscard]] std::wstring_view WorkflowExportExtension(
    WorkflowExportFormat format) noexcept;
[[nodiscard]] std::wstring EnsureWorkflowExportExtension(
    std::wstring path, WorkflowExportFormat format);

enum class WorkflowExportPlanStatus { Ready, Empty, InvalidBounds, TooLarge };

struct WorkflowExportPlan
{
    WorkflowExportPlanStatus status = WorkflowExportPlanStatus::Empty;
    WorkflowRect worldBounds{};
    double scale = 1.0;
    double padding = 48.0;
    double logicalWidth = 0.0;
    double logicalHeight = 0.0;
    WorkflowExportRasterValidation raster;
};

[[nodiscard]] WorkflowExportPlan CalculateWorkflowExportPlan(
    const WorkflowCanvasModel& model, const WorkflowExportOptions& options,
    double padding = 48.0) noexcept;

[[nodiscard]] WorkflowExportPlan CalculateWorkflowExportPlan(
    const WorkflowCanvasModel& model, double scale = 1.0,
    double padding = 48.0) noexcept;

[[nodiscard]] bool RasterizeWorkflowSceneBgra(
    const WorkflowExportPlan& plan, const WorkflowExportOptions& options,
    const WorkflowScene& scene, std::vector<std::uint8_t>& pixels) noexcept;

[[nodiscard]] bool EncodeWorkflowPngBgra(
    const std::wstring& path, int width, int height,
    const std::uint8_t* pixels, std::size_t stride) noexcept;

[[nodiscard]] bool BuildWorkflowSvgDocument(
    const WorkflowExportPlan& plan, const WorkflowExportOptions& options,
    const WorkflowScene& scene, std::string& document);

[[nodiscard]] bool WriteWorkflowSvgUtf8(
    const std::wstring& path, std::string_view document) noexcept;
}
