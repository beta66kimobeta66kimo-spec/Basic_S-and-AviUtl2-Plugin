cmake_minimum_required(VERSION 3.20)

project(DataVisualization)

set(CMAKE_CXX_STANDARD 20)

option(BASIC_S_ENABLE_PR98_T2_DIAGNOSTICS
    "Enable aggregate hosted Transition preview performance diagnostics" OFF)

# PR #48 bounded Composite transport has one emergency registration-off mode.
set(BASIC_S_COMPOSITE_TRANSPORT_STAGE "0" CACHE STRING
    "PR #48 Composite transport stage (0=bounded production, -1=registration off)")

# Compile host-independent sources once per configuration in BasicSCore.
# The desktop and both plugins link it and list only their non-Core sources.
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
    src/Workflow/PreviewRuntime.cpp
    src/Workflow/WorkflowProjectionPageModel.cpp
    src/Workflow/WorkflowImportAdapter.cpp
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
    src/MathematicalAnimationFormalRenderer.cpp
    src/Workflow/GeneratedVisualFormalTransport.cpp
    src/Workflow/GeneratedVisualFormalRenderer.cpp
    src/AviUtlRenderBackend.cpp
    src/TextRenderer.cpp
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
    src/MatrixCalculationSequence.cpp PROPERTIES COMPILE_OPTIONS "/utf-8")
set_source_files_properties(src/FunctionEditorCore.cpp src/PiecewiseFunction.cpp
    PROPERTIES COMPILE_OPTIONS "/utf-8")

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
    src/DataImportCommit.cpp
    src/AnalysisAnimation.cpp
    src/FunctionTransition.cpp
    src/FunctionEditorLayout.cpp
    src/Animation/AnimationUIPresentation.cpp
    src/Workflow/GeneratedVisualFormalTransport.cpp
    src/Workflow/PreviewRuntime.cpp
    src/Workflow/WorkflowProjectionPageModel.cpp
    src/Workflow/WorkflowImportAdapter.cpp
    src/Workflow/WorkflowWorkspaceTabs.cpp
    src/Workflow/WorkflowCanvasExport.cpp
    src/Workflow/WorkflowCanvasExportSystem.cpp
    src/Workflow/WorkflowCanvasScene.cpp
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
    # Tests use the same Core objects as the applications. NO_CORE keeps
    # header-only and isolated tests independent of the full library.
    function(add_basic_test name)
        cmake_parse_arguments(TEST "NO_CORE" "" "SOURCES;LIBRARIES;ARGS" ${ARGN})
        if(TEST_UNPARSED_ARGUMENTS OR TEST_KEYWORDS_MISSING_VALUES)
            message(FATAL_ERROR "Invalid arguments for ${name}: ${ARGN}")
        endif()

        add_executable(${name} tests/${name}.cpp ${TEST_SOURCES})
        if(TEST_NO_CORE)
            target_include_directories(${name} PRIVATE include)
        else()
            target_link_libraries(${name} PRIVATE BasicSCore)
        endif()
        if(TEST_LIBRARIES)
            target_link_libraries(${name} PRIVATE ${TEST_LIBRARIES})
        endif()

        # Legacy tests use assert for both execution and validation.
        # Keep assertions active on test targets only, including Release.
        if(MSVC)
            target_compile_options(${name} PRIVATE "$<$<NOT:$<CONFIG:Debug>>:/UNDEBUG>")
        else()
            target_compile_options(${name} PRIVATE "$<$<NOT:$<CONFIG:Debug>>:-UNDEBUG>")
        endif()
        add_test(NAME ${name} COMMAND ${name} ${TEST_ARGS})
    endfunction()

    add_basic_test(MindMapDocumentTests)
    add_basic_test(MindMapWindowRuntimeTests
        SOURCES src/Standalone/MindMapWindow.cpp
        LIBRARIES BasicSLocalization comctl32 user32 gdi32 comdlg32 shell32
            msimg32 windowscodecs ole32 uxtheme dwmapi)
    target_compile_definitions(MindMapWindowRuntimeTests PRIVATE
        UNICODE _UNICODE BASICS_MINDMAP_RUNTIME_TESTING)

    add_basic_test(MatrixIOIntegrationTests
        SOURCES src/MatrixImport.cpp src/MatrixShapeSuggestion.cpp)
    add_basic_test(MatrixWorkflowTests)
    add_basic_test(MatrixEditorTests
        SOURCES src/UIPlugin/MatrixEditorModel.cpp)
    add_basic_test(MatrixWorkflowIntegrationTests)
    add_basic_test(MatrixOperationTests)

    add_basic_test(WorkflowCoreTests)
    add_basic_test(WorkflowExecutionTests)
    add_basic_test(WorkflowEditorContextTests)
    add_basic_test(WorkflowCanvasModelTests
        SOURCES
            src/Workflow/PreviewRuntime.cpp
            src/Workflow/WorkflowProjectionPageModel.cpp
            src/Workflow/WorkflowWorkspaceTabs.cpp
            src/Workflow/WorkflowCanvasExport.cpp
            src/Workflow/WorkflowCanvasExportSystem.cpp
            src/Workflow/WorkflowCanvasScene.cpp
        LIBRARIES BasicSLocalization windowscodecs ole32 gdi32 user32 msimg32)
    add_basic_test(WorkflowOutputTests)

    add_basic_test(UniversalVisualTransitionTests)
    add_basic_test(CrossVisualTransitionRuntimeTests)
    add_basic_test(TransitionMotionGrammarTests)
    add_basic_test(GeneratedVisualFormalTransportTests
        SOURCES src/Workflow/GeneratedVisualFormalTransport.cpp)
    add_basic_test(TemporalVisualSequenceTests)
    add_basic_test(StableFunctionSamplingTests)
    add_basic_test(CompositeWorkflowTests)
    add_basic_test(CompositeBoundedTransportTests NO_CORE)
    target_compile_definitions(CompositeBoundedTransportTests PRIVATE
        BASIC_S_COMPOSITE_TRANSPORT_STAGE=0)
    add_basic_test(CompositeFormalLayoutTests NO_CORE)
    add_basic_test(WorkflowInstanceStateTests
        SOURCES src/Workflow/WorkflowImportAdapter.cpp)

    add_basic_test(AnimationCapabilitiesTests
        SOURCES src/Animation/AnimationUIPresentation.cpp)
    add_basic_test(HeatmapCoreTests)
    add_basic_test(ImageResourceTests
        LIBRARIES windowscodecs ole32)
    add_basic_test(BarPresentationTests)

    add_basic_test(DataTransformTests)
    add_basic_test(MeanDifferenceAreaTests)
    add_basic_test(ResidualGeometryTests)
    add_basic_test(RegressionFitTests)
    add_basic_test(RegressionResidualBandTests)
    add_basic_test(RegressionPresentationTests)
    add_basic_test(StatisticalIntervalTests)
    add_basic_test(NormalDistributionTests)
    add_basic_test(KernelDensityEstimateTests)
    add_basic_test(DistributionCurveTests)
    add_basic_test(XYDataModelTests)

    add_basic_test(NumericAxisTests)
    add_basic_test(ExplicitXAxisTests)
    add_basic_test(NumericYAxisTests)
    target_compile_options(NumericYAxisTests PRIVATE /wd4819)
    add_basic_test(XDataStorageTests NO_CORE)

    add_basic_test(DelimitedTextParserTests)
    add_basic_test(DataImportModelTests)
    add_basic_test(DataImportWorkflowTests
        SOURCES src/DataImportWorkflow.cpp)
    add_basic_test(DataImportCommitTests
        SOURCES src/DataImportCommit.cpp)

    add_basic_test(TextRendererTests NO_CORE)
    add_basic_test(RenderingBoundaryTests)
    add_basic_test(RgbaSurfaceTests)
    add_basic_test(GeneratedVisualSurfaceRendererTests)
    add_basic_test(ResolvedVisualPresentationTests)
    add_basic_test(CoreAssemblyTests)

    add_basic_test(StandaloneRenderBackendTests
        SOURCES src/Standalone/StandaloneRenderBackend.cpp
        LIBRARIES gdi32 ole32 uuid)
    add_basic_test(StandaloneSvgRenderBackendTests
        SOURCES src/Standalone/StandaloneSvgRenderBackend.cpp
        LIBRARIES gdi32 ole32 uuid)
    add_basic_test(WorkflowFrameRendererTests
        SOURCES src/Standalone/StandaloneRenderBackend.cpp src/Standalone/WorkflowFrameRenderer.cpp
        LIBRARIES gdi32 ole32 uuid)
    add_basic_test(EditorStateChartBuilderTests)
    add_basic_test(StandaloneWorkspaceUITests
        LIBRARIES BasicSLocalization user32 comctl32 uxtheme)

    add_basic_test(ApplicationServicesTests
        LIBRARIES ole32 uuid)
    add_basic_test(ProjectSerializerTests
        LIBRARIES ole32 uuid)
    target_compile_options(ProjectSerializerTests PRIVATE /utf-8)
    add_basic_test(DocumentLifecycleTests)

    add_basic_test(AxisTextLayoutTests)
    add_basic_test(AxisPresentationStyleTests)
    add_basic_test(InspectorLayoutStateTests NO_CORE)
    add_basic_test(CurveLayerTests)
    add_basic_test(InspectorControlIdTests NO_CORE)
    add_basic_test(WorkflowLauncherUITests NO_CORE)

    add_basic_test(FunctionExpressionTests)
    target_compile_options(FunctionExpressionTests PRIVATE /utf-8)
    add_basic_test(FunctionSamplingTests)
    target_compile_options(FunctionSamplingTests PRIVATE /utf-8)
    add_basic_test(FunctionRuntimeTests)
    target_compile_options(FunctionRuntimeTests PRIVATE /utf-8)
    add_basic_test(FunctionAnalysisTests
        SOURCES src/AnalysisAnimation.cpp src/FunctionTransition.cpp)
    target_compile_options(FunctionAnalysisTests PRIVATE /utf-8)
    add_basic_test(FunctionEditorTests
        SOURCES src/FunctionEditorLayout.cpp)
    target_compile_options(FunctionEditorTests PRIVATE /utf-8)
    add_basic_test(MathematicalRelationTests)
    target_compile_options(MathematicalRelationTests PRIVATE /utf-8)
    add_basic_test(MathematicalDatasetTests)
    target_compile_options(MathematicalDatasetTests PRIVATE /utf-8)

    add_basic_test(TypedDatasetTests)
    add_basic_test(DatasetStatisticsTests)
    add_basic_test(ProbabilityModelTests)
    add_basic_test(StatisticalEngineTests)
    add_basic_test(DataTaskExecutorTests NO_CORE)
    add_basic_test(DataTransformationPipelineTests)
    add_basic_test(DatasetRelationalTransformTests)
    add_basic_test(TransformationDialogLayoutTests NO_CORE)
    add_basic_test(StatisticalInferenceTests)
    add_basic_test(StatisticalAnalysisTests)
    add_basic_test(DatasetRegistryTests)
    add_basic_test(DatasetTextCleanupTests)
    add_basic_test(PhaseGPublicDataTests
        ARGS "${CMAKE_CURRENT_SOURCE_DIR}/docs/research/benchmarks/public_data")

    add_basic_test(DatasetManagerPresentationTests)
    add_basic_test(ExploratoryStatisticsTests)
    add_basic_test(DashboardFoundationTests)
    target_compile_options(DashboardFoundationTests PRIVATE /utf-8)
    add_basic_test(AnimationRefinementTests
        SOURCES src/Standalone/StandaloneParametricControls.cpp
        LIBRARIES windowscodecs comctl32)
    add_basic_test(AnalysisVisualizationIntegrationTests)
    add_basic_test(DatasetWorkflowResourceTests)
    add_basic_test(DatasetChartRecommendationTests)
    add_basic_test(ChartGalleryTests)
    add_basic_test(MultiDatasetChartPresentationTests)
    add_basic_test(ApplicationPreferencesTests)
    add_basic_test(ResolvedChartPresentationTests)
    add_basic_test(DatasetPipelineWorkspaceTests)
    add_basic_test(DataViewPresentationTests)
    add_basic_test(DataViewTransitionTests)

    add_basic_test(RelationSystemTests)
    target_compile_options(RelationSystemTests PRIVATE /utf-8)
    add_basic_test(MathPresentationTests)
    target_compile_options(MathPresentationTests PRIVATE /utf-8)
    add_basic_test(MathematicalAnimationTests)
    target_compile_options(MathematicalAnimationTests PRIVATE /utf-8)
    add_basic_test(MatrixCalculationSequenceTests)
    target_compile_options(MatrixCalculationSequenceTests PRIVATE /utf-8)

    string(JOIN "|" BASIC_S_CORE_SOURCE_MANIFEST ${BASIC_S_CORE_SOURCES})
    add_test(NAME BasicSCorePublicHeaderBoundary
        COMMAND ${CMAKE_COMMAND}
            -DROOT=${CMAKE_CURRENT_SOURCE_DIR}
            -DCORE_SOURCES=${BASIC_S_CORE_SOURCE_MANIFEST}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/VerifyBasicSCoreBoundary.cmake)
    add_test(NAME BasicSStandaloneBoundary
        COMMAND ${CMAKE_COMMAND}
            -DROOT=${CMAKE_CURRENT_SOURCE_DIR}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/VerifyStandaloneBoundary.cmake)

    # Optional benchmarks are built only when requested.
    add_executable(PhaseGHistoryBenchmark EXCLUDE_FROM_ALL
        docs/research/benchmarks/phase_g/history_evidence.cpp)
    target_link_libraries(PhaseGHistoryBenchmark PRIVATE BasicSCore psapi)
    add_executable(PhaseGImportBenchmark EXCLUDE_FROM_ALL
        docs/research/benchmarks/phase_g/import_evidence.cpp)
    target_link_libraries(PhaseGImportBenchmark PRIVATE BasicSCore psapi)
    add_executable(PhaseGCrossWorkspaceEvidence EXCLUDE_FROM_ALL
        docs/research/benchmarks/phase_g/cross_workspace_evidence.cpp)
    target_link_libraries(PhaseGCrossWorkspaceEvidence PRIVATE BasicSCore)
endif()

if(BASIC_S_NATIVE_PROBE)
    set_target_properties(BasicSStandalone PROPERTIES OUTPUT_NAME "BasicSNativeProbe")
    set_property(SOURCE src/Standalone/BasicSMain.cpp src/Standalone/StandaloneImportDialog.cpp APPEND PROPERTY COMPILE_DEFINITIONS BASIC_S_NATIVE_PROBE)
endif()
