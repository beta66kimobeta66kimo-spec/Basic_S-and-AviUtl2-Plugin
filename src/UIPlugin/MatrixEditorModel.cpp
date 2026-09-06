#include "MatrixEditorModel.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cwchar>
#include <string>

namespace MatrixEditor
{
Projection Project(const Workflow::MatrixNodeState& state)
{
    Projection result;
    result.step = state.history.CurrentStep();
    result.stepIndex = state.history.CurrentIndex();
    result.stepCount = state.history.StepCount();
    result.canPrevious = state.history.CanGoPrevious();
    result.canNext = state.history.CanGoNext();
    result.canApply = result.step.validation.IsValid() &&
        result.step.result.has_value();
    result.aConnected = state.upstreamA.has_value();
    result.bConnected = state.upstreamB.has_value();
    result.bLocal = !result.bConnected && state.localB.has_value();
    result.revision = state.revision;
    return result;
}

bool ParseFiniteCell(std::wstring_view text, double& value) noexcept
{
    if (text.empty()) return false;
    std::wstring owned(text);
    wchar_t* end = nullptr;
    errno = 0;
    const double parsed = std::wcstod(owned.c_str(), &end);
    if (end == owned.c_str() || *end != L'\0' || errno == ERANGE ||
        !std::isfinite(parsed)) return false;
    value = parsed;
    return true;
}

bool IsGridEditable(GridRole role) noexcept
{
    return role == GridRole::MatrixSource || role == GridRole::InputA ||
        role == GridRole::LocalB;
}

GridViewport CalculateGridViewport(std::size_t rows, int rowHeight,
    int minimumHeight, int maximumHeight) noexcept
{
    if (rowHeight <= 0 || minimumHeight <= 0 ||
        maximumHeight < minimumHeight) return {};
    constexpr std::size_t kSafeRowLimit = 100000;
    const std::size_t safeRows = (std::min)(rows, kSafeRowLimit);
    const long long content = static_cast<long long>(safeRows + 1) * rowHeight + 2;
    const int height = static_cast<int>((std::clamp)(content,
        static_cast<long long>(minimumHeight),
        static_cast<long long>(maximumHeight)));
    return {height, content > maximumHeight};
}

std::optional<std::size_t> ResolveHeaderDragTarget(
    std::size_t source, std::size_t target, std::size_t count) noexcept
{
    if (source >= count || target >= count || source == target)
        return std::nullopt;
    return target;
}
}
