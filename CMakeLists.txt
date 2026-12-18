cmake_minimum_required(VERSION 3.20)

project(DataVisualization)

set(CMAKE_CXX_STANDARD 20)

option(BASIC_S_ENABLE_PR98_T2_DIAGNOSTICS
    "Enable aggregate hosted Transition preview performance diagnostics" OFF)

# PR #48 bounded Composite transport has one emergency registration-off mode.
set(BASIC_S_COMPOSITE_TRANSPORT_STAGE "0" CACHE STRING
    "PR #48 Composite transport stage (0=bounded production, -1=registration off)")

# PR #88 truthful host-independent assembly. This is intentionally a bounded
# first extraction: Formal/UI may still compile additional legacy source lists,
# but both consume the same EditorState validation and public Core boundary.
set(BASIC_S_CORE_SOURCES
    src/MindMap/MindMapDocument.cpp
    src/Application/DocumentSession.cpp
    src/Application/EditorApplicationServices.cpp
    src/Application/DatasetRegistry.cpp
    src/Application/DashboardState.cpp
    src/Application/DashboardRenderer.cpp
    src/Application/WorkflowEditorAdapter.cpp
    src/Application/RasterImageExport.cpp
    src/Application/AnimationFrameExport.cpp
    src/Application/ApplicationPreferences.cpp
    src/Application/PersistentValueRecords.cpp
    src/Application/ProjectSerializer.cpp
    src/EditorStateValidation.cpp
    src/EditorStateChartBuilder.cpp
    src/ExploratoryChart.cpp
    src/DelimitedTextParser.cpp
    src/DataImportModel.cpp
    src/ChartRenderer.cpp
    src/ChartGallery.cpp
    src/Chart.cpp
    src/BarChart.cpp
    src/Canvas.cpp
    src/RectShape.cpp
    src/LineShape.cpp
    src/Axis.cpp
    src/AxisPresentationStyle.cpp
    src/AxisTextLayout.cpp
    src/AxisTextRenderer.cpp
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
    src/BarPresentation.cpp
    src/HeatmapValueMapping.cpp
    src/HeatmapGeometry.cpp
    src/HeatmapPresentation.cpp
    src/HeatmapMatrixLayout.cpp
    src/HeatmapChart.cpp
    src/CurveLayer.cpp
    src/CurvePresentation.cpp
    src/CurveRenderer.cpp
    src/DataTransform.cpp
    src/XYDataModel.cpp
    src/CartesianNumericMapper.cpp
    src/ImagePlacement.cpp
    src/ImageResource.cpp
    src/Statistics.cpp
    src/StatisticalInterval.cpp
    src/StandardDeviationBand.cpp
    src/NormalDistribution.cpp
    src/DistributionFit.cpp
    src/DistributionCurve.cpp
    src/NormalDistributionGeometry.cpp
    src/FunctionExpression.cpp
    src/FunctionAnalysis.cpp
    src/FunctionAnalysisRenderer.cpp
    src/FunctionSampling.cpp
    src/MathematicalRelation.cpp
    src/MathematicalRelationAnalysis.cpp
    src/MathematicalRelationSampling.cpp
    src/PiecewiseFunction.cpp
    src/RelationSystem.cpp
    src/FunctionRuntime.cpp
    src/FunctionViewport.cpp
    src/FunctionEditorCore.cpp
    src/FunctionAsymptoteGeometry.cpp
    src/FunctionAnimationGeometry.cpp
    src/FunctionCurveRenderer.cpp
    src/DashedLineGeometry.cpp
    src/NumericAxis.cpp
    src/ExplicitXAxis.cpp
    src/ExplicitXAxisLabels.cpp
    src/NumericYAxis.cpp
    src/NumericYAxisCore.cpp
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
    src/MatrixData.cpp
    src/MatrixOperation.cpp
    src/TypedDataset.cpp
    src/DatasetStatistics.cpp
    src/StatisticalEngine.cpp
    src/DataTransformationPipeline.cpp
    src/DatasetRelationalTransform.cpp
    src/StatisticalInference.cpp
    src/ProbabilityModel.cpp
    src/ResearchFormula.cpp
    src/Application/FormulaTransaction.cpp
    src/StatisticalRegression.cpp
    src/ExploratoryStatistics.cpp
    src/ResolvedAnalysisData.cpp
    src/DatasetPipelineInspection.cpp
    src/DatasetPipelineWorkspace.cpp
    src/DatasetChartAdapter.cpp
    src/DatasetChartRecommendation.cpp
    src/ResolvedChartPresentation.cpp
    src/DataViewPresentation.cpp
    src/DataViewTransition.cpp
    src/MultiSeriesChart.cpp
    src/MultiDatasetChartPresentation.cpp
    src/MathematicalParameterTrack.cpp
    src/IntegralDecomposition.cpp
    src/RelationDatasetSampling.cpp
    src/MathPresentationFixed.cpp
    src/MathematicalAnimation.cpp
    src/MatrixCalculationSequence.cpp
    src/MathematicalAnimationRenderer.cpp
    src/Animation/AnimationProcessor.cpp
    src/Animation/AnimationExecutor.cpp
    src/Animation/AnimationRuntime.cpp
    src/Animation/AnimationCapabilities.cpp
    src/Animation/AnimationRefinement.cpp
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
    src/Workflow/WorkflowInstanceState.cpp
    src/Workflow/WorkflowCanvasModel.cpp
    src/Workflow/WorkflowPresentationPersistence.cpp
    src/Workflow/WorkflowDocumentSnapshot.cpp
    src/Workflow/WorkflowPresentationHistory.cpp
    src/Workflow/MatrixWorkflowNode.cpp
    src/Workflow/MatrixSourceWorkflowNode.cpp
    src/Workflow/DataWorkflowNode.cpp
    src/Workflow/DatasetAnalysisWorkflowNode.cpp
    src/Workflow/HeatmapWorkflowNode.cpp
    src/Workflow/RelationSamplingWorkflowNode.cpp
    src/Workflow/UniversalVisualTransition.cpp
    src/Workflow/CrossVisualTransitionRuntime.cpp
    src/Workflow/TransitionMotionGrammar.cpp
    src/Workflow/TransitionPresentation.cpp
    src/Workflow/LiquidTransitionAppearance.cpp
    src/Workflow/TemporalVisualSequence.cpp
    src/Workflow/StableFunctionSampling.cpp
    src/Workflow/FunctionTransitionGeometry.cpp
    src/Workflow/EditorStateTransitionGeometry.cpp
    src/Workflow/ResolvedVisualPresentation.cpp
    src/Workflow/GeneratedVisualSurfaceRenderer.cpp
    src/Rendering/RgbaSurface.cpp)

add_library(BasicSCore STATIC ${BASIC_S_CORE_SOURCES})
target_include_directories(BasicSCore PUBLIC include)
set_target_properties(BasicSCore PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Host-independent localization resources are shared by both frontends.
add_library(BasicSLocalization STATIC src/UIPlugin/Localization.cpp)
target_include_directories(BasicSLocalization PUBLIC include)
set_source_files_properties(src/UIPlugin/Localization.cpp PROPERTIES COMPILE_OPTIONS "/utf-8")

# PR #89 first standalone architecture proof.  This application shell owns
# only Win32 lifetime/presentation and consumes the same Core chart geometry
# through the host-neutral rendering contract.
add_executable(BasicSStandalone WIN32
    src/Standalone/MindMapWindow.cpp
    src/Standalone/BasicSMain.cpp
    src/Standalone/StandaloneChartGallery.cpp
    src/Standalone/StandaloneInferenceDialog.cpp
    src/Standalone/StandaloneDatasetManagerDialog.cpp
      src/Standalone/StandaloneDatasetTableEditorDialog.cpp
      src/Standalone/DataWorkspace.cpp
    src/Standalone/StandalonePresentationDialog.cpp
    src/Standalone/StandaloneParametricControls.cpp
    src/Standalone/StandaloneImportDialog.cpp
    src/Standalone/StandaloneDatasetChartDialog.cpp
    src/Standalone/StandaloneDataPipelineDialog.cpp
    src/Standalone/StandaloneDataOperationsDialog.cpp
    src/Standalone/StandaloneTransformationDialog.cpp
    src/Standalone/StandaloneStyleDialog.cpp
    src/DataImportWorkflow.cpp
    src/Standalone/StandaloneRenderBackend.cpp
    src/Standalone/StandaloneSvgRenderBackend.cpp
    src/Standalone/WorkflowFrameRenderer.cpp
    src/UIPlugin/WorkflowWindow.cpp
    src/UIPlugin/WorkflowDatasetAnalysisDialog.cpp
    src/UIPlugin/WorkflowProjectionPageWindow.cpp
    src/UIPlugin/CompositeEditorWindow.cpp
    src/UIPlugin/MatrixEditorWindow.cpp
    src/UIPlugin/MatrixEditorModel.cpp
    src/UIPlugin/PR61HotfixDiagnostics.cpp
    src/AnalysisAnimation.cpp
    src/MatrixImport.cpp
    src/MatrixShapeSuggestion.cpp
    src/Workflow/GeneratedVisual.cpp
    src/Workflow/GeneratedVisualResolver.cpp
    src/Workflow/PreviewRuntime.cpp
    src/Workflow/WorkflowProjectionPageModel.cpp
    src/Workflow/WorkflowImportAdapter.cpp
    src/Workflow/WorkflowPresentationHistory.cpp
    src/Workflow/WorkflowWorkspaceTabs.cpp
    src/Workflow/WorkflowCanvasExport.cpp
    src/Workflow/WorkflowCanvasExportSystem.cpp
    src/Workflow/WorkflowCanvasScene.cpp
    src/FunctionEditorLayout.cpp
    src/UIPlugin/FunctionEditorWindow.cpp)
set_source_files_properties(src/Standalone/StandaloneDataOperationsDialog.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/Standalone/StandaloneTransformationDialog.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/Standalone/StandaloneDataPipelineDialog.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(
      src/Standalone/BasicSMain.cpp
    src/Standalone/StandaloneChartGallery.cpp
    src/Standalone/StandaloneImportDialog.cpp
      src/Standalone/StandaloneInferenceDialog.cpp
    src/Standalone/StandalonePresentationDialog.cpp
    src/Standalone/StandaloneStyleDialog.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")
target_include_directories(BasicSStandalone PRIVATE include)
target_link_libraries(BasicSStandalone PRIVATE
    BasicSCore
    BasicSLocalization
    comctl32
    user32
    gdi32
    comdlg32
    shell32
    msimg32
    windowscodecs
    uxtheme
    dwmapi
    ole32
    uuid)
set_target_properties(BasicSStandalone PROPERTIES OUTPUT_NAME "BasicS")
if(BASIC_S_ENABLE_PR98_T2_DIAGNOSTICS)
    target_compile_definitions(BasicSStandalone PRIVATE
        BASIC_S_PR98_T2_DIAGNOSTICS=1)
endif()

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
    src/MathematicalRelation.cpp
    src/MathematicalRelationAnalysis.cpp
    src/MathematicalRelationSampling.cpp
    src/TypedDataset.cpp
    src/DatasetChartAdapter.cpp
    src/MathematicalParameterTrack.cpp
    src/IntegralDecomposition.cpp
    src/RelationDatasetSampling.cpp
    src/RelationSystem.cpp
    src/MathPresentationFixed.cpp
    src/MathematicalAnimation.cpp
    src/MatrixCalculationSequence.cpp
    src/MathematicalAnimationRenderer.cpp
    src/MathematicalAnimationFormalRenderer.cpp
    src/FunctionAnalysis.cpp
    src/FunctionSampling.cpp
    src/FunctionRuntime.cpp
    src/FunctionViewport.cpp
    src/CartesianNumericMapper.cpp
    src/ImagePlacement.cpp
    src/ImageResource.cpp
    src/FunctionEditorCore.cpp
    src/PiecewiseFunction.cpp
    src/FunctionAsymptoteGeometry.cpp
    src/FunctionAnimationGeometry.cpp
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
    src/Workflow/MatrixWorkflowNode.cpp
    src/Workflow/MatrixSourceWorkflowNode.cpp
    src/Workflow/DataWorkflowNode.cpp
    src/Workflow/DatasetAnalysisWorkflowNode.cpp
    src/Workflow/HeatmapWorkflowNode.cpp
    src/Workflow/RelationSamplingWorkflowNode.cpp
    src/Workflow/UniversalVisualTransition.cpp
    src/Workflow/CrossVisualTransitionRuntime.cpp
    src/Workflow/TransitionMotionGrammar.cpp
    src/Workflow/TransitionPresentation.cpp
    src/Workflow/LiquidTransitionAppearance.cpp
    src/Workflow/TemporalVisualSequence.cpp
    src/Workflow/StableFunctionSampling.cpp
    src/Workflow/FunctionTransitionGeometry.cpp
    src/Workflow/GeneratedVisualFormalTransport.cpp
    src/Workflow/GeneratedVisualFormalRenderer.cpp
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
    BasicSCore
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
    src/UIPlugin/WorkflowDatasetAnalysisDialog.cpp
    src/UIPlugin/WorkflowProjectionPageWindow.cpp
    src/UIPlugin/CompositeEditorWindow.cpp
    src/UIPlugin/FunctionEditorWindow.cpp
    src/UIPlugin/MatrixEditorWindow.cpp
    src/UIPlugin/MatrixEditorModel.cpp
    src/DataImportWorkflow.cpp
    src/DataImportModel.cpp
    src/DataImportCommit.cpp
    src/DelimitedTextParser.cpp
    src/XYDataModel.cpp
    src/DataTransform.cpp
    src/CurveLayer.cpp
    src/FunctionExpression.cpp
    src/MathematicalRelation.cpp
    src/MathematicalRelationSampling.cpp
    src/MathematicalRelationAnalysis.cpp
    src/TypedDataset.cpp
    src/DatasetChartAdapter.cpp
    src/MathematicalParameterTrack.cpp
    src/IntegralDecomposition.cpp
    src/RelationDatasetSampling.cpp
    src/RelationSystem.cpp
    src/MathPresentationFixed.cpp
    src/MathematicalAnimation.cpp
    src/MatrixCalculationSequence.cpp
    src/MathematicalAnimationRenderer.cpp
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
    src/FunctionAnimationGeometry.cpp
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
    src/Workflow/TransitionMotionGrammar.cpp
    src/Workflow/TransitionPresentation.cpp
    src/Workflow/LiquidTransitionAppearance.cpp
    src/Workflow/TemporalVisualSequence.cpp
    src/Workflow/StableFunctionSampling.cpp
    src/Workflow/FunctionTransitionGeometry.cpp
    src/Workflow/GeneratedVisualFormalTransport.cpp
    src/Workflow/PreviewRuntime.cpp
    src/Workflow/WorkflowProjectionPageModel.cpp
    src/Workflow/WorkflowImportAdapter.cpp
    src/Workflow/WorkflowInstanceState.cpp
    src/Workflow/WorkflowPresentationHistory.cpp
    src/Workflow/WorkflowWorkspaceTabs.cpp
    src/Workflow/WorkflowCanvasExport.cpp
    src/Workflow/WorkflowCanvasExportSystem.cpp
    src/Workflow/WorkflowCanvasScene.cpp
    src/Workflow/MatrixWorkflowNode.cpp
    src/Workflow/MatrixSourceWorkflowNode.cpp
    src/Workflow/DataWorkflowNode.cpp
    src/Workflow/DatasetAnalysisWorkflowNode.cpp
    src/Workflow/RelationSamplingWorkflowNode.cpp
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
    BasicSCore
    BasicSLocalization
    comctl32
    comdlg32
    shell32
    ole32
    windowscodecs
    msimg32
    uxtheme
)

set_source_files_properties(src/UIPlugin/WorkflowProjectionPageWindow.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/UIPlugin/FunctionEditorWindow.cpp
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
    add_executable(MindMapDocumentTests tests/MindMapDocumentTests.cpp)
    target_link_libraries(MindMapDocumentTests PRIVATE BasicSCore)
    target_include_directories(MindMapDocumentTests PRIVATE include)
    add_test(NAME MindMapDocumentTests COMMAND MindMapDocumentTests)

    add_executable(MindMapWindowRuntimeTests
        tests/MindMapWindowRuntimeTests.cpp
        src/Standalone/MindMapWindow.cpp)
    target_include_directories(MindMapWindowRuntimeTests PRIVATE include)
    target_compile_definitions(MindMapWindowRuntimeTests PRIVATE
        UNICODE _UNICODE BASICS_MINDMAP_RUNTIME_TESTING)
    target_link_libraries(MindMapWindowRuntimeTests PRIVATE
        BasicSCore BasicSLocalization comctl32 user32 gdi32 comdlg32 shell32
        msimg32 windowscodecs ole32 uxtheme dwmapi)
    add_test(NAME MindMapWindowRuntimeTests COMMAND MindMapWindowRuntimeTests)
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
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/ResolvedChartPresentation.cpp
        src/DatasetStatistics.cpp
        src/ResolvedAnalysisData.cpp
        src/DataViewPresentation.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/DatasetAnalysisWorkflowNode.cpp
        src/DataTransformationPipeline.cpp
        src/DatasetRelationalTransform.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/Workflow/RelationSamplingWorkflowNode.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationAnalysis.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp
        src/RelationDatasetSampling.cpp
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
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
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
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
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
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/ResolvedChartPresentation.cpp
        src/DatasetStatistics.cpp
        src/ResolvedAnalysisData.cpp
        src/DataViewPresentation.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/DatasetAnalysisWorkflowNode.cpp
        src/DataTransformationPipeline.cpp
        src/DatasetRelationalTransform.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/Workflow/RelationSamplingWorkflowNode.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationAnalysis.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp
        src/RelationDatasetSampling.cpp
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
        src/Workflow/PreviewRuntime.cpp
        src/Workflow/WorkflowProjectionPageModel.cpp
        src/Workflow/WorkflowPresentationHistory.cpp
        src/Workflow/WorkflowWorkspaceTabs.cpp
        src/Workflow/WorkflowCanvasExport.cpp
        src/Workflow/WorkflowCanvasExportSystem.cpp
        src/Workflow/WorkflowCanvasScene.cpp
        src/UIPlugin/Localization.cpp
    )
    target_include_directories(WorkflowCanvasModelTests PRIVATE include)
    target_link_libraries(WorkflowCanvasModelTests PRIVATE
        BasicSCore windowscodecs ole32 gdi32 user32 msimg32)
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
        src/MathPresentationFixed.cpp
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/TransitionMotionGrammar.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/ResolvedChartPresentation.cpp
        src/DatasetStatistics.cpp
        src/ResolvedAnalysisData.cpp
        src/DataViewPresentation.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/DatasetAnalysisWorkflowNode.cpp
        src/DataTransformationPipeline.cpp
        src/DatasetRelationalTransform.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/Workflow/RelationSamplingWorkflowNode.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationAnalysis.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp
        src/RelationDatasetSampling.cpp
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
        src/Workflow/TransitionMotionGrammar.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/LiquidTransitionAppearance.cpp
    )
    target_include_directories(CrossVisualTransitionRuntimeTests PRIVATE include)
    add_test(NAME CrossVisualTransitionRuntimeTests
        COMMAND CrossVisualTransitionRuntimeTests)

    add_executable(TransitionMotionGrammarTests
        tests/TransitionMotionGrammarTests.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/CrossVisualTransitionRuntime.cpp
        src/Workflow/TransitionMotionGrammar.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/LiquidTransitionAppearance.cpp)
    target_include_directories(TransitionMotionGrammarTests PRIVATE include)
    add_test(NAME TransitionMotionGrammarTests
        COMMAND TransitionMotionGrammarTests)

    add_executable(GeneratedVisualFormalTransportTests
        tests/GeneratedVisualFormalTransportTests.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/CrossVisualTransitionRuntime.cpp
        src/Workflow/TransitionMotionGrammar.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/LiquidTransitionAppearance.cpp
        src/Workflow/GeneratedVisualFormalTransport.cpp)
    target_include_directories(GeneratedVisualFormalTransportTests PRIVATE include)
    add_test(NAME GeneratedVisualFormalTransportTests
        COMMAND GeneratedVisualFormalTransportTests)

    add_executable(TemporalVisualSequenceTests
        tests/TemporalVisualSequenceTests.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
        src/MatrixOperation.cpp
        src/Workflow/UniversalVisualTransition.cpp
        src/Workflow/TransitionMotionGrammar.cpp
        src/Workflow/TransitionPresentation.cpp
        src/Workflow/TemporalVisualSequence.cpp)
    target_include_directories(TemporalVisualSequenceTests PRIVATE include)
    add_test(NAME TemporalVisualSequenceTests COMMAND TemporalVisualSequenceTests)

    add_executable(StableFunctionSamplingTests
        tests/StableFunctionSamplingTests.cpp
        src/Workflow/StableFunctionSampling.cpp)
    target_include_directories(StableFunctionSamplingTests PRIVATE include)
    add_test(NAME StableFunctionSamplingTests COMMAND StableFunctionSamplingTests)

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
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/Workflow/WorkflowCanvasModel.cpp
        src/ResolvedChartPresentation.cpp
        src/DatasetStatistics.cpp
        src/ResolvedAnalysisData.cpp
        src/DataViewPresentation.cpp
        src/Workflow/MatrixWorkflowNode.cpp
        src/Workflow/MatrixSourceWorkflowNode.cpp
        src/Workflow/DataWorkflowNode.cpp
        src/Workflow/DatasetAnalysisWorkflowNode.cpp
        src/DataTransformationPipeline.cpp
        src/DatasetRelationalTransform.cpp
        src/Workflow/HeatmapWorkflowNode.cpp
        src/Workflow/RelationSamplingWorkflowNode.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationAnalysis.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp
        src/RelationDatasetSampling.cpp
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
        src/ResolvedChartPresentation.cpp
        src/DatasetChartAdapter.cpp
        src/TypedDataset.cpp
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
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

    add_executable(RenderingBoundaryTests
        tests/RenderingBoundaryTests.cpp
        src/ChartRenderer.cpp)
    target_include_directories(RenderingBoundaryTests PRIVATE include)
    add_test(NAME RenderingBoundaryTests COMMAND RenderingBoundaryTests)

    add_executable(RgbaSurfaceTests tests/RgbaSurfaceTests.cpp)
    target_link_libraries(RgbaSurfaceTests PRIVATE BasicSCore)
    target_include_directories(RgbaSurfaceTests PRIVATE include)
    add_test(NAME RgbaSurfaceTests COMMAND RgbaSurfaceTests)

    add_executable(GeneratedVisualSurfaceRendererTests
        tests/GeneratedVisualSurfaceRendererTests.cpp)
    target_link_libraries(GeneratedVisualSurfaceRendererTests PRIVATE BasicSCore)
    target_include_directories(GeneratedVisualSurfaceRendererTests PRIVATE include)
    add_test(NAME GeneratedVisualSurfaceRendererTests
        COMMAND GeneratedVisualSurfaceRendererTests)

    add_executable(ResolvedVisualPresentationTests
        tests/ResolvedVisualPresentationTests.cpp)
    target_link_libraries(ResolvedVisualPresentationTests PRIVATE BasicSCore)
    target_include_directories(ResolvedVisualPresentationTests PRIVATE include)
    add_test(NAME ResolvedVisualPresentationTests
        COMMAND ResolvedVisualPresentationTests)

    add_executable(CoreAssemblyTests tests/CoreAssemblyTests.cpp)
    target_link_libraries(CoreAssemblyTests PRIVATE BasicSCore)
    target_include_directories(CoreAssemblyTests PRIVATE include)
    add_test(NAME CoreAssemblyTests COMMAND CoreAssemblyTests)

    string(JOIN "|" BASIC_S_CORE_SOURCE_MANIFEST ${BASIC_S_CORE_SOURCES})
    add_test(NAME BasicSCorePublicHeaderBoundary
        COMMAND ${CMAKE_COMMAND}
            -DROOT=${CMAKE_CURRENT_SOURCE_DIR}
            -DCORE_SOURCES=${BASIC_S_CORE_SOURCE_MANIFEST}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/VerifyBasicSCoreBoundary.cmake)

    add_executable(StandaloneRenderBackendTests
        tests/StandaloneRenderBackendTests.cpp
        src/Standalone/StandaloneRenderBackend.cpp)
    target_include_directories(StandaloneRenderBackendTests PRIVATE include)
    target_link_libraries(StandaloneRenderBackendTests PRIVATE
        BasicSCore gdi32 ole32 uuid)
    add_test(NAME StandaloneRenderBackendTests
        COMMAND StandaloneRenderBackendTests)

    add_executable(StandaloneSvgRenderBackendTests
        tests/StandaloneSvgRenderBackendTests.cpp
        src/Standalone/StandaloneSvgRenderBackend.cpp)
    target_include_directories(StandaloneSvgRenderBackendTests PRIVATE include)
    target_link_libraries(StandaloneSvgRenderBackendTests PRIVATE
        BasicSCore gdi32 ole32 uuid)
    add_test(NAME StandaloneSvgRenderBackendTests
        COMMAND StandaloneSvgRenderBackendTests)

    add_executable(WorkflowFrameRendererTests
        tests/WorkflowFrameRendererTests.cpp
        src/Standalone/StandaloneRenderBackend.cpp
        src/Standalone/WorkflowFrameRenderer.cpp)
    target_include_directories(WorkflowFrameRendererTests PRIVATE include)
    target_link_libraries(WorkflowFrameRendererTests PRIVATE
        BasicSCore gdi32 ole32 uuid)
    add_test(NAME WorkflowFrameRendererTests COMMAND WorkflowFrameRendererTests)

    add_test(NAME BasicSStandaloneBoundary
        COMMAND ${CMAKE_COMMAND}
            -DROOT=${CMAKE_CURRENT_SOURCE_DIR}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/VerifyStandaloneBoundary.cmake)

    add_executable(EditorStateChartBuilderTests
        tests/EditorStateChartBuilderTests.cpp)
    target_link_libraries(EditorStateChartBuilderTests PRIVATE BasicSCore)
    target_include_directories(EditorStateChartBuilderTests PRIVATE include)
    add_test(NAME EditorStateChartBuilderTests
        COMMAND EditorStateChartBuilderTests)

    add_executable(StandaloneWorkspaceUITests
        tests/StandaloneWorkspaceUITests.cpp)
    target_link_libraries(StandaloneWorkspaceUITests PRIVATE BasicSCore BasicSLocalization)
    target_link_libraries(StandaloneWorkspaceUITests PRIVATE user32 comctl32 uxtheme)
    target_include_directories(StandaloneWorkspaceUITests PRIVATE include)
    add_test(NAME StandaloneWorkspaceUITests COMMAND StandaloneWorkspaceUITests)

    add_executable(ApplicationServicesTests
        tests/ApplicationServicesTests.cpp)
    target_include_directories(ApplicationServicesTests PRIVATE include)
    target_link_libraries(ApplicationServicesTests PRIVATE BasicSCore)
    target_link_libraries(ApplicationServicesTests PRIVATE ole32 uuid)
    add_test(NAME ApplicationServicesTests COMMAND ApplicationServicesTests)

    add_executable(ProjectSerializerTests
        tests/ProjectSerializerTests.cpp)
    set_source_files_properties(tests/ProjectSerializerTests.cpp
        PROPERTIES COMPILE_OPTIONS "/utf-8")
    target_include_directories(ProjectSerializerTests PRIVATE include)
    target_link_libraries(ProjectSerializerTests PRIVATE BasicSCore ole32 uuid)
    add_test(NAME ProjectSerializerTests COMMAND ProjectSerializerTests)
    add_executable(DocumentLifecycleTests tests/DocumentLifecycleTests.cpp)
    target_include_directories(DocumentLifecycleTests PRIVATE include)
    target_link_libraries(DocumentLifecycleTests PRIVATE BasicSCore)
    add_test(NAME DocumentLifecycleTests COMMAND DocumentLifecycleTests)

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
        src/MathematicalRelation.cpp
        src/MathematicalRelationSampling.cpp
        src/RelationSystem.cpp
        src/FunctionSampling.cpp
        src/FunctionRuntime.cpp
        src/FunctionViewport.cpp
        src/CartesianNumericMapper.cpp
        src/FunctionEditorCore.cpp
        src/PiecewiseFunction.cpp
        src/FunctionAsymptoteGeometry.cpp
        src/FunctionAnimationGeometry.cpp
        src/Workflow/StableFunctionSampling.cpp
        src/Workflow/FunctionTransitionGeometry.cpp
        src/Workflow/UniversalVisualTransition.cpp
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
        src/MathematicalRelation.cpp
        src/PiecewiseFunction.cpp
        src/FunctionSampling.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/AnalysisAnimation.cpp
        src/FunctionTransition.cpp
    )
    target_include_directories(FunctionAnalysisTests PRIVATE include)
    target_compile_options(FunctionAnalysisTests PRIVATE /utf-8)
    add_test(NAME FunctionAnalysisTests COMMAND FunctionAnalysisTests)

    add_executable(FunctionEditorTests
        tests/FunctionEditorTests.cpp
        src/FunctionExpression.cpp
        src/MathematicalRelation.cpp
        src/FunctionSampling.cpp
        src/FunctionEditorCore.cpp
        src/FunctionEditorLayout.cpp
        src/PiecewiseFunction.cpp
    )
    target_include_directories(FunctionEditorTests PRIVATE include)
    target_compile_options(FunctionEditorTests PRIVATE /utf-8)
    add_test(NAME FunctionEditorTests COMMAND FunctionEditorTests)

    add_executable(MathematicalRelationTests
        tests/MathematicalRelationTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationSampling.cpp
        src/FunctionAnalysis.cpp
        src/MathematicalRelationAnalysis.cpp
        src/RelationSystem.cpp
        src/CurveLayer.cpp
        src/DataTransform.cpp
        src/XYDataModel.cpp
        src/Statistics.cpp
    )
    target_include_directories(MathematicalRelationTests PRIVATE include)
    target_compile_options(MathematicalRelationTests PRIVATE /utf-8)
    add_test(NAME MathematicalRelationTests COMMAND MathematicalRelationTests)

    add_executable(MathematicalDatasetTests
        tests/MathematicalDatasetTests.cpp
        src/FunctionExpression.cpp
        src/FunctionAnalysis.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationAnalysis.cpp
        src/XYDataModel.cpp
        src/MatrixData.cpp
        src/MatrixOperation.cpp
        src/Statistics.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp
        src/ResolvedChartPresentation.cpp
        src/DatasetStatistics.cpp
        src/ResolvedAnalysisData.cpp
        src/DataViewPresentation.cpp
        src/MathematicalParameterTrack.cpp
        src/IntegralDecomposition.cpp
        src/RelationDatasetSampling.cpp
        src/Workflow/WorkflowIdentity.cpp
        src/Workflow/WorkflowValue.cpp
        src/Workflow/WorkflowNode.cpp
        src/Workflow/WorkflowGraph.cpp
        src/Workflow/WorkflowRuntimeValue.cpp
        src/Workflow/WorkflowEvaluator.cpp
        src/Workflow/WorkflowExecutionPlan.cpp
        src/Workflow/WorkflowRuntime.cpp
        src/Workflow/WorkflowInstanceState.cpp
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/Workflow/RelationSamplingWorkflowNode.cpp)
    target_include_directories(MathematicalDatasetTests PRIVATE include)
    set_source_files_properties(tests/MathematicalDatasetTests.cpp
        PROPERTIES COMPILE_OPTIONS "/utf-8")
    add_test(NAME MathematicalDatasetTests COMMAND MathematicalDatasetTests)

    add_executable(TypedDatasetTests
        tests/TypedDatasetTests.cpp
        src/TypedDataset.cpp
        src/DatasetChartAdapter.cpp)
    target_include_directories(TypedDatasetTests PRIVATE include)
    add_test(NAME TypedDatasetTests COMMAND TypedDatasetTests)

    add_executable(DatasetStatisticsTests
        tests/DatasetStatisticsTests.cpp)
    target_link_libraries(DatasetStatisticsTests PRIVATE BasicSCore)
    target_include_directories(DatasetStatisticsTests PRIVATE include)
    add_test(NAME DatasetStatisticsTests COMMAND DatasetStatisticsTests)
    add_executable(StatisticalEngineTests tests/StatisticalEngineTests.cpp)
    add_executable(ProbabilityModelTests tests/ProbabilityModelTests.cpp)
    target_link_libraries(ProbabilityModelTests PRIVATE BasicSCore)
    target_include_directories(ProbabilityModelTests PRIVATE include)
    add_test(NAME ProbabilityModelTests COMMAND ProbabilityModelTests)
    target_link_libraries(StatisticalEngineTests PRIVATE BasicSCore)
    target_include_directories(StatisticalEngineTests PRIVATE include)
    add_test(NAME StatisticalEngineTests COMMAND StatisticalEngineTests)

    add_executable(DataTaskExecutorTests tests/DataTaskExecutorTests.cpp)
    target_include_directories(DataTaskExecutorTests PRIVATE include)
    add_test(NAME DataTaskExecutorTests COMMAND DataTaskExecutorTests)

    add_executable(DataTransformationPipelineTests
        tests/DataTransformationPipelineTests.cpp)
    target_link_libraries(DataTransformationPipelineTests PRIVATE BasicSCore)
    target_include_directories(DataTransformationPipelineTests PRIVATE include)
    add_test(NAME DataTransformationPipelineTests
        COMMAND DataTransformationPipelineTests)

    add_executable(DatasetRelationalTransformTests
        tests/DatasetRelationalTransformTests.cpp)
    target_link_libraries(DatasetRelationalTransformTests PRIVATE BasicSCore)
    target_include_directories(DatasetRelationalTransformTests PRIVATE include)
    add_test(NAME DatasetRelationalTransformTests
        COMMAND DatasetRelationalTransformTests)

    add_executable(TransformationDialogLayoutTests
        tests/TransformationDialogLayoutTests.cpp)
    target_include_directories(TransformationDialogLayoutTests PRIVATE include)
    add_test(NAME TransformationDialogLayoutTests
        COMMAND TransformationDialogLayoutTests)

    add_executable(StatisticalInferenceTests
        tests/StatisticalInferenceTests.cpp)
    target_link_libraries(StatisticalInferenceTests PRIVATE BasicSCore)
    target_include_directories(StatisticalInferenceTests PRIVATE include)
    add_test(NAME StatisticalInferenceTests COMMAND StatisticalInferenceTests)

    add_executable(StatisticalAnalysisTests
        tests/StatisticalAnalysisTests.cpp)
    target_link_libraries(StatisticalAnalysisTests PRIVATE BasicSCore)
    target_include_directories(StatisticalAnalysisTests PRIVATE include)
    add_test(NAME StatisticalAnalysisTests COMMAND StatisticalAnalysisTests)

    add_executable(DatasetRegistryTests tests/DatasetRegistryTests.cpp)
    target_link_libraries(DatasetRegistryTests PRIVATE BasicSCore)
    target_include_directories(DatasetRegistryTests PRIVATE include)
    add_test(NAME DatasetRegistryTests COMMAND DatasetRegistryTests)
    add_executable(PhaseGPublicDataTests tests/PhaseGPublicDataTests.cpp)
    add_executable(DatasetTextCleanupTests tests/DatasetTextCleanupTests.cpp)
    target_link_libraries(DatasetTextCleanupTests PRIVATE BasicSCore)
    target_include_directories(DatasetTextCleanupTests PRIVATE include)
    add_test(NAME DatasetTextCleanupTests COMMAND DatasetTextCleanupTests)
    add_executable(PhaseGHistoryBenchmark EXCLUDE_FROM_ALL
        docs/research/benchmarks/phase_g/history_evidence.cpp)
    target_link_libraries(PhaseGHistoryBenchmark PRIVATE BasicSCore psapi)
    target_include_directories(PhaseGHistoryBenchmark PRIVATE include)
    add_executable(PhaseGImportBenchmark EXCLUDE_FROM_ALL docs/research/benchmarks/phase_g/import_evidence.cpp)
    target_link_libraries(PhaseGImportBenchmark PRIVATE BasicSCore psapi)
    target_include_directories(PhaseGImportBenchmark PRIVATE include)
    add_executable(PhaseGCrossWorkspaceEvidence EXCLUDE_FROM_ALL docs/research/benchmarks/phase_g/cross_workspace_evidence.cpp)
    target_link_libraries(PhaseGCrossWorkspaceEvidence PRIVATE BasicSCore)
    target_include_directories(PhaseGCrossWorkspaceEvidence PRIVATE include)
    target_link_libraries(PhaseGPublicDataTests PRIVATE BasicSCore)
    target_include_directories(PhaseGPublicDataTests PRIVATE include)
    add_test(NAME PhaseGPublicDataTests COMMAND PhaseGPublicDataTests
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/research/benchmarks/public_data")

    add_executable(DatasetManagerPresentationTests
        tests/DatasetManagerPresentationTests.cpp)
    target_link_libraries(DatasetManagerPresentationTests PRIVATE BasicSCore)
    target_include_directories(DatasetManagerPresentationTests PRIVATE include)
    add_test(NAME DatasetManagerPresentationTests
        COMMAND DatasetManagerPresentationTests)

    add_executable(ExploratoryStatisticsTests
        tests/ExploratoryStatisticsTests.cpp)
    target_link_libraries(ExploratoryStatisticsTests PRIVATE BasicSCore)
    target_include_directories(ExploratoryStatisticsTests PRIVATE include)
    add_test(NAME ExploratoryStatisticsTests COMMAND ExploratoryStatisticsTests)

    add_executable(DashboardFoundationTests tests/DashboardFoundationTests.cpp)
    target_link_libraries(DashboardFoundationTests PRIVATE BasicSCore)
    target_include_directories(DashboardFoundationTests PRIVATE include)
    target_compile_options(DashboardFoundationTests PRIVATE /utf-8)
    add_test(NAME DashboardFoundationTests COMMAND DashboardFoundationTests)

    add_executable(AnimationRefinementTests tests/AnimationRefinementTests.cpp)
    target_sources(AnimationRefinementTests PRIVATE
        src/Standalone/StandaloneParametricControls.cpp)
    target_link_libraries(AnimationRefinementTests PRIVATE BasicSCore windowscodecs comctl32)
    target_include_directories(AnimationRefinementTests PRIVATE include)
    add_test(NAME AnimationRefinementTests COMMAND AnimationRefinementTests)

    add_executable(AnalysisVisualizationIntegrationTests
        tests/AnalysisVisualizationIntegrationTests.cpp)
    target_link_libraries(AnalysisVisualizationIntegrationTests PRIVATE BasicSCore)
    target_include_directories(AnalysisVisualizationIntegrationTests PRIVATE include)
    add_test(NAME AnalysisVisualizationIntegrationTests
        COMMAND AnalysisVisualizationIntegrationTests)

    add_executable(DatasetWorkflowResourceTests
        tests/DatasetWorkflowResourceTests.cpp
        src/Workflow/WorkflowPresentationHistory.cpp)
    target_link_libraries(DatasetWorkflowResourceTests PRIVATE BasicSCore)
    target_include_directories(DatasetWorkflowResourceTests PRIVATE include)
    add_test(NAME DatasetWorkflowResourceTests COMMAND DatasetWorkflowResourceTests)

    add_executable(DatasetChartRecommendationTests
        tests/DatasetChartRecommendationTests.cpp)
    target_link_libraries(DatasetChartRecommendationTests PRIVATE BasicSCore)
    target_include_directories(DatasetChartRecommendationTests PRIVATE include)
    add_test(NAME DatasetChartRecommendationTests
        COMMAND DatasetChartRecommendationTests)

    add_executable(ChartGalleryTests tests/ChartGalleryTests.cpp)
    target_link_libraries(ChartGalleryTests PRIVATE BasicSCore)
    target_include_directories(ChartGalleryTests PRIVATE include)
    add_test(NAME ChartGalleryTests COMMAND ChartGalleryTests)

    add_executable(MultiDatasetChartPresentationTests
        tests/MultiDatasetChartPresentationTests.cpp)
    target_link_libraries(MultiDatasetChartPresentationTests PRIVATE BasicSCore)
    target_include_directories(MultiDatasetChartPresentationTests PRIVATE include)
    add_test(NAME MultiDatasetChartPresentationTests
        COMMAND MultiDatasetChartPresentationTests)

    add_executable(ApplicationPreferencesTests
        tests/ApplicationPreferencesTests.cpp)
    target_link_libraries(ApplicationPreferencesTests PRIVATE BasicSCore)
    target_include_directories(ApplicationPreferencesTests PRIVATE include)
    add_test(NAME ApplicationPreferencesTests COMMAND ApplicationPreferencesTests)

    add_executable(ResolvedChartPresentationTests
        tests/ResolvedChartPresentationTests.cpp)
    target_link_libraries(ResolvedChartPresentationTests PRIVATE BasicSCore)
    target_include_directories(ResolvedChartPresentationTests PRIVATE include)
    add_test(NAME ResolvedChartPresentationTests
        COMMAND ResolvedChartPresentationTests)

    add_executable(DatasetPipelineWorkspaceTests
        tests/DatasetPipelineWorkspaceTests.cpp)
    target_link_libraries(DatasetPipelineWorkspaceTests PRIVATE BasicSCore)
    target_include_directories(DatasetPipelineWorkspaceTests PRIVATE include)
    add_test(NAME DatasetPipelineWorkspaceTests
        COMMAND DatasetPipelineWorkspaceTests)
    add_executable(DataViewPresentationTests
        tests/DataViewPresentationTests.cpp)
    target_link_libraries(DataViewPresentationTests PRIVATE BasicSCore)
    target_include_directories(DataViewPresentationTests PRIVATE include)
    add_test(NAME DataViewPresentationTests COMMAND DataViewPresentationTests)
    add_executable(DataViewTransitionTests
        tests/DataViewTransitionTests.cpp)
    target_link_libraries(DataViewTransitionTests PRIVATE BasicSCore)
    target_include_directories(DataViewTransitionTests PRIVATE include)
    add_test(NAME DataViewTransitionTests COMMAND DataViewTransitionTests)

    add_executable(RelationSystemTests
        tests/RelationSystemTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/MathematicalRelationSampling.cpp
        src/RelationSystem.cpp
    )
    target_include_directories(RelationSystemTests PRIVATE include)
    target_compile_options(RelationSystemTests PRIVATE /utf-8)
    add_test(NAME RelationSystemTests COMMAND RelationSystemTests)

    add_executable(MathPresentationTests
        tests/MathPresentationTests.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/PiecewiseFunction.cpp
        src/MathematicalRelation.cpp
        src/RelationSystem.cpp
        src/MathPresentationFixed.cpp
    )
    target_include_directories(MathPresentationTests PRIVATE include)
    target_compile_options(MathPresentationTests PRIVATE /utf-8)
    add_test(NAME MathPresentationTests COMMAND MathPresentationTests)

    add_executable(MathematicalAnimationTests
        tests/MathematicalAnimationTests.cpp
        src/MathematicalAnimation.cpp
        src/MatrixCalculationSequence.cpp
        src/MathematicalAnimationRenderer.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/MatrixData.cpp)
    target_include_directories(MathematicalAnimationTests PRIVATE include)
    target_compile_options(MathematicalAnimationTests PRIVATE /utf-8)
    add_test(NAME MathematicalAnimationTests COMMAND MathematicalAnimationTests)

    add_executable(MatrixCalculationSequenceTests
        tests/MatrixCalculationSequenceTests.cpp
        src/MatrixCalculationSequence.cpp
        src/MathematicalAnimation.cpp
        src/FunctionExpression.cpp
        src/FunctionSampling.cpp
        src/MatrixData.cpp)
    target_include_directories(MatrixCalculationSequenceTests PRIVATE include)
    target_compile_options(MatrixCalculationSequenceTests PRIVATE /utf-8)
    add_test(NAME MatrixCalculationSequenceTests
        COMMAND MatrixCalculationSequenceTests)

    # Legacy test executables use assert for execution as well as validation.
    # Keep those checks active in optimized regression builds; production
    # targets retain their normal NDEBUG/optimization settings.
    get_property(basic_s_validation_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(basic_s_validation_target IN LISTS basic_s_validation_targets)
        if(basic_s_validation_target MATCHES "Tests$")
            if(MSVC)
                target_compile_options(${basic_s_validation_target} PRIVATE "$<$<NOT:$<CONFIG:Debug>>:/UNDEBUG>")
            else()
                target_compile_options(${basic_s_validation_target} PRIVATE "$<$<NOT:$<CONFIG:Debug>>:-UNDEBUG>")
            endif()
        endif()
    endforeach()
endif()

if(BASIC_S_NATIVE_PROBE)
    set_target_properties(BasicSStandalone PROPERTIES OUTPUT_NAME "BasicSNativeProbe")
    set_property(SOURCE src/Standalone/BasicSMain.cpp src/Standalone/StandaloneImportDialog.cpp APPEND PROPERTY COMPILE_DEFINITIONS BASIC_S_NATIVE_PROBE)
endif()
