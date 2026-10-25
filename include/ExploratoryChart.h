#pragma once

#include "Chart.h"
#include "DistributionFit.h"
#include "ResolvedChartPresentation.h"

#include <cstdint>
#include <string>
#include <vector>

struct ViolinPresentationGroup
{
    std::string identity;
    std::wstring label;
    std::vector<double> sampleY;
    std::vector<double> normalizedHalfWidth;
    double q1 = 0.0, median = 0.0, q3 = 0.0;
};

struct ViolinChartPresentation
{
    bool valid = false;
    std::vector<ViolinPresentationGroup> groups;
    double yMinimum = 0.0, yMaximum = 1.0;
    std::wstring diagnostic;
};

[[nodiscard]] ViolinChartPresentation BuildViolinPresentation(
    const DataModel::ResolvedChartPresentation& source,
    KernelDensityBandwidthMode bandwidthMode, double manualBandwidth,
    std::size_t segments = 96);

struct CorrelationChartCell
{
    bool valid = false;
    double coefficient = 0.0;
    std::size_t pairedCount = 0;
};
struct CorrelationChartPresentation
{
    bool valid = false;
    std::vector<std::wstring> labels;
    std::vector<CorrelationChartCell> cells;
    std::wstring diagnostic;
};
[[nodiscard]] CorrelationChartPresentation BuildCorrelationPresentation(
    const DataModel::ResolvedChartPresentation& source);

struct ErrorBarChartObservation
{
    double x = 0.0, central = 0.0, lower = 0.0, upper = 0.0;
    std::wstring label;
};
struct ErrorBarChartPresentation
{
    bool valid = false;
    std::vector<ErrorBarChartObservation> observations;
    std::wstring diagnostic;
};
[[nodiscard]] ErrorBarChartPresentation BuildErrorBarPresentation(
    const DataModel::ResolvedChartPresentation& source);

class ViolinChart final : public Chart
{
public:
    void SetPresentation(ViolinChartPresentation value);
    void SetStyle(Color fill, Color stroke, float width, float opacity,
        float strokeWidth = 1.2f);
protected: void DrawChart(ChartRenderer& renderer) override;
private:
    ViolinChartPresentation presentation_;
    Color fill_{0.18f, 0.45f, 0.86f, 0.55f}, stroke_{0.1f, 0.25f, 0.55f, 1.0f};
    float width_ = 0.72f;
    float strokeWidth_ = 1.2f;
};

class CorrelationMatrixChart final : public Chart
{
public: void SetPresentation(CorrelationChartPresentation value);
protected: void DrawChart(ChartRenderer& renderer) override;
private: CorrelationChartPresentation presentation_;
};

class ErrorBarChart final : public Chart
{
public:
    void SetPresentation(ErrorBarChartPresentation value);
    void SetStyle(Color color, float width, float capSize, float markerSize);
protected: void DrawChart(ChartRenderer& renderer) override;
private:
    ErrorBarChartPresentation presentation_;
    Color color_{0.18f, 0.45f, 0.86f, 1.0f};
    float width_ = 2.0f, capSize_ = 8.0f, markerSize_ = 4.0f;
};
