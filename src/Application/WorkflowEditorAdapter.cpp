#include "Application/WorkflowEditorAdapter.h"

#include "ChartType.h"
#include "ColorRule.h"
#include "MathematicalRelation.h"
#include "Workflow/VisualProjectionContextResolver.h"

#include <any>
#include <cmath>
#include <span>

namespace Application
{
void ProjectWorkflowData(EditorState& state,
    const Workflow::DataResourceState& resource)
{
    const auto previous = state.data;
    state.data.clear();
    state.datasetSegmentStarts.clear();
    state.data.reserve(resource.series.points.size());
    for (std::size_t index = 0; index < resource.series.points.size(); ++index)
    {
        const auto& point = resource.series.points[index];
        state.data.push_back({static_cast<float>(point.y),
            index < previous.size() ? previous[index].color
                : ColorRules::PaletteColor(0, index),
            index < previous.size() ? previous[index].opacity : 100});
        if (index < state.xData.values.size()) state.xData.values[index] = point.x;
    }
}

void ProjectWorkflowVisual(EditorState& state,
    const Workflow::VisualNodeState& visual)
{
    state.chartType = static_cast<int>(visual.chart.chartType);
    state.width = visual.chart.width;
    state.height = visual.chart.height;
    state.polarStyle = visual.chart.polarStyle;
    state.colorRule.mode = visual.style.colorMode;
    state.colorRule.palette = visual.style.palette;
    state.colorRule.unifiedColor = visual.style.primaryColor;
    state.borderWidth = visual.style.borderWidth;
    state.opacityRule.unifiedOpacity = static_cast<int>(std::lround(visual.style.opacity));
    state.animationEnabled = visual.animation.enabled ? 1 : 0;
    state.animationMode = visual.animation.mode;
    state.animationEasing = visual.animation.easing;
    state.animationRevealMode = visual.animation.revealMode;
    state.animationGrowMode = visual.animation.growMode;
    state.animationStartValue = visual.animation.startValue;
    state.animationEndValue = visual.animation.endValue;
    state.animationTemporalSource = visual.animation.previewTemporalSource;
    state.animationPreviewDuration = visual.animation.previewDurationSeconds;
    state.animationHostStart = visual.animation.hostRangeStart;
    state.animationHostEnd = visual.animation.hostRangeEnd;
    state.animationCurve = visual.animation.curve;
}

namespace
{
std::vector<Workflow::NodeId> ResolveVisualOwners(
    const Workflow::WorkflowEditorBinding& binding,
    const Workflow::WorkflowRuntime* runtime)
{
    if (!runtime || !binding.Store() || !binding.Context().activeNodeId)
        return {};
    const auto targets = Workflow::ResolveVisualTargetSet(runtime->Graph(),
        *binding.Context().activeNodeId);
    return targets.IsResolved() ? targets.ownerNodeIds
        : std::vector<Workflow::NodeId>{};
}

std::optional<DataModel::DataSeries> CaptureData(const EditorState& state)
{
    std::vector<double> y;
    y.reserve(state.data.size());
    for (const auto& point : state.data) y.push_back(point.value);
    if (state.xData.mode == XData::Mode::Explicit &&
        XData::ValidateActiveValues(state.xData, state.data.size()))
        return DataModel::BuildXYDataSeries(std::span<const double>(
            state.xData.values.data(), state.data.size()), y);
    return DataModel::BuildOrdinalDataSeries(y);
}

void CaptureVisual(const EditorState& state, Workflow::ChartInstanceState& chart,
    Workflow::StyleInstanceState& style,
    Workflow::AnimationInstanceState& animation)
{
    ChartType type = ChartType::Bar;
    (void)TryGetSupportedChartType(state.chartType, type);
    chart = {type, state.width, state.height, state.polarStyle};
    style.colorMode = state.colorRule.mode;
    style.palette = state.colorRule.palette;
    style.primaryColor = state.colorRule.unifiedColor;
    style.borderWidth = state.borderWidth;
    style.opacity = state.opacityRule.unifiedOpacity;
    animation.enabled = state.animationEnabled != 0;
    animation.mode = state.animationMode;
    animation.easing = state.animationEasing;
    animation.revealMode = state.animationRevealMode;
    animation.growMode = state.animationGrowMode;
    animation.startValue = state.animationStartValue;
    animation.endValue = state.animationEndValue;
    animation.previewTemporalSource = state.animationTemporalSource;
    animation.previewDurationSeconds = state.animationPreviewDuration;
    animation.hostRangeStart = state.animationHostStart;
    animation.hostRangeEnd = state.animationHostEnd;
    animation.curve = state.animationCurve;
}

std::optional<std::wstring> SerializeRelation(const EditorState& state)
{
    Mathematics::ParseRelationResult parsed;
    if (state.functionInputMode == FunctionInputMode::Expression)
        parsed = Mathematics::ParseMathematicalRelation(state.functionExpression);
    else if (state.functionInputMode == FunctionInputMode::Piecewise)
        parsed = Mathematics::BuildPiecewiseMathematicalRelation(
            state.piecewiseFunction, state.functionOutputRange);
    else
    {
        Mathematics::MathematicalRelation combined;
        combined.kind = Mathematics::RelationKind::MultiBranch;
        combined.branchSemantics = Mathematics::BranchSemantics::Concurrent;
        combined.sourceRepresentation = Mathematics::SerializeRelationSystem(
            state.relationSystem);
        for (const auto& entry : state.relationSystem.relations)
        {
            auto copy = Mathematics::DeserializeMathematicalRelation(
                Mathematics::SerializeMathematicalRelation(entry.relation));
            if (!copy.valid) return std::nullopt;
            for (auto& branch : copy.relation.branches)
                combined.branches.push_back(std::move(branch));
            for (auto& clause : copy.relation.clauses)
            {
                Mathematics::RelationBranch branch;
                branch.relation = std::move(clause);
                branch.domain = copy.relation.domain;
                branch.semantics = Mathematics::BranchSemantics::Concurrent;
                combined.branches.push_back(std::move(branch));
            }
        }
        if (combined.branches.empty()) return std::nullopt;
        parsed.valid = true;
        parsed.relation = std::move(combined);
    }
    if (!parsed.valid) return std::nullopt;
    return Mathematics::SerializeMathematicalRelation(parsed.relation);
}
}

WorkflowEditorAdapter::WorkflowEditorAdapter(
    Workflow::WorkflowEditorBinding& binding,
    IWorkflowEditorFrontend* frontend) noexcept
    : binding_(&binding), frontend_(frontend)
{
}

void WorkflowEditorAdapter::SetFrontend(IWorkflowEditorFrontend* frontend) noexcept
{
    frontend_ = frontend;
}

void WorkflowEditorAdapter::Activate(const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store,
    Workflow::WorkflowRuntime& runtime) noexcept
{
    runtime_ = &runtime;
    binding_->Activate(context, store, &runtime);
}

void WorkflowEditorAdapter::Clear() noexcept
{
    runtime_ = nullptr;
    binding_->Clear();
}

const Workflow::WorkflowEditorContext& WorkflowEditorAdapter::Context() const noexcept
{
    return binding_->Context();
}

Workflow::EditorTarget WorkflowEditorAdapter::EditorPage() const noexcept
{
    return binding_->Context().editorTarget;
}

bool WorkflowEditorAdapter::Load(EditorState& state, std::wstring& error) const
{
    if (binding_->Source() == Workflow::EditorStateSource::WorkflowData)
    {
        const auto* resource = binding_->ActiveData();
        if (!resource) { error = L"Workflow Data state is unavailable"; return false; }
        if (const auto* saved = std::any_cast<EditorState>(&resource->editorSnapshot))
            state = *saved;
        else { state = {}; ProjectWorkflowData(state, *resource); }
        return true;
    }
    if (binding_->Source() == Workflow::EditorStateSource::WorkflowVisual ||
        !ResolveVisualOwners(*binding_, runtime_).empty())
    {
        const auto owners = ResolveVisualOwners(*binding_, runtime_);
        const auto* visual = binding_->ActiveVisual();
        if (!visual && !owners.empty() && binding_->Store())
            visual = binding_->Store()->FindVisual(owners.front());
        if (!visual) { error = L"Workflow visual state is unavailable"; return false; }
        if (const auto* saved = std::any_cast<EditorState>(&visual->editorSnapshot))
            state = *saved;
        else
        {
            state = {};
            ProjectWorkflowVisual(state, *visual);
            const auto* node = runtime_ ? runtime_->Graph().FindNode(visual->nodeId) : nullptr;
            if (node && node->TypeIdentity() == "function")
            {
                state.chartType = static_cast<int>(ChartType::Line);
                state.functionEnabled = 1;
                state.functionViewportMode = FunctionViewportMode::FunctionOnly;
                state.data = {{0.0f, 0x00000000u, 0}};
            }
        }
        return true;
    }
    error = L"Workflow editor context is not mappable";
    return false;
}

bool WorkflowEditorAdapter::Preview(const EditorState& candidate,
    std::wstring& error)
{
    if (!ValidateEditorState(candidate, error)) return false;
    if (!frontend_ || frontend_->PresentWorkflowCandidate(candidate)) return true;
    error = L"Workflow frontend rejected the Preview candidate";
    return false;
}

bool WorkflowEditorAdapter::ApplyData(const EditorState& candidate) const
{
    auto* store = binding_->Store();
    const auto resource = binding_->Context().activeResourceId;
    const auto series = CaptureData(candidate);
    if (!store || !resource || !series) return false;
    const bool committed = store->SetData(*resource, *series) ==
            Workflow::InstanceStateError::None &&
        store->SetDataEditorSnapshot(*resource, candidate) ==
            Workflow::InstanceStateError::None;
    if (committed && runtime_) (void)runtime_->MarkResourceDirty(*resource);
    return committed;
}

bool WorkflowEditorAdapter::ApplyVisual(const EditorState& candidate) const
{
    auto* store = binding_->Store();
    auto owners = ResolveVisualOwners(*binding_, runtime_);
    if (owners.empty())
    {
        if (const auto* active = binding_->ActiveVisual()) owners.push_back(active->nodeId);
    }
    if (!store || owners.empty()) return false;
    Workflow::ChartInstanceState chart;
    Workflow::StyleInstanceState style;
    Workflow::AnimationInstanceState animation;
    CaptureVisual(candidate, chart, style, animation);
    const auto relation = candidate.functionEnabled
        ? SerializeRelation(candidate) : std::optional<std::wstring>{};
    bool committed = !candidate.functionEnabled || relation.has_value();
    for (const auto& owner : owners)
    {
        committed = committed &&
            (!candidate.functionEnabled ||
                store->SetVisualMathematicalRelation(owner, *relation) ==
                    Workflow::InstanceStateError::None) &&
            store->SetChartState(owner, chart) == Workflow::InstanceStateError::None &&
            store->SetStyleState(owner, style) == Workflow::InstanceStateError::None &&
            store->SetAnimationState(owner, animation) == Workflow::InstanceStateError::None &&
            store->SetVisualEditorSnapshot(owner, candidate) ==
                Workflow::InstanceStateError::None;
        if (committed && runtime_) (void)runtime_->MarkNodeDirty(owner);
    }
    return committed;
}

bool WorkflowEditorAdapter::Apply(const EditorState& candidate,
    std::wstring& error)
{
    if (!ValidateEditorState(candidate, error)) return false;
    const bool committed = binding_->Source() ==
            Workflow::EditorStateSource::WorkflowData
        ? ApplyData(candidate) : binding_->Source() ==
            Workflow::EditorStateSource::WorkflowVisual ||
            !ResolveVisualOwners(*binding_, runtime_).empty()
        ? ApplyVisual(candidate) : false;
    if (!committed) error = L"Failed to commit Workflow editor candidate";
    else if (frontend_) frontend_->WorkflowEditorStatus(
        L"Applied to Workflow Draft", false);
    return committed;
}
}
