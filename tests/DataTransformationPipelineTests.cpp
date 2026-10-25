#include "Application/DatasetRegistry.h"
#include "DataTransformationPipeline.h"

#include <cassert>
#include <cmath>

using namespace DataModel;

namespace
{
TypedDataset Sample()
{
    TypedDataset dataset;
    dataset.sourceId="dataset.source";
    dataset.originalObservationCount=5;
    dataset.columns={
        {"id","Id",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
        {"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric},
        {"text","Text",DatasetColumnRole::Value,DatasetValueType::Textual}};
    dataset.rows={
        {10,{DatasetCell::Finite(2),DatasetCell::Finite(10),DatasetCell::Text("1.5")},{"raw","",""}},
        {20,{DatasetCell::Finite(1),DatasetCell::Missing(),DatasetCell::Text("2.5")},{"raw","",""}},
        {30,{DatasetCell::Finite(2),DatasetCell::Finite(30),DatasetCell::Text("3.5")},{"raw","",""}},
        {40,{DatasetCell::Finite(3),DatasetCell::Finite(50),DatasetCell::Text("4.5")},{"raw","",""}},
        {50,{DatasetCell::Finite(2),DatasetCell::Finite(10),DatasetCell::Text("bad")},{"raw","",""}}};
    assert(dataset.IsValid());return dataset;
}

TransformationPipeline Pipeline(std::vector<TransformationStep> steps)
{
    return {"pipeline.clean",DatasetId{"dataset.source"},
        DatasetId{"dataset.derived"},L"Derived",std::move(steps)};
}

TransformationStep Base(TransformationStepKind kind,std::string id)
{TransformationStep step;step.kind=kind;step.stableId=std::move(id);return step;}
}

int main()
{
    const auto source=Sample();
    const auto identity=EvaluateTransformationPipeline(source,Pipeline({}));
    assert(identity.IsReady()&&identity.dataset.rows==source.rows&&
        identity.dataset.columns==source.columns&&identity.outputRows==source.rows.size());
    auto impute=Base(TransformationStepKind::MissingValues,"step.impute");
    impute.columnIds={"value"};impute.missingMethod=MissingValueMethod::ReplaceMean;
    auto scale=Base(TransformationStepKind::ScaleOffset,"step.scale");
    scale.columnIds={"value"};scale.outputColumnId="scaled";
    scale.outputDisplayName="Scaled";scale.scale=2;scale.offset=1;
    const auto definition=Pipeline({impute,scale});
    const auto first=EvaluateTransformationPipeline(source,definition);
    const auto second=EvaluateTransformationPipeline(source,definition);
    assert(first.IsReady()&&first.dataset==second.dataset);
    assert(source.rows[1].cells[1].status==DatasetCellStatus::Missing);
    assert(first.dataset.rows[1].cells[1].value==25.0);
    assert(first.dataset.rows[0].cells.back().value==21.0);
    assert(first.dataset.rows[0].stableId==10&&first.dataset.origin==DatasetOrigin::Derived);
    assert(first.dataset.lineage.back().transformationId=="pipeline.clean");

    auto drop=Base(TransformationStepKind::MissingValues,"step.drop");
    drop.columnIds={"value"};drop.missingMethod=MissingValueMethod::DropRows;
    const auto dropped=EvaluateTransformationPipeline(source,Pipeline({drop}));
    assert(dropped.IsReady()&&dropped.dataset.rows.size()==4);
    assert(dropped.dataset.rows[1].stableId==30);

    auto filter=Base(TransformationStepKind::FilterRows,"step.filter");
    filter.filters={{"id",DatasetFilterComparison::Equal,DatasetCell::Finite(2)},
        {"value",DatasetFilterComparison::Greater,DatasetCell::Finite(20)}};
    filter.filterCombination=FilterCombination::All;
    const auto filtered=EvaluateTransformationPipeline(source,Pipeline({filter}));
    assert(filtered.IsReady()&&filtered.dataset.rows.size()==1&&
        filtered.dataset.rows.front().stableId==30);

    auto sort=Base(TransformationStepKind::SortRows,"step.sort");
    sort.columnIds={"id"};sort.sortKeys={{"id",SortDirection::Ascending,
        MissingSortOrder::Last}};
    const auto sorted=EvaluateTransformationPipeline(source,Pipeline({sort}));
    assert(sorted.IsReady()&&sorted.dataset.rows[0].stableId==20&&
        sorted.dataset.rows[1].stableId==10&&sorted.dataset.rows[2].stableId==30);

    auto duplicate=Base(TransformationStepKind::RemoveDuplicates,"step.duplicates");
    duplicate.columnIds={"id","value"};duplicate.duplicateKeep=DuplicateKeep::First;
    const auto unique=EvaluateTransformationPipeline(source,Pipeline({duplicate}));
    assert(unique.IsReady()&&unique.dataset.rows.size()==4&&
        unique.dataset.rows[0].stableId==10);

    auto z=Base(TransformationStepKind::ZScore,"step.z");z.columnIds={"value"};
    z.outputColumnId="z";z.outputDisplayName="Z";
    const auto population=EvaluateTransformationPipeline(source,Pipeline({z}));
    z.standardDeviation=StandardDeviationConvention::Sample;
    const auto sample=EvaluateTransformationPipeline(source,Pipeline({z}));
    assert(population.IsReady()&&sample.IsReady());
    assert(std::fabs(population.dataset.rows[0].cells.back().value-
        sample.dataset.rows[0].cells.back().value)>1e-3);

    auto minmax=Base(TransformationStepKind::MinMax,"step.minmax");
    minmax.columnIds={"value"};minmax.outputColumnId="normalized";
    minmax.outputDisplayName="Normalized";minmax.outputMinimum=-1;minmax.outputMaximum=1;
    const auto normalized=EvaluateTransformationPipeline(source,Pipeline({minmax}));
    assert(normalized.IsReady()&&normalized.dataset.rows[0].cells.back().value==-1);

    auto logarithm=Base(TransformationStepKind::Logarithm,"step.log");
    logarithm.columnIds={"value"};logarithm.outputColumnId="log";
    logarithm.outputDisplayName="Log";
    auto invalidSource=source;invalidSource.rows[0].cells[1]=DatasetCell::Finite(0);
    assert(!EvaluateTransformationPipeline(invalidSource,Pipeline({logarithm})).IsReady());

    auto calculated=Base(TransformationStepKind::CalculatedColumn,"step.calc");
    calculated.outputColumnId="calculated";calculated.outputDisplayName="Calculated";
    calculated.expression="(value + 2) * id";
    const auto calculation=EvaluateTransformationPipeline(source,Pipeline({calculated}));
    assert(!calculation.IsReady()); // missing observation fails explicitly
    calculated.expression="value / 0";
    assert(!EvaluateTransformationPipeline(source,Pipeline({calculated})).IsReady());

    auto bin=Base(TransformationStepKind::BinNumeric,"step.bin");bin.columnIds={"value"};
    bin.outputColumnId="bin";bin.outputDisplayName="Bin";bin.binEdges={0,10,30,60};
    const auto binned=EvaluateTransformationPipeline(source,Pipeline({bin}));
    assert(binned.IsReady()&&binned.dataset.rows[0].cells.back().textValue=="bin.1"&&
        binned.dataset.rows[2].cells.back().textValue=="bin.2");

    auto conversion=Base(TransformationStepKind::ConvertType,"step.convert");
    conversion.columnIds={"text"};conversion.targetType=DatasetValueType::Numeric;
    assert(!EvaluateTransformationPipeline(source,Pipeline({conversion})).IsReady());
    auto convertible=source;convertible.rows.back().cells[2]=DatasetCell::Text("5.5");
    const auto converted=EvaluateTransformationPipeline(convertible,Pipeline({conversion}));
    assert(converted.IsReady()&&converted.dataset.rows.back().cells[2].value==5.5);

    auto outlier=Base(TransformationStepKind::FlagOutliers,"step.outlier");
    outlier.columnIds={"value"};outlier.outputColumnId="outlier";
    outlier.outputDisplayName="Outlier";outlier.outlierRule=OutlierRule::Iqr;
    outlier.threshold=1.5;
    const auto flagged=EvaluateTransformationPipeline(source,Pipeline({outlier}));
    assert(flagged.IsReady()&&flagged.dataset.columns.back().categories.size()==2);

    Application::DatasetRegistry registry;
    assert(registry.Create({DatasetId{"dataset.source"},L"Source",1,source,{}}).Succeeded());
    assert(registry.UpsertPipeline(definition).Succeeded());
    const auto* derived=registry.Resolve(DatasetId{"dataset.derived"});
    assert(derived&&derived->dataset.origin==DatasetOrigin::Derived);
    auto edited=source;edited.rows[0].cells[1]=DatasetCell::Finite(100);
    assert(registry.Replace(DatasetId{"dataset.source"},1,edited).Succeeded());
    derived=registry.Resolve(DatasetId{"dataset.derived"});
    assert(derived&&derived->dataset.rows[0].cells.back().value==201);
    assert(registry.Resolve(DatasetId{"dataset.source"})->dataset==edited);
    assert(registry.Pipelines().size()==1);

    auto downstream=Pipeline({});downstream.stableId="pipeline.downstream";
    downstream.sourceDatasetId=DatasetId{"dataset.derived"};
    downstream.outputDatasetId=DatasetId{"dataset.final"};
    assert(registry.UpsertPipeline(downstream).Succeeded());
    auto cycle=definition;cycle.sourceDatasetId=DatasetId{"dataset.final"};
    assert(registry.UpsertPipeline(cycle).status==
        Application::DatasetRegistryStatus::DependencyCycle);
    assert(registry.ResolvePipeline("pipeline.clean")->sourceDatasetId==
        DatasetId{"dataset.source"});
}
