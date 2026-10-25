#include "BarChart.h"
#include "EditorState.h"
#include "Rendering/IRenderBackend.h"
#include "TypedDataset.h"
#include "Workflow/WorkflowRuntime.h"

#include <cassert>
#include <string>

int main()
{
    EditorState state;
    std::wstring error;
    assert(ValidateEditorState(state, error));
    assert(error.empty());

    state.width = 199;
    assert(!ValidateEditorState(state, error));
    assert(error == L"Invalid Width");
    state.width = 600;

    state.xAxisPosition = 3;
    state.xAxisCustomValue = 2.5;
    assert(ValidateEditorState(state, error));

    state.animationHostStart = 50.0;
    state.animationHostEnd = 50.0;
    assert(!ValidateEditorState(state, error));
    assert(error == L"Invalid animation timing or curve");

    RenderColorVertex vertex{};
    vertex.a = 1.0f;
    assert(vertex.a == 1.0f);

    Workflow::WorkflowRuntime runtime;
    (void)runtime;
    DataModel::TypedDataset dataset;
    (void)dataset;

    // Pull an existing chart implementation through the archive rather than
    // proving only that value headers compile.  No Host runtime is involved.
    BarChart chart;
    chart.SetSize(640.0f, 360.0f);
    chart.AddValue(12.0f);
    assert(chart.GetSeries().GetValues().size() == 1);
}
