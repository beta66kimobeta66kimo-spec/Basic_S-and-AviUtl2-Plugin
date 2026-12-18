#include "Workflow/WorkflowProjectionPageModel.h"

#include "FunctionEditorCore.h"

#include <algorithm>
#include <cmath>

namespace Workflow
{
bool ProjectionSectionVisibility::IsCollapsed(int ordinal) const noexcept
{
    return std::binary_search(collapsed_.begin(), collapsed_.end(), ordinal);
}

bool ProjectionSectionVisibility::Toggle(int ordinal) noexcept
{
    const auto found = std::lower_bound(collapsed_.begin(), collapsed_.end(),
        ordinal);
    if (found != collapsed_.end() && *found == ordinal)
    {
        collapsed_.erase(found);
        return false;
    }
    collapsed_.insert(found, ordinal);
    return true;
}

void ProjectionSectionVisibility::SetCollapsed(int ordinal,
    bool collapsed) noexcept
{
    if (IsCollapsed(ordinal) != collapsed) (void)Toggle(ordinal);
}

std::optional<BarBaselinePreviewDraft> BuildBarBaselinePreviewDraft(
    int mode, double customValue) noexcept
{
    if (mode < 0 || mode > 3 || !std::isfinite(customValue))
        return std::nullopt;
    return BarBaselinePreviewDraft{mode, customValue};
}

std::vector<DatasetAdditionalValueChoice>
BuildDatasetAdditionalValueChoices(
    std::span<const DataModel::DatasetColumn> columns,
    const DataModel::DatasetChartMapping& mapping)
{
    std::vector<DatasetAdditionalValueChoice> result;
    result.reserve(columns.size());
    for (std::size_t index = 0; index < columns.size(); ++index)
    {
        const auto& column = columns[index];
        const bool selected = std::find(
            mapping.additionalValueColumnIds.begin(),
            mapping.additionalValueColumnIds.end(), column.id) !=
                mapping.additionalValueColumnIds.end();
        const bool axisOrPrimary = column.id == mapping.xColumnId ||
            column.id == mapping.categoryColumnId ||
            column.id == mapping.yColumnId;
        // Ordinary additional series are numeric measures. Never offer an
        // axis/category dimension or the primary value as a new selection.
        // A pre-existing invalid selection remains visible and selected so
        // validation can explain it and the user can explicitly remove it;
        // reopening the editor must not silently normalize canonical state.
        if ((!selected && axisOrPrimary) ||
            (!selected && column.valueType != DataModel::DatasetValueType::Numeric &&
                column.valueType != DataModel::DatasetValueType::Int64))
            continue;
        result.push_back({index, column.id,
            column.displayName.empty() ? column.id : column.displayName,
            selected});
    }
    // Preserve unavailable persisted selections as explicit repair choices.
    // Dropping them during a source rebuild would silently normalize the
    // canonical mapping and make the validation diagnostic disagree with the
    // visible editor state.
    for (const auto& selectedId : mapping.additionalValueColumnIds)
    {
        if (selectedId.empty() || std::any_of(result.begin(), result.end(),
                [&selectedId](const auto& choice)
                { return choice.columnId == selectedId; }))
            continue;
        result.push_back({columns.size(), selectedId,
            "Unavailable [" + selectedId + "]", true});
    }
    return result;
}

std::vector<std::string> ResolveDatasetAdditionalValueSelection(
    std::span<const DatasetAdditionalValueChoice> choices,
    std::span<const std::size_t> selectedChoiceIndices)
{
    std::vector<std::string> result;
    result.reserve(selectedChoiceIndices.size());
    for (const std::size_t index : selectedChoiceIndices)
    {
        if (index >= choices.size() || choices[index].columnId.empty()) continue;
        if (std::find(result.begin(), result.end(), choices[index].columnId) ==
            result.end())
            result.push_back(choices[index].columnId);
    }
    return result;
}

namespace
{
ProjectionPageStatus ConvertStatus(VisualProjectionResolutionStatus status) noexcept
{
    switch (status)
    {
    case VisualProjectionResolutionStatus::Resolved:
        return ProjectionPageStatus::Resolved;
    case VisualProjectionResolutionStatus::Missing:
        return ProjectionPageStatus::Missing;
    case VisualProjectionResolutionStatus::Ambiguous:
        return ProjectionPageStatus::Ambiguous;
    case VisualProjectionResolutionStatus::Cycle:
        return ProjectionPageStatus::Cycle;
    case VisualProjectionResolutionStatus::InvalidType:
    default:
        return ProjectionPageStatus::InvalidType;
    }
}

std::optional<NodeId> FindDataNode(const WorkflowInstanceStore& store,
    const WorkflowGraph& graph, const ResourceId& resourceId) noexcept
{
    for (const auto& [nodeId, node] : graph.Nodes())
    {
        (void)node;
        const DataResourceState* data = store.FindDataForNode(nodeId);
        if (data && data->resourceId == resourceId) return nodeId;
    }
    return std::nullopt;
}
}

ProjectionPageLayoutContract CalculateProjectionPageLayout(int clientWidth,
    int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    ProjectionPageLayoutContract result;
    result.pageMargin = scale(24);
    const int available = (std::max)(clientWidth - result.pageMargin * 2, 1);
    result.contentWidth = available;
    result.labelWidth = (std::min)(scale(168),
        (std::max)(scale(72), result.contentWidth * 2 / 5));
    const int gap = scale(14);
    const int availableControl = (std::max)(result.contentWidth -
        result.labelWidth - gap, 1);
    result.propertyControlWidth = (std::min)(availableControl, scale(360));
    result.numericControlWidth = (std::min)(availableControl, scale(168));
    result.buttonWidth = (std::min)(result.contentWidth, scale(220));
    return result;
}

ProjectionResponsiveLayoutContract CalculateProjectionResponsiveLayout(
    int contentWidth, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    ProjectionResponsiveLayoutContract result;
    result.columnGap = scale(24);
    if (contentWidth >= scale(1120))
    {
        result.tier = ProjectionResponsiveLayoutContract::Tier::Wide;
        result.wide = true;
        result.previewBesideProperties = true;
        result.propertyGroupColumns = 2;
        result.propertiesWidth = (std::clamp)(
            (contentWidth - result.columnGap) * 56 / 100,
            scale(600), scale(760));
        result.previewWidth = (std::max)(contentWidth -
            result.columnGap - result.propertiesWidth, scale(360));
        result.previewHeight = scale(360);
    }
    else if (contentWidth >= scale(720))
    {
        result.tier = ProjectionResponsiveLayoutContract::Tier::Medium;
        result.propertiesWidth = (std::clamp)(
            (contentWidth - result.columnGap) * 45 / 100,
            scale(300), scale(430));
        result.previewBesideProperties = true;
        result.previewWidth = (std::max)(contentWidth -
            result.columnGap - result.propertiesWidth, scale(280));
        result.previewHeight = scale(300);
    }
    else
    {
        result.tier = ProjectionResponsiveLayoutContract::Tier::Narrow;
        result.propertiesWidth = (std::max)(contentWidth, 1);
        result.previewWidth = (std::max)(contentWidth, 1);
        result.previewHeight = scale(220);
    }
    return result;
}

ProjectionSpatialLayoutContract CalculateProjectionSpatialLayout(
    int contentWidth, int propertiesHeight, int viewportHeight,
    bool hasProgress, bool hasEditorSurface, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    const auto responsive = CalculateProjectionResponsiveLayout(
        contentWidth, safeDpi);
    const int gap = responsive.columnGap;
    const int safePropertiesHeight = (std::max)(propertiesHeight, scale(180));
    ProjectionSpatialLayoutContract result;
    result.tier = responsive.tier;
    result.properties = {0, 0, responsive.propertiesWidth,
        safePropertiesHeight};
    if (responsive.previewBesideProperties)
        result.preview = {responsive.propertiesWidth + gap, 0,
            responsive.previewWidth, responsive.previewHeight};
    else
        result.preview = {0, safePropertiesHeight + gap,
            responsive.previewWidth, responsive.previewHeight};

    int cursor = (std::max)(result.properties.Bottom(), result.preview.Bottom());
    if (hasProgress)
    {
        cursor += gap;
        result.progress = {0, cursor, contentWidth, scale(34)};
        cursor = result.progress.Bottom();
    }
    if (hasEditorSurface)
    {
        cursor += gap;
        const int desired = (std::clamp)(
            viewportHeight - cursor - scale(80), scale(150), scale(220));
        result.editorSurface = {0, cursor, contentWidth, desired};
        cursor = result.editorSurface.Bottom();
    }
    result.contentHeight = cursor;
    return result;
}

ProjectionSpatialRect ProjectHostedContentRect(
    ProjectionSpatialRect content, int scrollOffset) noexcept
{
    content.y -= (std::max)(scrollOffset, 0);
    return content;
}

std::vector<ProjectionSpatialRect> BuildProjectionDamageRects(
    std::span<const ProjectionDamageTransition> transitions)
{
    const auto valid = [](const ProjectionSpatialRect& rectangle)
    {
        return rectangle.width > 0 && rectangle.height > 0;
    };
    const auto equal = [](const ProjectionSpatialRect& left,
        const ProjectionSpatialRect& right)
    {
        return left.x == right.x && left.y == right.y &&
            left.width == right.width && left.height == right.height;
    };
    std::vector<ProjectionSpatialRect> damage;
    damage.reserve(transitions.size() * 2);
    for (const auto& transition : transitions)
    {
        if (transition.oldVisible == transition.newVisible &&
            (!transition.oldVisible || equal(transition.oldRect,
                transition.newRect)))
            continue;
        if (transition.oldVisible && valid(transition.oldRect))
            damage.push_back(transition.oldRect);
        if (transition.newVisible && valid(transition.newRect))
            damage.push_back(transition.newRect);
    }
    return damage;
}

std::vector<ProjectionSpatialRect> BuildHostedProjectionPresentationDamage(
    std::span<const ProjectionDamageTransition> transitions,
    ProjectionSpatialRect currentClient,
    std::optional<ProjectionSpatialRect> previousClient)
{
    auto damage = BuildProjectionDamageRects(transitions);
    const bool validClient = currentClient.width > 0 &&
        currentClient.height > 0;
    const bool clientChanged = !previousClient ||
        previousClient->width != currentClient.width ||
        previousClient->height != currentClient.height;
    if (validClient && clientChanged) damage.push_back(currentClient);
    return damage;
}

int CalculateFunctionAnalysisContentHeight(
    ProjectionResponsiveLayoutContract::Tier tier,
    FunctionAnalysisLayoutVisibility visibility, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    const bool narrow = tier == ProjectionResponsiveLayoutContract::Tier::Narrow;
    const int pairedFields = narrow ? scale(38) * 2 : scale(38);
    const int toggleGrid = narrow ? scale(36) * 4 : scale(72);
    return scale(30) +  // Section label.
        scale(36) +     // Analysis point toggle.
        scale(38) +     // Point X.
        scale(40) +     // Point source.
        (visibility.pointAnimation ? pairedFields + scale(40) : 0) +
        scale(38) +     // Point progress.
        toggleGrid +
        pairedFields +  // Integral A/B.
        scale(36) +     // Animate upper bound.
        (visibility.integralUpperAnimation ? pairedFields : 0) +
        scale(38) +     // Decomposition mode.
        scale(38) +     // Manual split points.
        scale(82) +     // Mathematical parameter track.
        scale(74);      // Typed segment summary.
}

FunctionWorkspaceLayoutContract CalculateFunctionWorkspaceLayout(
    int contentWidth, int viewportHeight, int dpi) noexcept
{
    const int safeDpi = dpi > 0 ? dpi : 96;
    const auto scale = [safeDpi](int value)
    {
        return (value * safeDpi + 48) / 96;
    };
    const auto responsive = CalculateProjectionResponsiveLayout(
        contentWidth, safeDpi);
    const int gap = responsive.columnGap;
    FunctionWorkspaceLayoutContract result;
    result.tier = responsive.tier;
    if (responsive.previewBesideProperties)
    {
        const int properties = responsive.propertiesWidth;
        const int halfGap = scale(16);
        const int half = (std::max)((properties - halfGap) / 2, 1);
        const int definitionHeight = CalculateFunctionDefinitionPanelLayout(
            properties, safeDpi).contentHeight;
        result.definition = {0, 0, properties, definitionHeight};
        const int firstGroupTop = result.definition.Bottom() + gap;
        result.domain = {0, firstGroupTop,
            half, scale(150)};
        result.displayRange = {half + halfGap, firstGroupTop,
            (std::max)(properties - half - halfGap, 1), scale(190)};
        result.preview = {properties + gap, 0, responsive.previewWidth,
            (std::max)(responsive.previewHeight, scale(360))};
        const int secondGroupTop = (std::max)(result.domain.Bottom(),
            result.displayRange.Bottom()) + gap;
        if (responsive.tier == ProjectionResponsiveLayoutContract::Tier::Wide)
        {
            result.appearance = {0, secondGroupTop, half, scale(190)};
            result.analysisControls = {half + halfGap, secondGroupTop,
                (std::max)(properties - half - halfGap, 1),
                (std::max)(scale(700), CalculateFunctionAnalysisContentHeight(
                    responsive.tier, {}, safeDpi))};
        }
        else
        {
            result.appearance = {0, secondGroupTop, properties, scale(190)};
            result.analysisControls = {0, result.appearance.Bottom() + gap,
                properties, (std::max)(scale(700),
                    CalculateFunctionAnalysisContentHeight(
                        responsive.tier, {}, safeDpi))};
        }
        result.analysisResults = {properties + gap,
            result.preview.Bottom() + gap,
            responsive.previewWidth, scale(460)};
    }
    else
    {
        int cursor = 0;
        const int definitionHeight = CalculateFunctionDefinitionPanelLayout(
            contentWidth, safeDpi).contentHeight;
        result.definition = {0, cursor, contentWidth, definitionHeight};
        cursor = result.definition.Bottom() + gap;
        result.preview = {0, cursor, contentWidth, (std::max)(scale(220),
            (std::min)(viewportHeight / 2, scale(320)))};
        cursor = result.preview.Bottom() + gap;
        result.domain = {0, cursor, contentWidth, scale(150)};
        cursor = result.domain.Bottom() + gap;
        result.displayRange = {0, cursor, contentWidth, scale(190)};
        cursor = result.displayRange.Bottom() + gap;
        result.appearance = {0, cursor, contentWidth, scale(190)};
        cursor = result.appearance.Bottom() + gap;
        result.analysisControls = {0, cursor, contentWidth,
            (std::max)(scale(700), CalculateFunctionAnalysisContentHeight(
                responsive.tier, {}, safeDpi))};
        cursor = result.analysisControls.Bottom() + gap;
        result.analysisResults = {0, cursor, contentWidth, scale(460)};
    }
    result.contentHeight = (std::max)({result.definition.Bottom(),
        result.domain.Bottom(), result.displayRange.Bottom(),
        result.appearance.Bottom(), result.preview.Bottom(),
        result.analysisControls.Bottom(), result.analysisResults.Bottom()});
    return result;
}

int ClampProjectionPreviewPosition(int value) noexcept
{
    return (std::clamp)(value, 0, 100);
}

float ProjectionPreviewTime(int value) noexcept
{
    return static_cast<float>(ClampProjectionPreviewPosition(value)) / 100.0f;
}

ProjectionControlGroup ProjectionControlsFor(EditorTarget pageKind,
    ChartType chartType) noexcept
{
    if (pageKind == EditorTarget::Data)
        return ProjectionControlGroup::DataValues;
    if (pageKind == EditorTarget::Function)
        return ProjectionControlGroup::FunctionProperties |
            ProjectionControlGroup::PreviewProgress;
    if (pageKind == EditorTarget::Chart)
    {
        auto result = ProjectionControlGroup::ChartType |
            ProjectionControlGroup::CanvasSize;
        switch (chartType)
        {
        case ChartType::Polar: return result | ProjectionControlGroup::PolarStructure;
        case ChartType::BoxPlot: return result | ProjectionControlGroup::BoxPlotStructure;
        case ChartType::Heatmap: return result | ProjectionControlGroup::HeatmapStructure;
        case ChartType::NormalDistribution:
            return result | ProjectionControlGroup::DistributionStructure;
        case ChartType::Violin:
        case ChartType::Residual:
        case ChartType::ErrorBar:
            return result | ProjectionControlGroup::CartesianStructure;
        case ChartType::CorrelationMatrix:
            return result | ProjectionControlGroup::HeatmapStructure;
        default: return result | ProjectionControlGroup::CartesianStructure;
        }
    }
    if (pageKind == EditorTarget::Style)
    {
        auto result = ProjectionControlGroup::PrimaryAppearance |
            ProjectionControlGroup::FillAppearance |
            ProjectionControlGroup::BackgroundAppearance;
        if (chartType == ChartType::Line || chartType == ChartType::Area ||
            chartType == ChartType::StackedArea)
            result = result | ProjectionControlGroup::LineAppearance |
                ProjectionControlGroup::MarkerAppearance;
        if (chartType == ChartType::Scatter ||
            chartType == ChartType::Residual ||
            chartType == ChartType::ErrorBar)
            result = result | ProjectionControlGroup::MarkerAppearance;
        if (chartType == ChartType::Bar || chartType == ChartType::Line ||
            chartType == ChartType::Scatter || chartType == ChartType::BoxPlot ||
            chartType == ChartType::Area || chartType == ChartType::StackedArea ||
            chartType == ChartType::Violin || chartType == ChartType::Residual ||
            chartType == ChartType::ErrorBar)
            result = result | ProjectionControlGroup::AxisAppearance |
                ProjectionControlGroup::AxisLabels;
        if (chartType == ChartType::Bar)
            result = result | ProjectionControlGroup::BarAppearance;
        if (chartType == ChartType::Polar)
            result = result | ProjectionControlGroup::PolarAppearance;
        if (chartType == ChartType::BoxPlot || chartType == ChartType::Violin)
            result = result | ProjectionControlGroup::BoxPlotAppearance;
        if (chartType == ChartType::Heatmap ||
            chartType == ChartType::CorrelationMatrix)
            result = result | ProjectionControlGroup::HeatmapAppearance;
        return result;
    }
    if (pageKind == EditorTarget::Animation)
    {
        auto result = ProjectionControlGroup::AnimationCommon |
            ProjectionControlGroup::PreviewProgress;
        if (chartType != ChartType::NormalDistribution)
            result = result | ProjectionControlGroup::AnimationReveal;
        if (chartType == ChartType::Bar || chartType == ChartType::Line ||
            chartType == ChartType::Scatter || chartType == ChartType::Polar ||
            chartType == ChartType::BoxPlot || chartType == ChartType::Area ||
            chartType == ChartType::StackedArea)
            result = result | ProjectionControlGroup::AnimationGrow;
        return result;
    }
    if (pageKind == EditorTarget::Analysis)
    {
        if (chartType == ChartType::Bar)
            return ProjectionControlGroup::AnalysisMean;
        if (chartType == ChartType::Line)
            return ProjectionControlGroup::AnalysisMean |
                ProjectionControlGroup::AnalysisDeviation |
                ProjectionControlGroup::AnalysisFitting;
        if (chartType == ChartType::Scatter)
            return ProjectionControlGroup::AnalysisMean |
                ProjectionControlGroup::AnalysisRegression |
                ProjectionControlGroup::AnalysisOutlier |
                ProjectionControlGroup::AnalysisFitting;
        return ProjectionControlGroup::None;
    }
    return ProjectionControlGroup::None;
}

WorkflowProjectionPageModel BuildWorkflowProjectionPageModel(
    const WorkflowEditorContext& context, const WorkflowInstanceStore& store,
    const WorkflowGraph& graph) noexcept
{
    WorkflowProjectionPageModel model;
    model.pageKind = context.editorTarget;
    if (!context.activeNodeId)
        return model;
    model.requestedNodeId = *context.activeNodeId;

    if (context.editorTarget == EditorTarget::Data)
    {
        const DataResourceState* data = context.activeResourceId
            ? store.FindData(*context.activeResourceId)
            : store.FindDataForNode(*context.activeNodeId);
        model.status = data ? ProjectionPageStatus::Resolved
                            : ProjectionPageStatus::Missing;
        model.controls = data ? ProjectionControlsFor(context.editorTarget,
            model.chartType) : ProjectionControlGroup::None;
        return model;
    }

    if (context.editorTarget == EditorTarget::Transition)
    {
        model.status = store.FindTransition(*context.activeNodeId)
            ? ProjectionPageStatus::Resolved : ProjectionPageStatus::Missing;
        return model;
    }

    if (context.editorTarget == EditorTarget::RelationSampling)
    {
        model.status = store.FindRelationSampling(*context.activeNodeId)
            ? ProjectionPageStatus::Resolved : ProjectionPageStatus::Missing;
        return model;
    }

    if (context.editorTarget != EditorTarget::Chart &&
        context.editorTarget != EditorTarget::Function &&
        context.editorTarget != EditorTarget::Style &&
        context.editorTarget != EditorTarget::Animation &&
        context.editorTarget != EditorTarget::Analysis)
        return model;

    NodeId owner = *context.activeNodeId;
    if (context.editorTarget == EditorTarget::Style ||
        context.editorTarget == EditorTarget::Animation)
    {
        const auto resolution = ResolveVisualTargetSet(graph, owner);
        model.status = ConvertStatus(resolution.status);
        if (!resolution.IsResolved()) return model;
        model.canonicalVisualTargets = resolution.ownerNodeIds;
        if (resolution.ownerNodeIds.size() == 1)
            model.canonicalVisualOwner = resolution.ownerNodeIds.front();
        ProjectionControlGroup combined = ProjectionControlGroup::None;
        bool first = true;
        for (const NodeId& target : resolution.ownerNodeIds)
        {
            const VisualNodeState* visual = store.FindVisual(target);
            if (!visual)
            {
                model.status = ProjectionPageStatus::Missing;
                model.canonicalVisualOwner.reset();
                model.canonicalVisualTargets.clear();
                return model;
            }
            if (first)
            {
                owner = target;
                model.chartType = visual->chart.chartType;
                first = false;
            }
            combined = combined | ProjectionControlsFor(
                context.editorTarget, visual->chart.chartType);
        }
        model.controls = combined;
        if (context.editorTarget == EditorTarget::Animation &&
            resolution.upstreamChain.size() > 1)
        {
            const NodeId& previous = resolution.upstreamChain[1];
            const WorkflowNode* previousNode = graph.FindNode(previous);
            if (previousNode && previousNode->TypeIdentity() == "style")
                model.previousModifierNode = previous;
        }
    }
    else if (context.editorTarget != EditorTarget::Chart &&
        context.editorTarget != EditorTarget::Function)
    {
        const auto resolution = ResolveVisualProjectionContext(graph, owner);
        model.status = ConvertStatus(resolution.status);
        if (!resolution.IsResolved()) return model;
        owner = *resolution.ownerNodeId;
        model.canonicalVisualOwner = owner;
        model.canonicalVisualTargets = {owner};
        if (context.editorTarget == EditorTarget::Animation &&
            resolution.upstreamChain.size() > 1)
        {
            const NodeId& previous = resolution.upstreamChain[1];
            const WorkflowNode* previousNode = graph.FindNode(previous);
            if (previousNode && previousNode->TypeIdentity() == "style")
                model.previousModifierNode = previous;
        }
    }
    else
    {
        model.status = ProjectionPageStatus::Resolved;
        model.canonicalVisualOwner = owner;
        model.canonicalVisualTargets = {owner};
    }

    const VisualNodeState* visual = store.FindVisual(owner);
    if (!visual)
    {
        model.status = ProjectionPageStatus::Missing;
        model.canonicalVisualOwner.reset();
        model.canonicalVisualTargets.clear();
        return model;
    }
    if (model.canonicalVisualTargets.size() <= 1)
    {
        model.chartType = visual->chart.chartType;
        model.controls = ProjectionControlsFor(context.editorTarget, model.chartType);
    }
    if (visual->dataBinding)
        model.relatedDataNode = FindDataNode(store, graph,
            visual->dataBinding->resourceId);
    if (!model.relatedDataNode)
    {
        for (const auto& [connectionId, connection] : graph.Connections())
        {
            (void)connectionId;
            if (connection.targetNodeId != owner) continue;
            const WorkflowNode* source = graph.FindNode(connection.sourceNodeId);
            if (source && source->TypeIdentity() == "data" &&
                store.FindDataForNode(connection.sourceNodeId))
            {
                model.relatedDataNode = connection.sourceNodeId;
                break;
            }
        }
    }
    return model;
}
}
