#pragma once

#include "Animation/AnimationTypes.h"

#include <memory>
#include <string>

class Chart;
struct EditorState;
struct MathematicalAnalysisState;
struct MathematicalAnalysisResult;
namespace DataModel { struct ResolvedChartPresentation; }

enum class EditorStateChartBuildStatus
{
    Ready,
    InvalidState,
    UnsupportedChart,
    InvalidData,
    UnsupportedAnalysis
};

struct EditorStateChartBuildResult
{
    EditorStateChartBuildStatus status =
        EditorStateChartBuildStatus::InvalidState;
    std::unique_ptr<Chart> chart;
    Animation::RenderState renderState;
    std::wstring error;

    [[nodiscard]] bool IsReady() const noexcept
    {
        return status == EditorStateChartBuildStatus::Ready && chart != nullptr;
    }
};

// Host-neutral EditorState -> existing Chart assembly authority.  Frontends
// own interaction and persistence; mathematical and presentation semantics
// remain in the existing Core chart/data/animation implementations.
[[nodiscard]] EditorStateChartBuildResult BuildEditorStateChart(
    const EditorState& state, int viewportWidth, int viewportHeight,
    const MathematicalAnalysisState* analysis = nullptr,
    const MathematicalAnalysisResult* analysisResult = nullptr,
    const DataModel::ResolvedChartPresentation* presentation = nullptr);

// Animation-only projection used by high-frequency Standalone playback and
// curve dragging.  The immutable Chart assembly may be retained while the
// existing shared AnimationRuntime produces the newest RenderState.
[[nodiscard]] Animation::RenderState BuildEditorStateRenderState(
    const EditorState& state);
