#include "ChartGallery.h"
#include "BoxPlotStats.h"
#include "Standalone/StandaloneChartGalleryLayout.h"
#include "Standalone/StandalonePresentationLayout.h"

#include <cassert>
#include <array>
#include <set>

using namespace DataModel;

namespace
{
TypedDataset Dataset(std::size_t count=8)
{
    TypedDataset value;value.sourceId="gallery.dataset";
    value.columns={{"x","Year",DatasetColumnRole::IndependentVariable,
        DatasetValueType::Numeric},{"y","Value",DatasetColumnRole::DependentVariable,
        DatasetValueType::Numeric}};
    for(std::size_t index=0;index<count;++index)value.rows.push_back({index+1,
        {DatasetCell::Finite(2020.0+index),DatasetCell::Finite(index*2.0)}});
    value.originalObservationCount=count;return value;
}
}

int main()
{
    const auto descriptors=ChartGallery::Descriptors();
    std::set<ChartType> types;for(const auto& descriptor:descriptors)
        types.insert(descriptor.type);
    for(const auto& supported:kSupportedChartTypes)
        assert(types.contains(supported.type));
    std::set<ChartGallery::ThumbnailKind> thumbnails;
    for(const auto& descriptor:descriptors)
        thumbnails.insert(ChartGallery::ThumbnailFor(descriptor));
    assert(thumbnails.size()==descriptors.size());
    assert(ChartGallery::Filter(L"box",std::nullopt,false).size()==1);
    const auto distribution=ChartGallery::Filter(L"",
        ChartGallery::Category::Distribution,false);
    assert(std::any_of(distribution.begin(),distribution.end(),[](const auto* value)
        {return value->type==ChartType::BoxPlot;}));
    auto dataset=Dataset();DatasetChartMapping mapping;
    mapping.mode=DatasetChartMappingMode::Explicit;mapping.xColumnId="x";
    mapping.yColumnId="y";
    const auto* box=ChartGallery::Find(ChartType::BoxPlot);
    assert(box);
    const auto compatible=ChartGallery::InspectCompatibility(*box,&dataset,&mapping);
    assert(compatible.status==ChartGallery::CompatibilityStatus::Compatible);
    assert(compatible.source==ChartGallery::CompatibilitySource::TypedDataset);
    const auto legacy=ChartGallery::InspectCompatibility(*box,nullptr,nullptr);
    assert(legacy.source==ChartGallery::CompatibilitySource::Legacy);
    assert(legacy.status==ChartGallery::CompatibilityStatus::CompatibleWithWarnings);
    auto small=Dataset(3);
    assert(ChartGallery::InspectCompatibility(*box,&small,&mapping).status==
        ChartGallery::CompatibilityStatus::CompatibleWithWarnings);
    small.rows[0].cells[1]=DatasetCell::Missing();
    const auto missing=ChartGallery::InspectCompatibility(*box,&small,&mapping);
    assert(missing.excludedObservationCount==1);
    mapping.source=DatasetChartSource::GroupedAggregated;
    assert(ChartGallery::InspectCompatibility(*box,&dataset,&mapping).status==
        ChartGallery::CompatibilityStatus::Incompatible);
    mapping.source=DatasetChartSource::Original;

    const auto tukey=CalculateBoxPlotStats({1,2,3,4,5,100},
        BoxWhiskerMode::Iqr15,1.5f);
    assert(tukey.upperWhisker==5&&tukey.outliers==std::vector<float>{100});
    const auto permissive=CalculateBoxPlotStats({1,2,3,4,5,100},
        BoxWhiskerMode::Iqr15,100.0f);
    assert(permissive.upperWhisker==100&&permissive.outliers.empty());
    const auto strict=CalculateBoxPlotStats({1,2,3,4,5,9},
        BoxWhiskerMode::Iqr15,0.0f);
    assert(strict.lowerWhisker==strict.q1&&strict.upperWhisker==strict.q3);

    using namespace Standalone::ChartGalleryLayout;
    for(const int dpi:{96,120,144,192})
    {
        const auto narrow=CalculateGridMetrics(Scale(320,dpi),descriptors.size(),dpi);
        const auto normal=CalculateGridMetrics(Scale(620,dpi),descriptors.size(),dpi);
        assert(narrow.columns>=1&&narrow.columns<=2);
        assert(normal.columns>=2&&normal.columns<=3);
        assert(narrow.cardWidth>0&&normal.cardHeight>0);
        for(std::size_t index=1;index<descriptors.size();++index)
        {
            const auto previous=CardRectangle(normal,index-1,0);
            const auto current=CardRectangle(normal,index,0);
            assert(previous.x!=current.x||previous.y!=current.y);
        }
        assert(normal.contentHeight>0);
        const int inset=Scale(8,dpi);
        const auto first=ViewportCardRectangle(normal,0,0,inset);
        const auto firstScrolled=ViewportCardRectangle(normal,0,Scale(17,dpi),inset);
        assert(first.x==inset&&first.y==inset);
        assert(firstScrolled.y==inset-Scale(17,dpi));
        assert(ViewportContentHeight(normal,inset)==normal.contentHeight+inset*2);
        for(std::size_t index=0;index<descriptors.size();++index)
        {
            const auto card=ViewportCardRectangle(normal,index,0,inset);
            const auto thumbnail=ThumbnailRectangle(card,dpi);
            assert(thumbnail.HasPositiveArea()&&Contains(card,thumbnail));
            assert(thumbnail.Bottom()<card.Bottom());
        }

        const auto sideBySide=CalculateBodyMetrics(Scale(900,dpi),Scale(500,dpi),dpi);
        assert(!sideBySide.stacked);
        assert(sideBySide.grid.width>sideBySide.details.width);
        assert(sideBySide.grid.Right()<sideBySide.details.x);
        const auto stacked=CalculateBodyMetrics(Scale(620,dpi),Scale(500,dpi),dpi);
        assert(stacked.stacked);
        assert(stacked.grid.width==stacked.details.width);
        assert(stacked.grid.Bottom()<stacked.details.y);
    }
    std::array<int,7> measured{34,18,42,0,66,0,31};
    std::array<DetailSection,7> sections{};
    const auto details=CalculateDetailMetrics(measured,12,8,sections);
    assert(details.visibleSectionCount==5);
    assert(sections[3].height==0&&sections[5].height==0);
    assert(sections[2].y>sections[1].y);
    assert(details.contentHeight==12+34+8+18+8+42+8+66+8+31+12);
    std::array<int,3> emptyOptional{30,0,0};
    std::array<DetailSection,3> compactSections{};
    const auto compact=CalculateDetailMetrics(emptyOptional,10,6,compactSections);
    assert(compact.visibleSectionCount==1);
    assert(compact.contentHeight==50);
    using Standalone::PresentationLayout::FormatNumber;
    assert(FormatNumber(20.0)==L"20");
    assert(FormatNumber(13.0)==L"13");
    assert(FormatNumber(1.5)==L"1.5");
    assert(FormatNumber(.45)==L"0.45");
    assert(FormatNumber(-0.0)==L"0");
}
