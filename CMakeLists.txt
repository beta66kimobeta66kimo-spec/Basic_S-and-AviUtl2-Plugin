cmake_minimum_required(VERSION 3.20)

project(DataVisualization)

set(CMAKE_CXX_STANDARD 20)

# PR #48 bounded Composite transport has one emergency registration-off mode.
set(BASIC_S_COMPOSITE_TRANSPORT_STAGE "0" CACHE STRING
    "PR #48 Composite transport stage (0=bounded production, -1=registration off)")

add_library(DataVisualization SHARED
    src/MediaFilter.cpp
    src/Frame.cpp
    src/FrameProcessor.cpp
    src/CompositeFormalRenderer.cpp
    src/ChartRenderer.cpp
    src/Chart.cpp
    src/BarChart.cpp
    src/BarPresentation.cpp
    src/Canvas.cpp
    src/RectShape.cpp
    src/LineShape.cpp
    src/Axis.cpp
    src/AxisPresentationStyle.cpp
    src/Series.cpp
    src/BarSeries.cpp
    src/Component.cpp
    src/Grid.cpp
    src/ChartBackground.cpp
    src/Scale.cpp
    src/TickGenerator.cpp
    src/LineChart.cpp
    src/LineRenderer.cpp
    src/ScatterChart.cpp
    src/BoxPlotChart.cpp
    src/MatrixData.cpp
    src/MatrixOperation.cpp
    src/HeatmapValueMapping.cpp
    src/HeatmapGeometry.cpp
    src/HeatmapPresentation.cpp
    src/HeatmapMatrixLayout.cpp
    src/HeatmapChart.cpp
    src/XYDataModel.cpp
    src/DataTransform.cpp
    src/CurveLayer.cpp
    src/FunctionExpression.cpp
    src/FunctionSampling.cpp
    src/FunctionRuntime.cpp
    src/FunctionViewport.cpp
    src/CartesianNumericMapper.cpp
    src/ImagePlacement.cpp
    src/ImageResource.cpp
    src/FunctionEditorCore.cpp
    src/PiecewiseFunction.cpp
    src/FunctionAsymptoteGeometry.cpp
    src/FunctionCurveRenderer.cpp
    src/DashedLineGeometry.cpp
    src/CurvePresentation.cpp
    src/CurveRenderer.cpp
    src/NumericAxis.cpp
    src/ExplicitXAxis.cpp
    src/ExplicitXAxisLabels.cpp
    src/NumericYAxis.cpp
    src/NumericYAxisCore.cpp
    src/Statistics.cpp
    src/StatisticalInterval.cpp
    src/StandardDeviationBand.cpp
    src/NormalDistribution.cpp
    src/DistributionFit.cpp
    src/DistributionCurve.cpp
    src/NormalDistributionGeometry.cpp
    src/NormalDistributionPresentation.cpp
    src/NormalDistributionChart.cpp
    src/ReferenceLine.cpp
    src/ReferenceLineRenderer.cpp
    src/AboveBelowMean.cpp
    src/AreaGeometry.cpp
    src/StatisticalOutlier.cpp
    src/RegressionGeometry.cpp
    src/ResidualStatistics.cpp
    src/RegressionResidualBand.cpp
    src/RegressionPresentation.cpp
    src/RegressionLine.cpp
    src/ResidualGeometry.cpp
    src/MarkerRenderer.cpp
    src/PolarRenderer.cpp
    src/PolarChart.cpp
    src/Animation/AnimationProcessor.cpp
    src/Animation/AnimationExecutor.cpp
    src/Animation/AnimationRuntime.cpp
    src/Animation/AnimationCapabilities.cpp
    src/Animation/AnimatedLineGeometry.cpp
    src/Animation/FadeStrategy.cpp
    src/Animation/GrowStrategy.cpp
    src/Animation/IAnimationStrategy.cpp
    src/Workflow/WorkflowIdentity.cpp
    src/Workflow/WorkflowValue.cpp
    src/Workflow/WorkflowNode.cpp
    src/Workflow/WorkflowGraph.cpp
    src/Workflow/WorkflowRuntimeValue.cpp
    src/Workflow/WorkflowEvaluator.cpp
    src/Workflow/WorkflowExecutionPlan.cpp
    src/Workflow/WorkflowRuntime.cpp
    src/Workflow/WorkflowEditorContext.cpp
    src/Workflow/WorkflowEditorBinding.cpp
    src/Workflow/VisualProjectionContextResolver.cpp
    src/Workflow/WorkflowInstanceState.cpp
    src/Workflow/WorkflowCanvasModel.cpp
    src/Workflow/MatrixWorkflowNode.cpp
    src/Workflow/MatrixSourceWorkflowNode.cpp
    src/Workflow/DataWorkflowNode.cpp
    src/Workflow/HeatmapWorkflowNode.cpp
    src/AviUtlRenderBackend.cpp
    src/TextRenderer.cpp
    src/AxisTextLayout.cpp
    src/AxisTextRenderer.cpp
)

target_include_directories(DataVisualization PRIVATE
    include
)
target_compile_definitions(DataVisualization PRIVATE
    BASIC_S_COMPOSITE_TRANSPORT_STAGE=${BASIC_S_COMPOSITE_TRANSPORT_STAGE})

target_link_libraries(DataVisualization PRIVATE
    d3d11
    d3dcompiler
    d2d1
    dwrite
    dxgi
)

option(BASIC_S_TEXT_RENDERER_SMOKE "Draw the Gate B2 formal text smoke line" OFF)
if(BASIC_S_TEXT_RENDERER_SMOKE)
    target_compile_definitions(DataVisualization PRIVATE BASIC_S_TEXT_RENDERER_SMOKE=1)
endif()

# The supplied SDK headers use the system Japanese code page. The formal text
# implementation includes them indirectly through the backend; suppress only
# that source-encoding warning for these otherwise ASCII-only translation units.
set_source_files_properties(src/TextRenderer.cpp src/AxisTextRenderer.cpp
    PROPERTIES COMPILE_OPTIONS "/wd4819")
set_source_files_properties(src/FunctionCurveRenderer.cpp
    PROPERTIES COMPILE_OPTIONS "/wd4819")
set_source_files_properties(src/FunctionExpression.cpp
    tests/FunctionExpressionTests.cpp PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/FunctionEditorCore.cpp src/PiecewiseFunction.cpp
    tests/FunctionEditorTests.cpp PROPERTIES COMPILE_OPTIONS "/utf-8")

set_target_properties(DataVisualization PROPERTIES
    PREFIX ""
    SUFFIX ".auf2"
)



add_library(DataVisualizationUI SHARED
    src/UIPlugin/WindowClient.cpp
    src/UIPlugin/PR61HotfixDiagnostics.cpp
    src/UIPlugin/WorkflowWindow.cpp
    src/UIPlugin/WorkflowProjectionPageWindow.cpp
    src/UIPlugin/CompositeEditorWindow.cpp
    src/UIPlugin/FunctionEditorWindow.cpp
    src/UIPlugin/MatrixEditorWindow.cpp
    src/UIPlugin/MatrixEditorModel.cpp
    src/UIPlugin/Localization.cpp
    src/DataImportWorkflow.cpp
    src/DataImportModel.cpp
    src/DataImportCommit.cpp
    src/DelimitedTextParser.cpp
    src/XYDataModel.cpp
    src/DataTransform.cpp
    src/CurveLayer.cpp
    src/FunctionExpression.cpp
    src/FunctionSampling.cpp
    src/FunctionRuntime.cpp
    src/FunctionAnalysis.cpp
    src/AnalysisAnimation.cpp
    src/FunctionTransition.cpp
    src/FunctionViewport.cpp
    src/CartesianNumericMapper.cpp
    src/ImageResource.cpp
    src/ImagePlacement.cpp
    src/FunctionEditorCore.cpp
    src/FunctionEditorLayout.cpp
    src/PiecewiseFunction.cpp
    src/FunctionAsymptoteGeometry.cpp
    src/DashedLineGeometry.cpp
    src/CurvePresentation.cpp
    src/NumericAxis.cpp
    src/ExplicitXAxis.cpp
    src/Scale.cpp
    src/NumericYAxisCore.cpp
    src/AxisPresentationStyle.cpp
    src/AxisTextLayout.cpp
    src/MatrixData.cpp
    src/MatrixOperation.cpp
    src/HeatmapValueMapping.cpp
    src/HeatmapGeometry.cpp
    src/HeatmapPresentation.cpp
    src/HeatmapMatrixLayout.cpp
    src/Statistics.cpp
    src/StatisticalInterval.cpp
    src/StandardDeviationBand.cpp
    src/NormalDistribution.cpp
    src/DistributionFit.cpp
    src/DistributionCurve.cpp
    src/NormalDistributionGeometry.cpp
    src/NormalDistributionPresentation.cpp
    src/AboveBelowMean.cpp
    src/BarPresentation.cpp
    src/AreaGeometry.cpp
    src/StatisticalOutlier.cpp
    src/RegressionGeometry.cpp
    src/ResidualStatistics.cpp
    src/RegressionResidualBand.cpp
    src/RegressionPresentation.cpp
    src/ResidualGeometry.cpp
    src/Animation/AnimationExecutor.cpp
    src/Animation/AnimationRuntime.cpp
    src/Animation/AnimationCapabilities.cpp
    src/Animation/AnimationUIPresentation.cpp
    src/Animation/AnimatedLineGeometry.cpp
    src/Animation/FadeStrategy.cpp
    src/Animation/GrowStrategy.cpp
    src/Animation/IAnimationStrategy.cpp
    src/Workflow/WorkflowIdentity.cpp
    src/Workflow/WorkflowValue.cpp
    src/Workflow/WorkflowNode.cpp
    src/Workflow/WorkflowGraph.cpp
    src/Workflow/WorkflowRuntimeValue.cpp
    src/Workflow/WorkflowEvaluator.cpp
    src/Workflow/WorkflowExecutionPlan.cpp
    src/Workflow/WorkflowRuntime.cpp
    src/Workflow/WorkflowEditorContext.cpp
    src/Workflow/WorkflowEditorBinding.cpp
    src/Workflow/VisualProjectionContextResolver.cpp
    src/Workflow/GeneratedVisual.cpp
    src/Workflow/GeneratedVisualResolver.cpp
    src/Workflow/UniversalVisualTransition.cpp
    src/Workflow/CrossVisualTransitionRuntime.cpp
    src/Workflow/TransitionPresentation.cpp
    src/Workflow/LiquidTransitionAppearance.cpp
    src/Workflow/PreviewRuntime.cpp
    src/Workflow/WorkflowProjectionPageModel.cpp
    src/Workflow/WorkflowImportAdapter.cpp
    src/Workflow/WorkflowInstanceState.cpp
    src/Workflow/WorkflowCanvasModel.cpp
    src/Workflow/WorkflowWorkspaceTabs.cpp
    src/Workflow/WorkflowCanvasExport.cpp
    src/Workflow/WorkflowCanvasExportSystem.cpp
    src/Workflow/WorkflowCanvasScene.cpp
    src/Workflow/MatrixWorkflowNode.cpp
    src/Workflow/MatrixSourceWorkflowNode.cpp
    src/Workflow/DataWorkflowNode.cpp
    src/Workflow/HeatmapWorkflowNode.cpp
    src/MatrixImport.cpp
    src/MatrixShapeSuggestion.cpp
)

target_include_directories(DataVisualizationUI PRIVATE
    include
)
target_compile_definitions(DataVisualizationUI PRIVATE
    BASIC_S_COMPOSITE_TRANSPORT_STAGE=${BASIC_S_COMPOSITE_TRANSPORT_STAGE})

target_link_libraries(DataVisualizationUI PRIVATE
    comctl32
    comdlg32
    shell32
    ole32
    windowscodecs
    msimg32
)

set_source_files_properties(src/UIPlugin/Localization.cpp PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/UIPlugin/WorkflowProjectionPageWindow.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")

set_target_properties(DataVisualizationUI PROPERTIES
    PREFIX ""
    SUFFIX ".aux2"
)

# Deployment is intentionally explicit: building never copies an artifact from
# a different source/build tree over the current target output. Invoke the
# DeployDataVisualization target only after AviUtl2 has been closed.
set(BASIC_S_AVIUTL2_PLUGIN_DIRECTORY
    "C:/ProgramData/aviutl2/Plugin/DataVisualization+UI" CACHE PATH
    "AviUtl2 directory that receives the matched formal/UI plugin pair")
add_custom_target(DeployDataVisualization
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "${BASIC_S_AVIUTL2_PLUGIN_DIRECTORY}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:DataVisualization>"
        "${BASIC_S_AVIUTL2_PLUGIN_DIRECTORY}/DataVisualization.auf2"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:DataVisualizationUI>"
        "${BASIC_S_AVIUTL2_PLUGIN_DIRECTORY}/DataVisualizationUI.aux2"
    DEPENDS DataVisualization DataVisualizationUI
    COMMENT "Deploying the matched DataVisualization formal/UI binaries"
    VERBATIM)

include(CTest)

if(BUILD_TESTING)
    add_executable(MatrixIOIntegrationTests
        tests/MatrixIOIntegrationTests.cpp
        src/MatrixImport.cpp
        src/MatrixShapeSuggestion.cpp
        src/DelimitedTextParser.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/MatrixData.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp)
    target_include_directories(MatrixIOIntegrationTests PRIVATE include)
    add_test(NAME MatrixIOIntegrationTests COMMAND MatrixIOIntegrationTests)

    add_executable(MatrixWorkflowTests
        tests/MatrixWorkflowTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/MatrixData.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
    )
    target_include_directories(MatrixWorkflowTests PRIVATE include)
    add_test(NAME MatrixWorkflowTests COMMAND MatrixWorkflowTests)

    add_executable(MatrixEditorTests
        tests/MatrixEditorTests.cpp
        src/UIPlugin/MatrixEditorModel.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/MatrixData.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
    )
    target_include_directories(MatrixEditorTests PRIVATE include)
    add_test(NAME MatrixEditorTests COMMAND MatrixEditorTests)

    add_executable(MatrixWorkflowIntegrationTests
        tests/MatrixWorkflowIntegrationTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/MatrixData.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(MatrixWorkflowIntegrationTests PRIVATE include)
    add_test(NAME MatrixWorkflowIntegrationTests COMMAND MatrixWorkflowIntegrationTests)

    add_executable(MatrixOperationTests
        tests/MatrixOperationTests.cpp
        src/MatrixOperation.cpp
        src/MatrixData.cpp
    )
    target_include_directories(MatrixOperationTests PRIVATE include)
    add_test(NAME MatrixOperationTests COMMAND MatrixOperationTests)

    add_executable(WorkflowCoreTests
        tests/WorkflowCoreTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowCoreTests PRIVATE include)
    add_test(NAME WorkflowCoreTests COMMAND WorkflowCoreTests)

    add_executable(WorkflowExecutionTests
        tests/WorkflowExecutionTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowExecutionTests PRIVATE include)
    add_test(NAME WorkflowExecutionTests COMMAND WorkflowExecutionTests)

    add_executable(WorkflowEditorContextTests
        tests/WorkflowEditorContextTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowEditorContextTests PRIVATE include)
    add_test(NAME WorkflowEditorContextTests COMMAND WorkflowEditorContextTests)

    add_executable(WorkflowCanvasModelTests
        tests/WorkflowCanvasModelTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/GeneratedVisual.cpp
        src/Workflow/GeneratedVisualResolver.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/PreviewRuntime.cpp
        src/Workflow/WorkflowProjectionPageModel.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/Workflow/WorkflowWorkspaceTabs.cpp
        src/Workflow/WorkflowCanvasExport.cpp
        src/Workflow/WorkflowCanvasExportSystem.cpp
        src/Workflow/WorkflowCanvasScene.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/UIPlugin/Localization.cpp
        src/FunctionEditorCore.cpp
        src/MatrixOperation.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowCanvasModelTests PRIVATE include)
    target_link_libraries(WorkflowCanvasModelTests PRIVATE
        windowscodecs ole32 gdi32 user32 msimg32)
    add_test(NAME WorkflowCanvasModelTests COMMAND WorkflowCanvasModelTests)

    add_executable(WorkflowOutputTests
        tests/WorkflowOutputTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/GeneratedVisual.cpp
        src/Workflow/GeneratedVisualResolver.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowOutputTests PRIVATE include)
    add_test(NAME WorkflowOutputTests COMMAND WorkflowOutputTests)

    add_executable(UniversalVisualTransitionTests
        tests/UniversalVisualTransitionTests.cpp
        src/Workflow/UniversalVisualTransition.cpp
    )
    target_include_directories(UniversalVisualTransitionTests PRIVATE include)
    add_test(NAME UniversalVisualTransitionTests
        COMMAND UniversalVisualTransitionTests)

    add_executable(CrossVisualTransitionRuntimeTests
        tests/CrossVisualTransitionRuntimeTests.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/CrossVisualTransitionRuntime.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/LiquidTransitionAppearance.cpp
    )
    target_include_directories(CrossVisualTransitionRuntimeTests PRIVATE include)
    add_test(NAME CrossVisualTransitionRuntimeTests
        COMMAND CrossVisualTransitionRuntimeTests)

    add_executable(CompositeWorkflowTests
        tests/CompositeWorkflowTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/MatrixOperation.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(CompositeWorkflowTests PRIVATE include)
    add_test(NAME CompositeWorkflowTests COMMAND CompositeWorkflowTests)

    add_executable(CompositeBoundedTransportTests
        tests/CompositeBoundedTransportTests.cpp)
    target_include_directories(CompositeBoundedTransportTests PRIVATE include)
    target_compile_definitions(CompositeBoundedTransportTests PRIVATE
        BASIC_S_COMPOSITE_TRANSPORT_STAGE=0)
    add_test(NAME CompositeBoundedTransportTests
        COMMAND CompositeBoundedTransportTests)

    add_executable(CompositeFormalLayoutTests
        tests/CompositeFormalLayoutTests.cpp)
    target_include_directories(CompositeFormalLayoutTests PRIVATE include)
    add_test(NAME CompositeFormalLayoutTests
        COMMAND CompositeFormalLayoutTests)

    add_executable(WorkflowInstanceStateTests
        tests/WorkflowInstanceStateTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowEditorContext.cpp
        src/Workflow/WorkflowEditorBinding.cpp
        src/Workflow/VisualProjectionContextResolver.cpp
        src/Workflow/WorkflowImportAdapter.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/MatrixOperation.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
    )
    target_include_directories(WorkflowInstanceStateTests PRIVATE include)
    add_test(NAME WorkflowInstanceStateTests COMMAND WorkflowInstanceStateTests)

    add_executable(AnimationCapabilitiesTests
        tests/AnimationCapabilitiesTests.cpp
        src/Animation/AnimationCapabilities.cpp
        src/Animation/AnimationUIPresentation.cpp
        src/Animation/AnimationExecutor.cpp
        src/Animation/AnimationRuntime.cpp
        src/Animation/AnimatedLineGeometry.cpp
        src/Animation/FadeStrategy.cpp
        src/Animation/GrowStrategy.cpp
        src/Animation/IAnimationStrategy.cpp
        src/HeatmapPresentation.cpp
        src/HeatmapGeometry.cpp
        src/HeatmapValueMapping.cpp
        src/MatrixData.cpp
        src/DistributionCurve.cpp
        src/DistributionFit.cpp
        src/NormalDistribution.cpp
        src/Statistics.cpp
        src/ResidualStatistics.cpp
        src/StatisticalOutlier.cpp
    )
    target_include_directories(AnimationCapabilitiesTests PRIVATE include)
    add_test(NAME AnimationCapabilitiesTests COMMAND AnimationCapabilitiesTests)

    add_executable(HeatmapCoreTests
        tests/HeatmapCoreTests.cpp
        src/MatrixData.cpp
        src/HeatmapValueMapping.cpp
        src/HeatmapGeometry.cpp
        src/HeatmapPresentation.cpp
        src/HeatmapMatrixLayout.cpp
    )
    target_include_directories(HeatmapCoreTests PRIVATE include)
    add_test(NAME HeatmapCoreTests COMMAND HeatmapCoreTests)

    add_executable(ImageResourceTests tests/ImageResourceTests.cpp
        src/ImageResource.cpp src/ImagePlacement.cpp)
    target_include_directories(ImageResourceTests PRIVATE include)
    target_link_libraries(ImageResourceTests PRIVATE windowscodecs ole32)
    add_test(NAME ImageResourceTests COMMAND ImageResourceTests)
    add_executable(BarPresentationTests
        tests/BarPresentationTests.cpp
        src/BarPresentation.cpp
        src/AboveBelowMean.cpp
        src/DataTransform.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
        src/Scale.cpp
    )
    target_include_directories(BarPresentationTests PRIVATE include)
    add_test(NAME BarPresentationTests COMMAND BarPresentationTests)

    add_executable(DataTransformTests
        tests/DataTransformTests.cpp
        src/DataTransform.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
    )
    target_include_directories(DataTransformTests PRIVATE include)
    add_test(NAME DataTransformTests COMMAND DataTransformTests)

    add_executable(MeanDifferenceAreaTests
        tests/MeanDifferenceAreaTests.cpp
        src/AboveBelowMean.cpp
        src/AreaGeometry.cpp
        src/Statistics.cpp
        src/StatisticalOutlier.cpp
        src/Animation/AnimationExecutor.cpp
        src/Animation/AnimationRuntime.cpp
        src/Animation/AnimatedLineGeometry.cpp
        src/Animation/FadeStrategy.cpp
        src/Animation/GrowStrategy.cpp
        src/Animation/IAnimationStrategy.cpp
    )

    target_include_directories(MeanDifferenceAreaTests PRIVATE
        include
    )

    add_test(NAME MeanDifferenceAreaTests COMMAND MeanDifferenceAreaTests)

    add_executable(ResidualGeometryTests
        tests/ResidualGeometryTests.cpp
        src/ResidualGeometry.cpp
        src/Statistics.cpp
    )

    target_include_directories(ResidualGeometryTests PRIVATE
        include
    )

    add_test(NAME ResidualGeometryTests COMMAND ResidualGeometryTests)

    add_executable(RegressionFitTests
        tests/RegressionFitTests.cpp
        src/Statistics.cpp
        src/RegressionGeometry.cpp
        src/Scale.cpp
    )
    target_include_directories(RegressionFitTests PRIVATE include)
    add_test(NAME RegressionFitTests COMMAND RegressionFitTests)

    add_executable(RegressionResidualBandTests
        tests/RegressionResidualBandTests.cpp
        src/Statistics.cpp
        src/ResidualStatistics.cpp
        src/RegressionGeometry.cpp
        src/RegressionResidualBand.cpp
        src/AreaGeometry.cpp
        src/AboveBelowMean.cpp
        src/Scale.cpp
    )
    target_include_directories(RegressionResidualBandTests PRIVATE include)
    add_test(NAME RegressionResidualBandTests COMMAND RegressionResidualBandTests)

    add_executable(RegressionPresentationTests
        tests/RegressionPresentationTests.cpp
        src/Statistics.cpp
        src/ResidualStatistics.cpp
        src/RegressionGeometry.cpp
        src/RegressionResidualBand.cpp
        src/RegressionPresentation.cpp
        src/AreaGeometry.cpp
        src/AboveBelowMean.cpp
        src/Scale.cpp
    )
    target_include_directories(RegressionPresentationTests PRIVATE include)
    add_test(NAME RegressionPresentationTests COMMAND RegressionPresentationTests)

    add_executable(StatisticalIntervalTests
        tests/StatisticalIntervalTests.cpp
        src/StatisticalInterval.cpp
        src/StandardDeviationBand.cpp
        src/AreaGeometry.cpp
        src/Scale.cpp
        src/AboveBelowMean.cpp
        src/ReferenceLine.cpp
        src/Statistics.cpp
    )

    target_include_directories(StatisticalIntervalTests PRIVATE
        include
    )

    add_test(NAME StatisticalIntervalTests COMMAND StatisticalIntervalTests)

    add_executable(NormalDistributionTests
        tests/NormalDistributionTests.cpp
        src/NormalDistribution.cpp
        src/NormalDistributionGeometry.cpp
        src/NormalDistributionPresentation.cpp
        src/Statistics.cpp
        src/DataTransform.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(NormalDistributionTests PRIVATE include)
    add_test(NAME NormalDistributionTests COMMAND NormalDistributionTests)

    add_executable(KernelDensityEstimateTests
        tests/KernelDensityEstimateTests.cpp
        src/DistributionFit.cpp
        src/NormalDistribution.cpp
        src/Statistics.cpp
    )
    target_include_directories(KernelDensityEstimateTests PRIVATE include)
    add_test(NAME KernelDensityEstimateTests COMMAND KernelDensityEstimateTests)

    add_executable(DistributionCurveTests
        tests/DistributionCurveTests.cpp
        src/DistributionCurve.cpp
        src/DistributionFit.cpp
        src/NormalDistribution.cpp
        src/Statistics.cpp
    )
    target_include_directories(DistributionCurveTests PRIVATE include)
    add_test(NAME DistributionCurveTests COMMAND DistributionCurveTests)

    add_executable(XYDataModelTests
        tests/XYDataModelTests.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
        src/ResidualGeometry.cpp
        src/StatisticalOutlier.cpp
    )

    target_include_directories(XYDataModelTests PRIVATE
        include
    )

    add_test(NAME XYDataModelTests COMMAND XYDataModelTests)

    add_executable(NumericAxisTests
        tests/NumericAxisTests.cpp
        src/NumericAxis.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(NumericAxisTests PRIVATE include)
    add_test(NAME NumericAxisTests COMMAND NumericAxisTests)

    add_executable(ExplicitXAxisTests
        tests/ExplicitXAxisTests.cpp
        src/ExplicitXAxis.cpp
        src/ExplicitXAxisLabels.cpp
        src/ChartRenderer.cpp
        src/NumericAxis.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(ExplicitXAxisTests PRIVATE include)
    add_test(NAME ExplicitXAxisTests COMMAND ExplicitXAxisTests)

    add_executable(NumericYAxisTests
        tests/NumericYAxisTests.cpp
        src/NumericYAxis.cpp
        src/NumericYAxisCore.cpp
        src/NumericAxis.cpp
        src/Scale.cpp
        src/XYDataModel.cpp
        src/ExplicitXAxis.cpp
        src/ExplicitXAxisLabels.cpp
        src/ChartRenderer.cpp
        src/Axis.cpp
        src/Grid.cpp
        src/LineShape.cpp
        src/Component.cpp
    )
    target_include_directories(NumericYAxisTests PRIVATE include)
    target_compile_options(NumericYAxisTests PRIVATE /wd4819)
    add_test(NAME NumericYAxisTests COMMAND NumericYAxisTests)

    add_executable(XDataStorageTests tests/XDataStorageTests.cpp)
    target_include_directories(XDataStorageTests PRIVATE include)
    add_test(NAME XDataStorageTests COMMAND XDataStorageTests)

    add_executable(DelimitedTextParserTests
        tests/DelimitedTextParserTests.cpp
        src/DelimitedTextParser.cpp
    )
    target_include_directories(DelimitedTextParserTests PRIVATE include)
    add_test(NAME DelimitedTextParserTests COMMAND DelimitedTextParserTests)

    add_executable(DataImportModelTests
        tests/DataImportModelTests.cpp
        src/DataImportModel.cpp
        src/DelimitedTextParser.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(DataImportModelTests PRIVATE include)
    add_test(NAME DataImportModelTests COMMAND DataImportModelTests)

    add_executable(DataImportWorkflowTests
        tests/DataImportWorkflowTests.cpp
        src/DataImportWorkflow.cpp
        src/DataImportModel.cpp
        src/DelimitedTextParser.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(DataImportWorkflowTests PRIVATE include)
    add_test(NAME DataImportWorkflowTests COMMAND DataImportWorkflowTests)

    add_executable(DataImportCommitTests
        tests/DataImportCommitTests.cpp
        src/DataImportCommit.cpp
        src/DataImportModel.cpp
        src/DelimitedTextParser.cpp
        src/XYDataModel.cpp
    )
    target_include_directories(DataImportCommitTests PRIVATE include)
    add_test(NAME DataImportCommitTests COMMAND DataImportCommitTests)

    add_executable(TextRendererTests tests/TextRendererTests.cpp)
    target_include_directories(TextRendererTests PRIVATE include)
    add_test(NAME TextRendererTests COMMAND TextRendererTests)

    add_executable(AxisTextLayoutTests
        tests/AxisTextLayoutTests.cpp
        src/AxisTextLayout.cpp
        src/AxisPresentationStyle.cpp
    )
    target_include_directories(AxisTextLayoutTests PRIVATE include)
    add_test(NAME AxisTextLayoutTests COMMAND AxisTextLayoutTests)

    add_executable(AxisPresentationStyleTests
        tests/AxisPresentationStyleTests.cpp
        src/AxisPresentationStyle.cpp
        src/AxisTextLayout.cpp
    )
    target_include_directories(AxisPresentationStyleTests PRIVATE include)
    add_test(NAME AxisPresentationStyleTests COMMAND AxisPresentationStyleTests)

    add_executable(InspectorLayoutStateTests
        tests/InspectorLayoutStateTests.cpp
    )
    target_include_directories(InspectorLayoutStateTests PRIVATE include)
    add_test(NAME InspectorLayoutStateTests COMMAND InspectorLayoutStateTests)

    add_executable(CurveLayerTests
        tests/CurveLayerTests.cpp
        src/CurveLayer.cpp
        src/CurvePresentation.cpp
        src/DataTransform.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
    )
    target_include_directories(CurveLayerTests PRIVATE include)
    add_test(NAME CurveLayerTests COMMAND CurveLayerTests)

    add_executable(InspectorControlIdTests tests/InspectorControlIdTests.cpp)
    target_include_directories(InspectorControlIdTests PRIVATE include)
    add_test(NAME InspectorControlIdTests COMMAND InspectorControlIdTests)

    add_executable(WorkflowLauncherUITests tests/WorkflowLauncherUITests.cpp)
    target_include_directories(WorkflowLauncherUITests PRIVATE include)
    add_test(NAME WorkflowLauncherUITests COMMAND WorkflowLauncherUITests)

    add_executable(FunctionExpressionTests
        tests/FunctionExpressionTests.cpp
        src/FunctionExpression.cpp
    )
    target_include_directories(FunctionExpressionTests PRIVATE include)
    add_test(NAME FunctionExpressionTests COMMAND FunctionExpressionTests)

    add_executable(FunctionSamplingTests
        tests/FunctionSamplingTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
    )
    target_include_directories(FunctionSamplingTests PRIVATE include)
    target_compile_options(FunctionSamplingTests PRIVATE /utf-8)
    add_test(NAME FunctionSamplingTests COMMAND FunctionSamplingTests)

    add_executable(FunctionRuntimeTests
        tests/FunctionRuntimeTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/FunctionRuntime.cpp
        src/FunctionViewport.cpp
        src/CartesianNumericMapper.cpp
        src/FunctionEditorCore.cpp
        src/PiecewiseFunction.cpp
        src/FunctionAsymptoteGeometry.cpp
        src/DashedLineGeometry.cpp
        src/XYDataModel.cpp
        src/Scale.cpp
        src/ExplicitXAxis.cpp
        src/NumericAxis.cpp
    )
    target_include_directories(FunctionRuntimeTests PRIVATE include)
    target_compile_options(FunctionRuntimeTests PRIVATE /utf-8)
    add_test(NAME FunctionRuntimeTests COMMAND FunctionRuntimeTests)

    add_executable(FunctionAnalysisTests
        tests/FunctionAnalysisTests.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/AnalysisAnimation.cpp
        src/FunctionTransition.cpp
    )
    target_include_directories(FunctionAnalysisTests PRIVATE include)
    target_compile_options(FunctionAnalysisTests PRIVATE /utf-8)
    add_test(NAME FunctionAnalysisTests COMMAND FunctionAnalysisTests)

    add_executable(FunctionEditorTests
        tests/FunctionEditorTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/FunctionEditorCore.cpp
        src/FunctionEditorLayout.cpp
        src/PiecewiseFunction.cpp
    )
    target_include_directories(FunctionEditorTests PRIVATE include)
    target_compile_options(FunctionEditorTests PRIVATE /utf-8)
    add_test(NAME FunctionEditorTests COMMAND FunctionEditorTests)
endif()
