#pragma once

#include "NumericAxis.h"
#include "XYDataModel.h"

#include <string>
#include <vector>

struct ExplicitXAxisTick
{
    double value = 0.0;
    double normalizedPosition = 0.0;
    std::string label;
};

struct ExplicitXAxisLayout
{
    DataModel::NumericXDomain dataDomain;
    NumericAxis::TickSet candidateTicks;
    std::vector<ExplicitXAxisTick> visibleTicks;
    bool valid = false;
};

// Formal Line/Scatter applicability. Ordinal and legacy paths remain owned by
// the pre-existing Axis/Grid behavior.
bool UsesExplicitNumericXAxis(bool hasDataSeries,
    DataModel::XLayoutMode mode) noexcept;

// Nice candidates come from NumericAxis. Spanning domains retain only values
// inside the actual data domain and use the shared actual-X normalization.
// All-equal domains expose one centered tick at the shared value.
ExplicitXAxisLayout BuildVisibleExplicitXTicks(
    const DataModel::NumericXDomain& dataDomain, int targetTickCount = 6);
