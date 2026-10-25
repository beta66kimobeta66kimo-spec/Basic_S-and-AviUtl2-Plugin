set(standalone_files
    "include/Standalone/StandaloneRenderBackend.h"
    "include/Standalone/StandaloneAnimationCurveUI.h"
    "include/Standalone/StandaloneWorkspaceUI.h"
    "src/Standalone/StandaloneRenderBackend.cpp"
    "src/Standalone/BasicSMain.cpp"
    "src/UIPlugin/WorkflowWindow.cpp"
    "src/UIPlugin/WorkflowProjectionPageWindow.cpp"
    "src/UIPlugin/MatrixEditorWindow.cpp"
    "src/UIPlugin/CompositeEditorWindow.cpp"
    "src/FunctionEditorLayout.cpp"
    "src/UIPlugin/FunctionEditorWindow.cpp")

foreach(relative_path IN LISTS standalone_files)
    file(READ "${ROOT}/${relative_path}" contents)
    if(contents MATCHES
        "filter2\\.h|plugin2\\.h|FILTER_PROC_VIDEO|VERTEX_TYPE|VERTEX_COLOR|RegisterPlugin|InitializePlugin")
        message(FATAL_ERROR
            "AviUtl2 dependency leaked into standalone bootstrap: ${relative_path}")
    endif()
endforeach()
