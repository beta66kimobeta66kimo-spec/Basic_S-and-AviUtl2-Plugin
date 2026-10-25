#pragma once

#include <windows.h>
#include <functional>

namespace Standalone::ParametricControls
{
inline constexpr UINT kValueChangedNotification = 0x7101;

struct NumericSpecification
{
    double minimum = 0.0, maximum = 100.0, step = 1.0, defaultValue = 0.0;
    int precision = 2;
};

[[nodiscard]] double NormalizeNumericValue(double value,
    const NumericSpecification&, bool snap) noexcept;
[[nodiscard]] double NormalizeAngleForEditor(double value,
    double snapDegrees) noexcept;
[[nodiscard]] bool AttachDraggableNumericEdit(HWND edit,
    NumericSpecification specification) noexcept;

[[nodiscard]] bool RegisterAngleDialClass(HINSTANCE instance) noexcept;
void SetAngleDialValue(HWND dial, double degrees) noexcept;
[[nodiscard]] double GetAngleDialValue(HWND dial) noexcept;

struct AngleEditorOptions
{
    double initialAngle = 0.0;
    double defaultAngle = 0.0;
    int precision = 1;
    bool traditionalChinese = false;
    std::function<void(double)> preview;
    std::function<void(double)> accept;
    std::function<void()> cancel;
};

// Modal, owner-bound popup. Preview callbacks are transient; closing, Escape,
// and Cancel restore initialAngle before returning false.
[[nodiscard]] bool ShowAngleEditor(HWND owner,
    const AngleEditorOptions& options, double& acceptedAngle) noexcept;
}
