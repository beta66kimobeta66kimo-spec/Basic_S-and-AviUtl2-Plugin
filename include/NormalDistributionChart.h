#pragma once

#include "Chart.h"
#include "DistributionCurve.h"
#include "NormalDistribution.h"
#include "NormalDistributionPresentation.h"

class NormalDistributionChart final : public Chart
{
public:
    void SetParameters(const NormalDistributionParameters& value);
    void SetKernelDensityEstimate(const KernelDensityEstimateResult& value);
    void SetDistributionDisplayMode(DistributionDisplayMode value);
    void SetStyle(const NormalDistributionStyle& value);
    void SetKdeStyle(const KdeDistributionStyle& value);

protected:
    void DrawChart(ChartRenderer& renderer) override;

private:
    NormalDistributionParameters parameters;
    KernelDensityEstimateResult kdeEstimate;
    DistributionDisplayMode displayMode = DistributionDisplayMode::Normal;
    NormalDistributionStyle style;
    KdeDistributionStyle kdeStyle;
};
