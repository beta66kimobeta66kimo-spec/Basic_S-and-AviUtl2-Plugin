#include "DatasetStatistics.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
using namespace DataModel;

TypedDataset MakeDataset()
{
    TypedDataset dataset;
    dataset.sourceId = "sales";
    dataset.columns = {
        {"year", "Year", DatasetColumnRole::IndependentVariable,
            DatasetValueType::Ordinal, std::nullopt,
            {{"2024", "2024"}, {"2025", "2025"}}},
        {"sales", "Sales", DatasetColumnRole::Value,
            DatasetValueType::Numeric},
        {"cost", "Cost", DatasetColumnRole::Value,
            DatasetValueType::Numeric},
        {"region", "Region", DatasetColumnRole::Parameter,
            DatasetValueType::Categorical, std::nullopt,
            {{"north", "North"}, {"south", "South"}}}
    };
    dataset.rows = {
        {1, {DatasetCell::Category("2024"), DatasetCell::Finite(120),
            DatasetCell::Finite(20), DatasetCell::Category("north")}},
        {2, {DatasetCell::Category("2024"), DatasetCell::Finite(95),
            DatasetCell::Finite(15), DatasetCell::Category("south")}},
        {3, {DatasetCell::Category("2024"), DatasetCell::Finite(80),
            DatasetCell::Finite(0), DatasetCell::Category("north")}},
        {4, {DatasetCell::Category("2025"), DatasetCell::Finite(150),
            DatasetCell::Finite(50), DatasetCell::Category("south")}},
        {5, {DatasetCell::Category("2025"), DatasetCell::Finite(110),
            DatasetCell::Missing(), DatasetCell::Category("north")}}
    };
    return dataset;
}

bool Near(double left, double right, double tolerance = 1e-10)
{ return std::abs(left - right) <= tolerance; }
}

int main()
{
    {
        DataModel::TypedDataset data;
        data.columns={{"x","X",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Numeric}};
        for(std::uint64_t i=1;i<=4;++i)data.rows.push_back({i,{DataModel::DatasetCell::Finite(1e12+double(i))}});
        const auto stable=DataModel::ComputeDescriptiveStatistics(data,"x");
        assert(stable.IsReady() && stable.mean==1e12+2.5);
        assert(std::abs(*stable.populationVariance-1.25)<1e-12);
        assert(std::abs(*stable.sampleVariance-5.0/3.0)<1e-12);
        data.rows.push_back({5,{DataModel::DatasetCell::Invalid("invalid")}});
        data.rows.push_back({6,{DataModel::DatasetCell::Missing()}});
        const auto statuses=DataModel::ComputeDescriptiveStatistics(data,"x");
        assert(statuses.invalidCount==1 && statuses.missingCount==1 && statuses.validCount==4);
        for(std::uint64_t i=7;i<1024;++i)data.rows.push_back({i,{DataModel::DatasetCell::Finite(double(i))}});
        bool cancel=false;std::size_t progressed=0;
        DataModel::StatisticsExecutionControl execution;
        execution.cancelled=[&]{return cancel;};
        execution.progress=[&](std::size_t count,std::size_t){progressed=count;if(count>=256)cancel=true;};
        const auto interrupted=DataModel::ComputeDescriptiveStatistics(data,"x",{},
            DataModel::MissingValuePolicy::Exclude,nullptr,&execution);
        assert(progressed>=256 && interrupted.status==DataModel::StatisticalStatus::Cancelled);
        assert(!interrupted.IsReady() && interrupted.validCount==0);
        data.rows={{1,{DataModel::DatasetCell::Finite(1e308)}},
                   {2,{DataModel::DatasetCell::Finite(-1e308)}}};
        const auto overflow=DataModel::ComputeDescriptiveStatistics(data,"x");
        assert(!overflow.IsReady() && overflow.status==DataModel::StatisticalStatus::InvalidParameter &&
            !overflow.diagnostic.empty());
        data.columns[0].valueType=DataModel::DatasetValueType::Int64;
        data.rows={{1,{DataModel::DatasetCell::Integer(1)}},{2,{DataModel::DatasetCell::Integer(3)}}};
        const auto integers=DataModel::ComputeDescriptiveStatistics(data,"x");
        assert(integers.IsReady() && integers.mean==2 && *integers.sampleVariance==2);
        data.rows[0].cells[0]=DataModel::DatasetCell::Integer(9007199254740993LL);
        assert(DataModel::ComputeDescriptiveStatistics(data,"x").status==DataModel::StatisticalStatus::IncompatibleType);
        assert(data.rows[0].cells[0].IntegerValue()==9007199254740993LL);
    }
    using namespace DataModel;
    const auto dataset = MakeDataset();
    assert(dataset.IsValid());

    const auto statistics = ComputeDescriptiveStatistics(dataset, "sales",
        {0.0, 0.25, 0.5, 0.75, 1.0});
    assert(statistics.IsReady());
    assert(statistics.count == 5 && statistics.validCount == 5);
    assert(statistics.missingCount == 0 && statistics.nonFiniteCount == 0);
    assert(Near(statistics.sum, 555.0));
    assert(Near(statistics.mean, 111.0));
    assert(Near(statistics.median, 110.0));
    assert(Near(statistics.minimum, 80.0));
    assert(Near(statistics.maximum, 150.0));
    assert(statistics.quantiles == std::vector<double>({80, 95, 110, 120, 150}));
    assert(Near(*statistics.populationVariance, 564.0));
    assert(Near(*statistics.sampleVariance, 705.0));

    // Large offsets retain the small variance rather than losing it through
    // E[x^2]-E[x]^2 cancellation.
    auto stable = dataset;
    for (std::size_t index = 0; index < stable.rows.size(); ++index)
        stable.rows[index].cells[1] = DatasetCell::Finite(
            1.0e12 + static_cast<double>(index));
    const auto stableStats = ComputeDescriptiveStatistics(stable, "sales");
    assert(stableStats.IsReady());
    assert(Near(*stableStats.populationVariance, 2.0));

    auto missing = dataset;
    missing.rows[1].cells[1] = DatasetCell::Missing();
    missing.rows[2].cells[1].status = DatasetCellStatus::PositiveInfinity;
    const auto excluded = ComputeDescriptiveStatistics(missing, "sales");
    assert(excluded.IsReady() && excluded.validCount == 3);
    assert(excluded.missingCount == 1 && excluded.nonFiniteCount == 1);
    assert(!ComputeDescriptiveStatistics(missing, "sales", {},
        MissingValuePolicy::Fail).IsReady());

    auto singleton = dataset;
    singleton.rows.resize(1);
    const auto one = ComputeDescriptiveStatistics(singleton, "sales");
    assert(one.IsReady() && one.populationVariance == 0.0);
    assert(!one.sampleVariance && !one.sampleStandardDeviation);

    const auto filtered = FilterDatasetRows(dataset,
        {"sales", DatasetFilterComparison::GreaterOrEqual,
            DatasetCell::Finite(110)});
    assert(filtered.IsReady());
    assert(filtered.sourceRowIds == std::vector<std::uint64_t>({1, 4, 5}));
    const auto missingFilter = FilterDatasetRows(missing,
        {"sales", DatasetFilterComparison::IsMissing, {}});
    assert(missingFilter.sourceRowIds == std::vector<std::uint64_t>({2, 3}));
    const auto notEqual = FilterDatasetRows(missing,
        {"sales", DatasetFilterComparison::NotEqual,
            DatasetCell::Finite(120)});
    assert(notEqual.sourceRowIds == std::vector<std::uint64_t>({4, 5}));
    assert(!FilterDatasetRows(dataset,
        {"sales", DatasetFilterComparison::Equal,
            DatasetCell::Text("120")}).IsReady());

    const auto sums = AggregateDatasetGroups(dataset,
        {"year", "sales", DatasetAggregationKind::Sum});
    assert(sums.IsReady() && sums.groups.size() == 2);
    assert(sums.groups[0].sourceRowIds ==
        std::vector<std::uint64_t>({1, 2, 3}));
    assert(Near(sums.groups[0].value.value, 295.0));
    assert(Near(sums.groups[1].value.value, 260.0));
    const auto means = AggregateDatasetGroups(dataset,
        {"year", "sales", DatasetAggregationKind::Mean});
    assert(Near(means.groups[0].value.value, 295.0 / 3.0));
    assert(Near(means.groups[1].value.value, 130.0));
    auto reordered = dataset;
    std::swap(reordered.rows.front(), reordered.rows.back());
    const auto ordinalGroups = AggregateDatasetGroups(reordered,
        {"year", "sales", DatasetAggregationKind::Count});
    assert(ordinalGroups.groups.size() == 2 &&
        ordinalGroups.groups[0].key.textValue == "2024" &&
        ordinalGroups.groups[1].key.textValue == "2025");

    DatasetOperationSpecification centeredSpec{"op.center", 
        DerivedColumnOperationKind::MeanCenter, {"sales"}, 0.0,
        MissingValuePolicy::Exclude, "sales.centered", "Centered Sales"};
    const auto centered = DeriveDatasetColumn(dataset, centeredSpec);
    assert(centered.IsReady() && centered.dataset.columns.size() == 5);
    assert(Near(centered.dataset.rows[0].cells.back().value, 9.0));
    assert(Near(centered.dataset.rows[2].cells.back().value, -31.0));
    assert(dataset.columns.size() == 4); // source is immutable
    assert(centered.dataset.origin == DatasetOrigin::Derived);
    assert(centered.dataset.lineage.back().transformationId == "op.center");

    DatasetOperationSpecification division{"op.margin",
        DerivedColumnOperationKind::DivideColumns, {"sales", "cost"}, 0.0,
        MissingValuePolicy::Exclude, "margin", "Sales / Cost"};
    const auto divided = DeriveDatasetColumn(dataset, division);
    assert(divided.IsReady());
    assert(divided.dataset.rows[0].cells.back().HasFiniteValue());
    assert(divided.dataset.rows[2].cells.back().status ==
        DatasetCellStatus::Undefined); // division by zero is not valid infinity
    assert(divided.dataset.rows[4].cells.back().status ==
        DatasetCellStatus::Missing);

    auto collision = centeredSpec;
    collision.outputColumnId = "sales";
    assert(!DeriveDatasetColumn(dataset, collision).IsReady());

    {
        TypedDataset exact;
        exact.columns={{"id","ID",DatasetColumnRole::Value,DatasetValueType::Int64},
            {"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric}};
        exact.rows={{1,{DatasetCell::Integer(9007199254740992LL),DatasetCell::Finite(2)}},
                    {2,{DatasetCell::Integer(9007199254740993LL),DatasetCell::Finite(3)}}};
        const auto grouped=AggregateDatasetGroups(exact,{"id","value",DatasetAggregationKind::Mean,false});
        const auto selected=FilterDatasetRows(exact,{"id",DatasetFilterComparison::Greater,
            DatasetCell::Integer(9007199254740992LL)});
        assert(selected.IsReady() && selected.sourceRowIds==std::vector<std::uint64_t>{2});
        exact.rows.push_back({3,{DatasetCell::Invalid("bad"),DatasetCell::Finite(4)}});
        const auto notEqual=FilterDatasetRows(exact,{"id",DatasetFilterComparison::NotEqual,
            DatasetCell::Integer(9007199254740992LL)});
        assert(notEqual.IsReady() && notEqual.sourceRowIds==std::vector<std::uint64_t>{2});
        assert(grouped.IsReady() && grouped.groups.size()==2);
        assert(grouped.groups[0].stableIdentity!=grouped.groups[1].stableIdentity);
        assert(grouped.groups[0].displayLabel!=grouped.groups[1].displayLabel);
        for(const auto& group:grouped.groups)
        {
            assert(group.sourceRowIds.size()==1);
            assert(group.value.value==(group.sourceRowIds[0]==1?2:3));
        }
    }
    std::cout << "Dataset statistics tests passed\n";
}
