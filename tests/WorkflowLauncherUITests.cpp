#include "Workflow/WorkflowLauncherUI.h"

#include <cstdlib>
#include <iostream>

namespace
{
void Require(bool condition, const char* message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
}
}

int main()
{
    using namespace Workflow;

    const auto legacy = ChildPolicyFor(WindowClientRole::LegacyEditor);
    Require(legacy.createLegacyControls, "legacy role owns legacy controls");
    Require(!legacy.createOpenWorkflowButton,
        "legacy role does not own launcher controls");

    const auto launcher = ChildPolicyFor(WindowClientRole::WorkflowLauncher);
    Require(!launcher.createLegacyControls,
        "launcher role must not own legacy controls");
    Require(launcher.createOpenWorkflowButton,
        "launcher role owns only its open button");

    const auto standard = CalculateWorkflowLauncherLayout(300, 92, 96);
    Require(standard.visible && standard.x == 12 && standard.y == 12,
        "standard launcher padding");
    Require(standard.width == 276 && standard.height == 32,
        "standard launcher button geometry");

    const auto narrow = CalculateWorkflowLauncherLayout(20, 20, 96);
    Require(narrow.visible && narrow.width > 0 && narrow.height > 0,
        "narrow dock geometry stays positive");
    Require(narrow.x + narrow.width <= 20 &&
        narrow.y + narrow.height <= 20,
        "narrow dock geometry stays inside client");

    const auto highDpi = CalculateWorkflowLauncherLayout(450, 138, 144);
    Require(highDpi.x == 18 && highDpi.y == 18 &&
        highDpi.width == 414 && highDpi.height == 48,
        "launcher layout scales with DPI");

    Require(!CalculateWorkflowLauncherLayout(0, 92, 96).visible,
        "zero-width client has no layout");
    Require(IsOpenWorkflowCommand(WindowClientRole::WorkflowLauncher,
        1, 0, 1, 0), "launcher routes its open command");
    Require(!IsOpenWorkflowCommand(WindowClientRole::LegacyEditor,
        1, 0, 1, 0), "legacy role cannot route launcher command");

    std::cout << "Workflow launcher UI tests passed\n";
    return 0;
}
