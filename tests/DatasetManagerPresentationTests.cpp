#include "Standalone/DatasetManagerPresentation.h"

#include <cassert>
#include <filesystem>

namespace
{
DataModel::TypedDataset Dataset(double value)
{
    DataModel::TypedDataset result;
    result.sourceId = "dataset.manager.presentation";
    result.columns = {{"value", "Value", DataModel::DatasetColumnRole::Value,
        DataModel::DatasetValueType::Numeric}};
    result.rows = {{1, {DataModel::DatasetCell::Finite(value)}}};
    return result;
}

bool Intersects(const Standalone::DatasetManagerPresentation::Rect& left,
    const Standalone::DatasetManagerPresentation::Rect& right)
{
    return left.left < right.right && right.left < left.right &&
        left.top < right.bottom && right.top < left.bottom;
}

void VerifyLayout(unsigned dpi)
{
    using namespace Standalone::DatasetManagerPresentation;
    const auto width = ScalePixel(720, dpi);
    const auto height = ScalePixel(560, dpi);
    const auto layout = ComputeLayout(width, height, dpi, 9);
    const Rect client{0, 0, width, height};
    const auto contained = [&](const Rect& item)
    {
        return item.left >= client.left && item.top >= client.top &&
            item.right <= client.right && item.bottom <= client.bottom &&
            item.Width() > 0 && item.Height() > 0;
    };
    assert(contained(layout.list) && contained(layout.name) &&
        contained(layout.status) && contained(layout.apply) &&
        contained(layout.cancel));
    assert(layout.list.Height() >= ScalePixel(120, dpi));
    assert(!Intersects(layout.list, layout.name));
    assert(!Intersects(layout.name, layout.status));
    assert(!Intersects(layout.status, layout.apply));
    assert(!Intersects(layout.status, layout.cancel));
    assert(!Intersects(layout.apply, layout.cancel));
    for (std::size_t index = 0; index < layout.actions.size(); ++index)
    {
        assert(contained(layout.actions[index]));
        assert(!Intersects(layout.actions[index], layout.list));
        assert(!Intersects(layout.actions[index], layout.name));
        assert(!Intersects(layout.actions[index], layout.status));
        assert(!Intersects(layout.actions[index], layout.apply));
        assert(!Intersects(layout.actions[index], layout.cancel));
        for (std::size_t other = index + 1; other < layout.actions.size(); ++other)
            assert(!Intersects(layout.actions[index], layout.actions[other]));
    }
}
}

int main()
{
    using namespace Application;
    using namespace Standalone::DatasetManagerPresentation;
    DatasetRegistry registry;
    const DatasetId patients{"patients"}, measurements{"measurements"};
    assert(registry.Create({patients, L"Patients", 1, Dataset(1), {}}).Succeeded());
    assert(registry.Create({measurements, L"Measurements", 1, Dataset(2), {}}).Succeeded());
    assert(registry.ActiveId() == patients);

    // Selection is independent of the active dataset and is restored by ID,
    // not by a stale list index.
    assert(ResolveSelection(registry.OrderedIds(), measurements,
        registry.ActiveId()) == measurements);
    assert(registry.Rename(measurements, L"Measurements 2026").Succeeded());
    assert(ResolveSelection(registry.OrderedIds(), measurements,
        registry.ActiveId()) == measurements);
    assert(registry.Duplicate(measurements, {"measurements.copy"},
        L"Measurements Copy").Succeeded());
    assert(ResolveSelection(registry.OrderedIds(), measurements,
        registry.ActiveId()) == measurements);
    assert(registry.SetActive(measurements).Succeeded());
    assert(ResolveSelection(registry.OrderedIds(), patients,
        registry.ActiveId()) == patients);
    assert(registry.Remove(patients).Succeeded());
    assert(ResolveSelection(registry.OrderedIds(), patients,
        registry.ActiveId()) == measurements);

    assert(SuggestedDisplayName(std::filesystem::path(L"Patients.csv")) ==
        L"Patients");
    assert(SuggestedDisplayName(std::filesystem::path(L"Measurements.tsv")) ==
        L"Measurements");
    assert(UniqueDisplayName(registry, L"Measurements 2026") ==
        L"Measurements 2026 (2)");
    assert(UniqueDisplayName(registry, L"measurements 2026") ==
        L"measurements 2026 (2)");

    VerifyLayout(96);
    VerifyLayout(120);
    VerifyLayout(144);
}
