#pragma once

#include <cstdint>

namespace InspectorControlRegistry
{
enum class RegistrationDecision
{
    Insert,
    KeepSameHandle,
    ReplaceDeadOrStale,
    DuplicateLiveId
};

constexpr RegistrationDecision ClassifyRegistration(
    bool hasEntry,
    bool existingIsWindow,
    int registryId,
    int existingCurrentId,
    std::uintptr_t existingHandle,
    std::uintptr_t newHandle) noexcept
{
    if (!hasEntry) return RegistrationDecision::Insert;
    if (existingHandle == newHandle) return RegistrationDecision::KeepSameHandle;
    if (!existingIsWindow || existingCurrentId != registryId)
        return RegistrationDecision::ReplaceDeadOrStale;
    return RegistrationDecision::DuplicateLiveId;
}

constexpr bool ShouldEraseForDestroyedHandle(
    std::uintptr_t registeredHandle,
    std::uintptr_t destroyedHandle) noexcept
{
    return registeredHandle == destroyedHandle;
}

constexpr bool ShouldRegisterImplicitInspectorControl(
    bool isDirectRootChild,
    bool hasChildStyle,
    bool isOwnedControlClass,
    bool isInternalComboWindow,
    bool hasSystemPopupParent) noexcept
{
    return isDirectRootChild && hasChildStyle && isOwnedControlClass &&
        !isInternalComboWindow && !hasSystemPopupParent;
}
}
