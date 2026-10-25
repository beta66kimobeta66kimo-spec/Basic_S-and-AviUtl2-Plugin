#pragma once

#include "WorkflowInstanceState.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <optional>
#include <vector>

namespace Workflow
{
template<class T>
struct MixedProperty
{
    T value{};
    bool mixed = false;
    bool dirty = false;
};

struct StyleModifierDraft
{
    MixedProperty<ColorRules::ColorMode> colorMode;
    MixedProperty<std::uint32_t> palette;
    MixedProperty<std::uint32_t> primaryColor;
    MixedProperty<std::uint32_t> borderColor;
    MixedProperty<double> borderWidth;
    MixedProperty<double> opacity;
};

struct AnimationModifierDraft
{
    MixedProperty<bool> enabled;
    MixedProperty<int> mode;
    MixedProperty<int> easing;
    MixedProperty<int> revealMode;
    MixedProperty<int> growMode;
    MixedProperty<float> startValue;
    MixedProperty<float> endValue;
    MixedProperty<SerializedAnimationCurve> curve;
};

inline bool AnimationCurvesEqual(const SerializedAnimationCurve& left,
    const SerializedAnimationCurve& right) noexcept
{
    return std::memcmp(&left, &right, sizeof(left)) == 0;
}

template<class T, class Getter, class Equal = std::equal_to<T>>
MixedProperty<T> AggregateProperty(
    const std::vector<const VisualNodeState*>& targets, Getter getter,
    Equal equal = {})
{
    MixedProperty<T> result;
    if (targets.empty()) return result;
    result.value = getter(*targets.front());
    for (std::size_t index = 1; index < targets.size(); ++index)
        if (!equal(result.value, getter(*targets[index])))
        {
            result.mixed = true;
            break;
        }
    return result;
}

inline std::optional<StyleModifierDraft> BuildStyleModifierDraft(
    const std::vector<const VisualNodeState*>& targets)
{
    if (targets.empty() || std::any_of(targets.begin(), targets.end(),
        [](const VisualNodeState* state) { return state == nullptr; }))
        return std::nullopt;
    StyleModifierDraft draft;
    draft.colorMode = AggregateProperty<ColorRules::ColorMode>(targets,
        [](const VisualNodeState& state) { return state.style.colorMode; });
    draft.palette = AggregateProperty<std::uint32_t>(targets,
        [](const VisualNodeState& state) { return state.style.palette; });
    draft.primaryColor = AggregateProperty<std::uint32_t>(targets,
        [](const VisualNodeState& state) { return state.style.primaryColor; });
    draft.borderColor = AggregateProperty<std::uint32_t>(targets,
        [](const VisualNodeState& state) { return state.style.borderColor; });
    draft.borderWidth = AggregateProperty<double>(targets,
        [](const VisualNodeState& state) { return state.style.borderWidth; });
    draft.opacity = AggregateProperty<double>(targets,
        [](const VisualNodeState& state) { return state.style.opacity; });
    return draft;
}

inline std::optional<AnimationModifierDraft> BuildAnimationModifierDraft(
    const std::vector<const VisualNodeState*>& targets)
{
    if (targets.empty() || std::any_of(targets.begin(), targets.end(),
        [](const VisualNodeState* state) { return state == nullptr; }))
        return std::nullopt;
    AnimationModifierDraft draft;
    draft.enabled = AggregateProperty<bool>(targets,
        [](const VisualNodeState& state) { return state.animation.enabled; });
    draft.mode = AggregateProperty<int>(targets,
        [](const VisualNodeState& state) { return state.animation.mode; });
    draft.easing = AggregateProperty<int>(targets,
        [](const VisualNodeState& state) { return state.animation.easing; });
    draft.revealMode = AggregateProperty<int>(targets,
        [](const VisualNodeState& state) { return state.animation.revealMode; });
    draft.growMode = AggregateProperty<int>(targets,
        [](const VisualNodeState& state) { return state.animation.growMode; });
    draft.startValue = AggregateProperty<float>(targets,
        [](const VisualNodeState& state) { return state.animation.startValue; });
    draft.endValue = AggregateProperty<float>(targets,
        [](const VisualNodeState& state) { return state.animation.endValue; });
    draft.curve = AggregateProperty<SerializedAnimationCurve>(targets,
        [](const VisualNodeState& state) { return state.animation.curve; },
        AnimationCurvesEqual);
    return draft;
}

inline InstanceStateError ApplyStyleModifierDraft(WorkflowInstanceStore& store,
    std::vector<NodeId> targets, const StyleModifierDraft& draft)
{
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
    if (targets.empty()) return InstanceStateError::InvalidNodeId;
    for (const NodeId& target : targets)
        if (!store.FindVisual(target)) return InstanceStateError::NodeMissing;
    for (const NodeId& target : targets)
    {
        StyleInstanceState state = store.FindVisual(target)->style;
        if (draft.colorMode.dirty) state.colorMode = draft.colorMode.value;
        if (draft.palette.dirty) state.palette = draft.palette.value;
        if (draft.primaryColor.dirty) state.primaryColor = draft.primaryColor.value;
        if (draft.borderColor.dirty) state.borderColor = draft.borderColor.value;
        if (draft.borderWidth.dirty) state.borderWidth = draft.borderWidth.value;
        if (draft.opacity.dirty) state.opacity = draft.opacity.value;
        const auto error = store.SetStyleState(target, std::move(state));
        if (error != InstanceStateError::None) return error;
    }
    return InstanceStateError::None;
}

inline InstanceStateError ApplyAnimationModifierDraft(
    WorkflowInstanceStore& store, std::vector<NodeId> targets,
    const AnimationModifierDraft& draft)
{
    std::sort(targets.begin(), targets.end());
    targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
    if (targets.empty()) return InstanceStateError::InvalidNodeId;
    for (const NodeId& target : targets)
        if (!store.FindVisual(target)) return InstanceStateError::NodeMissing;
    for (const NodeId& target : targets)
    {
        AnimationInstanceState state = store.FindVisual(target)->animation;
        if (draft.enabled.dirty) state.enabled = draft.enabled.value;
        if (draft.mode.dirty) state.mode = draft.mode.value;
        if (draft.easing.dirty) state.easing = draft.easing.value;
        if (draft.revealMode.dirty) state.revealMode = draft.revealMode.value;
        if (draft.growMode.dirty) state.growMode = draft.growMode.value;
        if (draft.startValue.dirty) state.startValue = draft.startValue.value;
        if (draft.endValue.dirty) state.endValue = draft.endValue.value;
        if (draft.curve.dirty) state.curve = draft.curve.value;
        const auto error = store.SetAnimationState(target, std::move(state));
        if (error != InstanceStateError::None) return error;
    }
    return InstanceStateError::None;
}
}
