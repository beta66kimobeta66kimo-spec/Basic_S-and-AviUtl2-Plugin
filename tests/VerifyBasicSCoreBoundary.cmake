set(core_headers
    "include/EditorState.h"
    "include/Rendering/RenderPrimitive.h"
    "include/Rendering/IRenderBackend.h"
    "include/ChartRenderer.h"
    "include/Chart.h"
    "include/BarChart.h"
    "include/TypedDataset.h"
    "include/DatasetChartAdapter.h"
    "include/DatasetChartRecommendation.h"
    "include/ResolvedChartPresentation.h"
    "include/Workflow/WorkflowRuntime.h"
    "include/Application/WorkflowEditorAdapter.h"
    "include/Workflow/WorkflowInstanceState.h")

foreach(relative_path IN LISTS core_headers)
    file(READ "${ROOT}/${relative_path}" contents)
    if(contents MATCHES
        "filter2\\.h|plugin2\\.h|FILTER_PROC_VIDEO|VERTEX_TYPE|VERTEX_COLOR")
        message(FATAL_ERROR
            "AviUtl2 SDK dependency leaked into BasicSCore header: ${relative_path}")
    endif()
endforeach()

# The target source inventory is passed from the real CMake target so this
# guard cannot silently drift away from the assembly it is meant to protect.
string(REPLACE "|" ";" core_sources "${CORE_SOURCES}")
foreach(relative_path IN LISTS core_sources)
    file(READ "${ROOT}/${relative_path}" contents)
    if(contents MATCHES
        "filter2\\.h|plugin2\\.h|FILTER_PROC_VIDEO|VERTEX_TYPE|VERTEX_COLOR|RegisterPlugin|InitializePlugin")
        message(FATAL_ERROR
            "AviUtl2 SDK/lifecycle dependency leaked into BasicSCore source: ${relative_path}")
    endif()
endforeach()
