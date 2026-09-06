#pragma once

#include "Workflow/WorkflowInstanceState.h"

#include <optional>
#include <string_view>

namespace MatrixEditor
{
enum class GridRole
{
    MatrixSource,
    InputA,
    LocalB,
    ConnectedB,
    Result
};

struct GridViewport
{
    int height = 0;
    bool verticalScroll = false;
};

struct Projection
{
    MatrixOperations::MatrixOperationStep step;
    std::size_t stepIndex = 0;
    std::size_t stepCount = 0;
    bool canPrevious = false;
    bool canNext = false;
    bool canApply = false;
    bool aConnected = false;
    bool bConnected = false;
    bool bLocal = false;
    std::uint64_t revision = 0;
};

[[nodiscard]] Projection Project(const Workflow::MatrixNodeState& state);
[[nodiscard]] bool ParseFiniteCell(std::wstring_view text,
    double& value) noexcept;
[[nodiscard]] bool IsGridEditable(GridRole role) noexcept;
[[nodiscard]] GridViewport CalculateGridViewport(
    std::size_t rows, int rowHeight, int minimumHeight,
    int maximumHeight) noexcept;
[[nodiscard]] std::optional<std::size_t> ResolveHeaderDragTarget(
    std::size_t source, std::size_t target, std::size_t count) noexcept;
}
