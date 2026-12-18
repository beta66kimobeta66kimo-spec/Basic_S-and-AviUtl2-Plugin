#pragma once

#include "Axis.h"
#include "Chart.h"
#include "Grid.h"
#include "MarkerRenderer.h"
#include "NumericYAxis.h"
#include "ResolvedChartPresentation.h"
#include "Scale.h"
#include "VisibleRange.h"

#include <memory>
#include <string>
#include <vector>

enum class MultiSeriesChartKind { Bar, Line, Scatter, Area, StackedArea };
enum class MultiSeriesLegendPosition { Automatic, Top, Bottom, Left, Right, Hidden };

struct MultiSeriesVisualStyle
{
    std::string stableSeriesIdentity;
    Color strokeColor = Colors::White;
    float strokeWidth = 2.0f;
    int strokePattern = 0;
    Color fillColor = Colors::White;
    float fillOpacity = .45f;
    MarkerShape markerShape = MarkerShape::Circle;
    float markerSize = 5.0f;
    bool visible = true;
};

// Legend Auto follows chart-background contrast. Selecting a custom Axis
// Label Color is the existing shared text-color authority and also provides
// the configurable legend color; no parallel color state is introduced.
[[nodiscard]] std::uint32_t ResolveMultiSeriesLegendTextColor(
    const Color& background, const AxisPresentationStyle& axis) noexcept;

// Existing Chart/ChartRenderer based consumer for the transient Dataset
// presentation. It is deliberately not a second renderer or state authority.
class MultiSeriesChart final : public Chart
{
public:
    explicit MultiSeriesChart(MultiSeriesChartKind kind);

    void SetPresentation(DataModel::ResolvedChartPresentation presentation,
        std::vector<Color> colors);
    void SetMarker(MarkerShape shape, float size, bool visible);
    void SetInteractiveDetail(bool enabled) noexcept { interactiveDetail_=enabled; }
    void SetLineWidth(float width);
    void SetAreaStyle(float fillOpacity, float strokeOpacity,
        float strokeWidth);
    void SetBarSpacing(float spacing);
    void SetSeriesStyles(std::vector<MultiSeriesVisualStyle> styles);
    void SetLegendStyle(MultiSeriesLegendPosition position,
        float textSize, float swatchSize);
    void SetHeading(std::wstring title, std::wstring subtitle,
        float titleSize, float subtitleSize, std::uint32_t titleColor,
        std::uint32_t subtitleColor, float outerPadding);
    [[nodiscard]] const std::vector<MultiSeriesVisualStyle>& GetSeriesStyles()
        const noexcept { return seriesStyles_; }
    [[nodiscard]] MultiSeriesLegendPosition GetLegendPosition() const noexcept
        { return legendPosition_; }
    void SetPerSeriesMeanVisible(bool visible) noexcept
    { showPerSeriesMean_ = visible; }
    void SetPerSeriesRegressionVisible(bool visible) noexcept
    { showPerSeriesRegression_ = visible; }
    [[nodiscard]] bool IsLegendVisible() const noexcept
    {
        return legendPosition_ != MultiSeriesLegendPosition::Hidden &&
            presentation_.series.size() > 1 &&
            presentation_.resolvedMapping.legendMode !=
                DataModel::DatasetSemanticPresentationMode::Hidden;
    }

    // Read only after Draw has finalized text margins and numeric scales.
    std::optional<Rendering::VisibleRange> visibleRange;
    Rendering::RangeCounts rangeCounts;
    void SetVisibleRange(std::optional<Rendering::VisibleRange> r){
        if(r && ((kind_!=MultiSeriesChartKind::Line&&kind_!=MultiSeriesChartKind::Scatter)||
            presentation_.series.size()!=1||presentation_.categories.empty()||
            !presentation_.categories.front().numericX||showPerSeriesMean_||showPerSeriesRegression_))r.reset();
        if(visibleRange==r)return;
        visibleRange=r;rangeCounts={};
        if(!r)return;
        auto& values=presentation_.series.front().alignedValues;
        for(size_t i=0;i<values.size()&&i<presentation_.categories.size();++i){
            auto& x=presentation_.categories[i].numericX;
            if(!x||!std::isfinite(*x)){visibleRange.reset();return;}
            if(values[i].status==DataModel::ResolvedChartValueStatus::Finite)
                rangeCounts.account(*r,*x,values[i].value);
        }
    }
    struct NumericViewport {
        PlotArea plot;
        double lowX,highX;
        Scale y;
        float MapX(double x)const noexcept {
            return plot.x+float((x-lowX)/(highX-lowX))*plot.width;
        }
    };
    [[nodiscard]] std::optional<NumericViewport> ProbeAxes(
        const DataModel::DatasetChartMapping& binding)const noexcept {
        const auto& m=presentation_.resolvedMapping;
        if((kind_!=MultiSeriesChartKind::Line&&kind_!=MultiSeriesChartKind::Scatter)||
           !numericX_||!(xMinimum_<xMaximum_)||!(plotArea.width>0&&plotArea.height>0)||
           !(scale_.GetMinimum()<scale_.GetMaximum())||presentation_.series.size()!=1||
           m.xColumnId!=binding.xColumnId||m.yColumnId!=binding.yColumnId||
           m.source!=DataModel::DatasetChartSource::Original)return {};
        return NumericViewport{plotArea,xMinimum_,xMaximum_,scale_};
    }

    Grid& GetGrid() noexcept { return *grid_; }
    Axis& GetXAxis() noexcept { return *xAxis_; }
    Axis& GetYAxis() noexcept { return *yAxis_; }
    void SetGridVisible(bool value) { grid_->SetVisible(value); }
    void SetGridColor(const Color& value) { grid_->SetColor(value); }
    void SetGridRows(int value) { grid_->SetRows(value); }
    void SetGridColumns(int value) { grid_->SetColumns(value); }
    void SetGridThickness(float value) { grid_->SetThickness(value); }
    void SetGridOpacity(int value) { grid_->SetOpacity(value); }

protected:
    void LayoutComponents() override;
    void PrepareAxisTextLayout(ChartRenderer& renderer) override;
    void DrawChart(ChartRenderer& renderer) override;

private:
    float CategoryX(std::size_t index) const noexcept;
    float NumericX(double value) const noexcept;
    void DrawLegend(ChartRenderer& renderer) const;
    void DrawHeading(ChartRenderer& renderer) const;
    [[nodiscard]] const MultiSeriesVisualStyle* StyleFor(
        const DataModel::ChartSeriesPresentation& series) const noexcept;

    MultiSeriesChartKind kind_;
    DataModel::ResolvedChartPresentation presentation_;
    std::vector<Color> colors_;
    std::vector<MultiSeriesVisualStyle> seriesStyles_;
    Scale scale_;
    NumericYAxisLayout yLayout_;
    std::shared_ptr<Grid> grid_;
    std::shared_ptr<Axis> xAxis_;
    std::shared_ptr<Axis> yAxis_;
    MarkerShape markerShape_ = MarkerShape::Circle;
    bool interactiveDetail_=false;
    float markerSize_ = 5.0f;
    float lineWidth_ = 2.0f;
    float areaFillOpacity_ = .45f;
    float areaStrokeOpacity_ = 1.0f;
    float barSpacing_ = 4.0f;
    bool markerVisible_ = true;
    bool showPerSeriesMean_ = false;
    bool showPerSeriesRegression_ = false;
    bool numericX_ = false;
    double xMinimum_ = 0.0;
    double xMaximum_ = 1.0;
    float legendColumnWidth_ = 0.0f;
    std::size_t legendRowsPerColumn_ = 1;
    MultiSeriesLegendPosition legendPosition_ = MultiSeriesLegendPosition::Automatic;
    float legendTextSize_ = 12.0f;
    float legendSwatchSize_ = 12.0f;
    std::wstring title_, subtitle_;
    float titleSize_ = 20.0f, subtitleSize_ = 13.0f, outerPadding_ = 12.0f;
    std::uint32_t titleColor_ = 0x00FFFFFFu,
        subtitleColor_ = 0x00C8C8C8u;
};
