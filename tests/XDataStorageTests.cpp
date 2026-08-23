#include "XDataStorage.h"

#include <cassert>
#include <limits>

int main()
{
    XData::State state;
    assert(state.mode == XData::Mode::Ordinal);
    for (std::size_t index = 0; index < XData::kCapacity; ++index)
        assert(state.values[index] == static_cast<double>(index));

    const auto original = state.values;
    state.mode = XData::Mode::Explicit;
    assert(state.values == original);
    state.values[0] = -2.0;
    state.values[1] = 0.0;
    state.values[2] = 1.5;
    state.values[3] = 10.0;
    assert(XData::ValidateActiveValues(state, 4));

    state.values[1] = 2.0;
    state.values[2] = 2.0; // Duplicates are valid.
    state.values[3] = -10.0; // Unsorted values are valid.
    assert(XData::ValidateActiveValues(state, 4));

    state.mode = XData::Mode::Ordinal;
    state.mode = XData::Mode::Explicit;
    assert(state.values[0] == -2.0 && state.values[3] == -10.0);

    state.values[8] = 42.5;
    assert(XData::ValidateActiveValues(state, 4));
    assert(state.values[8] == 42.5); // Shrink/grow never destroys hidden values.
    assert(XData::ValidateActiveValues(state, 9));

    state.values[8] = std::numeric_limits<double>::quiet_NaN();
    assert(XData::ValidateActiveValues(state, 4)); // Inactive input is ignored.
    assert(!XData::ValidateActiveValues(state, 9));

    XData::SerializedXData100 storage;
    storage.count = 4;
    storage.values[0] = -5.0;
    storage.values[1] = 0.0;
    storage.values[2] = 0.0;
    storage.values[3] = 12.0;
    assert(XData::IsValidStorage(storage));
    storage.values[2] = std::numeric_limits<double>::infinity();
    assert(!XData::IsValidStorage(storage));

    XData::State oldProjectFallback;
    assert(oldProjectFallback.mode == XData::Mode::Ordinal);
    assert(XData::ValidateActiveValues(oldProjectFallback, 5));

    XData::State before;
    before.mode = XData::Mode::Explicit;
    XData::State after = before;
    after.values[1] = 10.0;
    assert(XData::HasActiveValueMutation(before, after, 3));
    assert(XData::HasRuntimeGeometryChange(before, 3, after, 3));

    after = before;
    after.values[8] = 10.0;
    assert(!XData::HasActiveValueMutation(before, after, 3));
    assert(!XData::HasRuntimeGeometryChange(before, 3, after, 3));

    after = before;
    assert(XData::HasRuntimeGeometryChange(before, 3, after, 4));
    after.mode = XData::Mode::Ordinal;
    assert(XData::HasRuntimeGeometryChange(before, 3, after, 3));

    XData::State ordinalBefore;
    XData::State ordinalAfter = ordinalBefore;
    ordinalAfter.values[0] = 99.0;
    assert(!XData::HasRuntimeGeometryChange(ordinalBefore, 3, ordinalAfter, 3));
}
