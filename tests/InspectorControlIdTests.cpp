#include "InspectorControlIds.h"
#include "FunctionEditorWindow.h"
#include "InspectorControlRegistry.h"

#include <cassert>
#include <unordered_set>

int main()
{
    static_assert(kFunctionEditorLocalControlIdBase >
        InspectorControlIds::kDataXRowControlBaseId +
        InspectorControlIds::kDataXRowCapacity);
    using namespace InspectorControlIds;

    assert(AreUnique(kCurveControlIds));
    std::unordered_set<int> liveIds;
    for (const int id : kCurveControlIds)
    {
        assert(id <= kFixedInspectorControlIdCeiling);
        assert(!IsDataRowControlId(id));
        assert(!IsExplicitXRowControlId(id));
        assert(liveIds.insert(id).second);
    }
    for (int row = 0; row < kDataRowCapacity; ++row)
        for (int field = 0; field < kDataRowControlStride; ++field)
            assert(liveIds.insert(kDataRowControlBaseId + row * kDataRowControlStride + field).second);
    for (int row = 0; row < kDataXRowCapacity; ++row)
        assert(liveIds.insert(kDataXRowControlBaseId + row).second);

    using InspectorControlRegistry::ClassifyRegistration;
    using InspectorControlRegistry::RegistrationDecision;
    assert(ClassifyRegistration(true, true, 11000, 11000, 1, 2) ==
        RegistrationDecision::DuplicateLiveId);
    assert(ClassifyRegistration(true, true, 11000, 0, 1, 2) ==
        RegistrationDecision::ReplaceDeadOrStale);
    assert(ClassifyRegistration(true, false, 11000, 0, 1, 2) ==
        RegistrationDecision::ReplaceDeadOrStale);
    assert(ClassifyRegistration(true, true, 11000, 11000, 1, 1) ==
        RegistrationDecision::KeepSameHandle);
    assert(ClassifyRegistration(false, false, 11000, 0, 0, 2) ==
        RegistrationDecision::Insert);
    assert(InspectorControlRegistry::ShouldEraseForDestroyedHandle(1, 1));
    assert(!InspectorControlRegistry::ShouldEraseForDestroyedHandle(2, 1));

    using InspectorControlRegistry::ShouldRegisterImplicitInspectorControl;
    // A directly-owned ComboBox (for example Box Orientation, ID 1903) is
    // eligible; only the ComboBox HWND itself is registered.
    assert(ShouldRegisterImplicitInspectorControl(true, true, true, false, false));
    // ComboLBox and desktop popup implementation windows are never owned
    // Inspector controls, even when Win32 reports a numeric control ID.
    assert(!ShouldRegisterImplicitInspectorControl(false, false, false, true, true));
    assert(!ShouldRegisterImplicitInspectorControl(false, true, false, true, false));
    assert(!ShouldRegisterImplicitInspectorControl(false, false, false, false, true));
    // Known Button/Edit controls directly under root remain eligible.
    assert(ShouldRegisterImplicitInspectorControl(true, true, true, false, false));
    // A ComboBox internal EDIT child is not a direct root child.
    assert(!ShouldRegisterImplicitInspectorControl(false, true, true, false, false));
    return 0;
}
