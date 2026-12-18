#include "Application/DatasetRegistry.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataImportModel.h"
#include "DataTransformationPipeline.h"
#include "DatasetInspection.h"
#include "Application/DatasetTextCleanup.h"
#include "DataViewPresentation.h"

#include <cassert>
#include <cmath>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif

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
#ifdef _MSC_VER
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    {
        auto input=Sample();input.rows[1].cells[1].status=DatasetCellStatus::Undefined;
        input.rows[1].cells[1].value=0;
        input.rows[2].cells[1]=DatasetCell::Invalid("raw");
        input.rows[3].cells[1]=DatasetCell::Missing();
        input.rows[4].cells[1].status=DatasetCellStatus::PositiveInfinity;
        input.rows[4].cells[1].value=0;
        auto clean=Base(TransformationStepKind::MissingValues,"drop.missing");
        clean.columnIds={"value"};clean.missingMethod=MissingValueMethod::DropRows;
        const auto kept=EvaluateTransformationPipeline(input,Pipeline({clean}));
        assert(kept.IsReady() && kept.dataset.rows.size()==4);
        assert(kept.dataset.rows[2].cells[1]==DatasetCell::Invalid("raw"));
        assert(kept.dataset.rows[3].cells[1].status==DatasetCellStatus::PositiveInfinity);
        input=Sample();input.rows[1].cells[1].status=DatasetCellStatus::Undefined;
        for(auto kind:{TransformationStepKind::FlagOutliers,TransformationStepKind::BinNumeric}){
            auto step=Base(kind,"nonfinite.category");step.columnIds={"value"};
            step.outputColumnId="classified";step.outputDisplayName="Classified";step.binEdges={0,100};
            const auto result=EvaluateTransformationPipeline(input,Pipeline({step}));
            assert(result.IsReady());
            assert(result.dataset.rows[1].cells[1].status==DatasetCellStatus::Undefined);
            assert(result.dataset.rows[1].cells.back().status==DatasetCellStatus::Invalid);
            assert(result.dataset.rows[1].cells.back().textValue=="<undefined>");
        }
    }

    {
        const auto imported=DataImport::BuildTypedDataset(DataImport::ParseDelimitedText(
            "ID,Age,Active,Date\n9007199254740993,20,true,2025-06-20\n9007199254740994,40,false,2025-06-21").table,
            {DataImport::HeaderMode::FirstRowHeader});
        assert(imported.Succeeded());const auto original=imported.dataset;
        auto scale=Base(TransformationStepKind::ScaleOffset,"scale.integer");
        scale.columnIds={"column.2"};scale.outputColumnId="scaled.age";
        scale.outputDisplayName="Scaled Age";scale.scale=2;scale.offset=1;
        const auto transformed=EvaluateTransformationPipeline(original,Pipeline({scale}));
        assert(transformed.IsReady());
        for(std::size_t row=0;row<original.rows.size();++row){
            assert(transformed.dataset.rows[row].stableId==original.rows[row].stableId);
            for(std::size_t c=0;c<original.columns.size();++c){
                assert(transformed.dataset.columns[c]==original.columns[c]);
                assert(transformed.dataset.rows[row].cells[c]==original.rows[row].cells[c]);}
            assert(transformed.dataset.rows[row].cells.back().value==(row==0?41:81));}
        assert(FormatDatasetCell(original.columns[0],original.rows[0].cells[0])=="9007199254740993");
        assert(FormatDatasetCell(original.columns[2],original.rows[1].cells[2])=="false");
        DatasetChartMapping mapping;mapping.mode=DatasetChartMappingMode::Explicit;
        mapping.yColumnId="column.2";
        assert(ResolveDatasetChartView(original,mapping).IsReady());
        mapping.yColumnId="column.1";
        assert(!ResolveDatasetChartView(original,mapping).IsReady());
        scale.columnIds={"column.1"};
        assert(!EvaluateTransformationPipeline(original,Pipeline({scale})).IsReady());
        assert(imported.dataset==original);
        DatasetOperationSpecification arithmetic;
        arithmetic.operationId="legacy.scale";arithmetic.outputColumnId="legacy.scaled";
        arithmetic.outputDisplayName="Legacy scaled";arithmetic.inputColumnIds={"column.2"};
        arithmetic.kind=DerivedColumnOperationKind::MultiplyConstant;arithmetic.constant=2;
        const auto legacy=DeriveDatasetColumn(original,arithmetic);
        assert(legacy.IsReady() && legacy.dataset.rows[1].cells.back().value==80);
        arithmetic.inputColumnIds={"column.1"};
        assert(!DeriveDatasetColumn(original,arithmetic).IsReady());
        auto filter=Base(TransformationStepKind::FilterRows,"filter.integer");
        DatasetFilterSpecification predicate;predicate.columnId="column.1";
        predicate.comparison=DatasetFilterComparison::Equal;
        assert(Application::ParseDatasetCellText(original.columns[0],"9007199254740993",false,predicate.operand).Succeeded());
        filter.filters={predicate};const auto filtered=EvaluateTransformationPipeline(original,Pipeline({filter}));
        assert(filtered.IsReady() && filtered.dataset.rows.size()==1 && filtered.dataset.rows[0].stableId==original.rows[0].stableId);
        filter.filters[0].operand=DatasetCell::Finite(9007199254740992.0);
        assert(!EvaluateTransformationPipeline(original,Pipeline({filter})).IsReady());
    }
    {
        TypedDataset input;
        input.columns={{"x","X",DatasetColumnRole::Value,DatasetValueType::Int64}};
        input.rows={{1,{DatasetCell::Integer(1)}},{2,{DatasetCell::Integer(2)}},{3,{DatasetCell::Integer(3)}}};
        auto step=Base(TransformationStepKind::CumulativeSum,"cumulative");
        step.columnIds={"x"};step.outputColumnId="result";step.outputDisplayName="Result";
        for(const auto kind:{TransformationStepKind::CumulativeSum,TransformationStepKind::CumulativeProduct,
            TransformationStepKind::ReverseCumulativeSum})
        {
            step.kind=kind;const auto result=EvaluateTransformationPipeline(input,Pipeline({step}));
            assert(result.IsReady() && result.dataset.columns.size()==2);
            assert(result.dataset.columns[1].valueType==DatasetValueType::Int64);
            const std::vector<std::int64_t> expected=kind==TransformationStepKind::CumulativeSum?
                std::vector<std::int64_t>{1,3,6}:kind==TransformationStepKind::CumulativeProduct?
                std::vector<std::int64_t>{1,2,6}:std::vector<std::int64_t>{6,5,3};
            for(std::size_t i=0;i<3;++i)
            {assert(result.dataset.rows[i].stableId==i+1);assert(result.dataset.rows[i].cells[1].IntegerValue()==expected[i]);}
            Application::DatasetRegistry persisted;
            assert(persisted.Create({DatasetId{"dataset.source"},L"Source",1,input,{}}).Succeeded());
            const auto pipeline=Pipeline({step});
            assert(persisted.UpsertPipeline(pipeline).Succeeded());
            Application::EditorStateSession session;
            assert(session.CommitDatasetRegistry(persisted,{}).Applied());
            Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"cumulative.persistence"}};
            std::vector<std::byte> encoded;
            assert(Application::ProjectSerializer::Encode(Application::CaptureBasicSDocument(session,workflow),encoded).IsSuccess());
            Application::BasicSDocumentSnapshot decoded;
            assert(Application::ProjectSerializer::Decode(encoded,decoded).IsSuccess());
            assert(decoded.datasets.ResolvePipeline(pipeline.stableId) &&
                *decoded.datasets.ResolvePipeline(pipeline.stableId)==pipeline);
            assert(decoded.datasets.Resolve(pipeline.outputDatasetId)->dataset==result.dataset);
        }
        input.rows[0].cells[0]=DatasetCell::Integer(9007199254740993LL);
        step.kind=TransformationStepKind::CumulativeSum;
        const auto exact=EvaluateTransformationPipeline(input,Pipeline({step}));
        assert(exact.IsReady() && exact.dataset.rows[2].cells[1].IntegerValue()==9007199254740998LL);
        input.rows[0].cells[0]=DatasetCell::Integer((std::numeric_limits<std::int64_t>::max)());
        assert(!EvaluateTransformationPipeline(input,Pipeline({step})).IsReady());
        input.rows[0].cells[0]=DatasetCell::Missing();
        assert(!EvaluateTransformationPipeline(input,Pipeline({step})).IsReady());
        assert(input.columns.size()==1);
        step.kind=TransformationStepKind::CumulativeProduct;
        input.rows[0].cells[0]=DatasetCell::Integer(-2);
        input.rows[1].cells[0]=DatasetCell::Integer(-3);
        input.rows[2].cells[0]=DatasetCell::Integer(0);
        auto product=EvaluateTransformationPipeline(input,Pipeline({step}));
        assert(product.IsReady() && product.dataset.rows[1].cells[1].IntegerValue()==6 &&
            product.dataset.rows[2].cells[1].IntegerValue()==0);
        input.rows[0].cells[0]=DatasetCell::Integer((std::numeric_limits<std::int64_t>::min)());
        input.rows[1].cells[0]=DatasetCell::Integer(-1);
        assert(!EvaluateTransformationPipeline(input,Pipeline({step})).IsReady());
        input.columns[0].valueType=DatasetValueType::Numeric;
        input.rows[0].cells[0]=DatasetCell::Finite(0.5);
        input.rows[1].cells[0]=DatasetCell::Finite(0.25);
        input.rows[2].cells[0]=DatasetCell::Finite(-0.125);
        step.kind=TransformationStepKind::ReverseCumulativeSum;
        const auto floating=EvaluateTransformationPipeline(input,Pipeline({step}));
        assert(floating.IsReady() && floating.dataset.rows[0].cells[1].value==0.625 &&
            floating.dataset.rows[1].cells[1].value==0.125 && floating.dataset.rows[2].cells[1].value==-0.125);
        input.rows[0].cells[0]=DatasetCell::Finite((std::numeric_limits<double>::max)());
        input.rows[1].cells[0]=input.rows[0].cells[0];
        assert(!EvaluateTransformationPipeline(input,Pipeline({step})).IsReady());
    }
    {
        TypedDataset exact;
        exact.columns={{"id","ID",DatasetColumnRole::Value,DatasetValueType::Int64}};
        exact.rows={{10,{DatasetCell::Integer(9007199254740993LL)}},
                    {20,{DatasetCell::Integer(9007199254740992LL)}}};
        auto sort=Base(TransformationStepKind::SortRows,"exact.sort");
        sort.sortKeys={{"id",SortDirection::Ascending,MissingSortOrder::Last}};
        const auto sorted=EvaluateTransformationPipeline(exact,Pipeline({sort}));
        assert(sorted.IsReady() && sorted.dataset.rows[0].stableId==20 &&
            sorted.dataset.rows[1].stableId==10);
        auto convert=Base(TransformationStepKind::ConvertType,"exact.text");
        convert.columnIds={"id"};convert.targetType=DatasetValueType::Textual;
        const auto text=EvaluateTransformationPipeline(exact,Pipeline({convert}));
        assert(text.IsReady() && text.dataset.rows[0].cells[0].textValue=="9007199254740993");
        convert.targetType=DatasetValueType::Numeric;
        assert(!EvaluateTransformationPipeline(text.dataset,Pipeline({convert})).IsReady());
    }
    const auto source=Sample();
    {
        auto levels=source;
        auto& col=levels.columns[2];
        col.valueType=DatasetValueType::Ordinal;
        col.categories={{"z","Low"},{"a","High"}};
        for(size_t i=0;i<levels.rows.size();++i)
            levels.rows[i].cells[2]=DatasetCell::Category(i%2?"a":"z");
        auto step=Base(TransformationStepKind::FilterRows,"step.ordered");
        step.filters={{"text",DatasetFilterComparison::Greater,DatasetCell::Category("z")}};
        auto compare=[&](bool ok){
            auto rows=FilterDatasetRows(levels,step.filters.front());
            auto transformed=EvaluateTransformationPipeline(levels,Pipeline({step}));
            assert(rows.IsReady()==ok && transformed.IsReady()==ok);
            if(!ok)return;
            assert(rows.sourceRowIds.size()==2 && transformed.dataset.rows.size()==2);
            for(size_t i=0;i<2;++i){
                assert(rows.sourceRowIds[i]==levels.rows[i*2+1].stableId);
                assert(transformed.dataset.rows[i].stableId==rows.sourceRowIds[i]);
            }
        };
        compare(true);
        // Schema 30 had no comparator stamp. Under lexical order nothing is > "z".
        auto old=Pipeline({step});
        auto historical=EvaluateTransformationPipeline(levels,old).dataset;
        historical.rows.EraseIf([](const auto&){return true;});
        Application::DatasetRegistry saved;
        assert(saved.Create({old.sourceDatasetId,L"Source",4,levels,{}}).Succeeded());
        assert(saved.Create({old.outputDatasetId,L"Historical",9,historical,{}}).Succeeded());
        assert(saved.RestorePipeline(old).Succeeded());
        auto roundTrip=[&](const Application::DatasetRegistry& records){
            Application::EditorStateSession session;
            assert(session.CommitDatasetRegistry(records,{}).Applied());
            Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"legacy.order"}};
            std::vector<std::byte> bytes;
            assert(Application::ProjectSerializer::EncodeCompatible(
                Application::CaptureBasicSDocument(session,workflow),30,bytes).IsSuccess());
            Application::BasicSDocumentSnapshot opened;
            assert(Application::ProjectSerializer::Decode(bytes,opened).IsSuccess());
            return opened.datasets;
        };
        auto loaded=roundTrip(saved);
        assert(loaded.Resolve(old.outputDatasetId)->revision==9);
        assert(loaded.Resolve(old.outputDatasetId)->dataset==historical);
        auto edit=levels;
        edit.rows[0].cells[2]=DatasetCell::Category("a");
        auto rejected=loaded.Replace(old.sourceDatasetId,4,edit);
        assert(rejected.status==Application::DatasetRegistryStatus::InvalidPipeline);
        assert(rejected.diagnostic.find(old.stableId)!=std::string::npos);
        assert(loaded.Resolve(old.sourceDatasetId)->revision==4);
        Application::EditorStateSession history;
        assert(history.CommitDatasetRegistry(loaded,{}).Applied());
        assert(loaded.UpsertPipeline(old).Succeeded());
        assert(loaded.Resolve(old.outputDatasetId)->revision==10);
        assert(loaded.Resolve(old.outputDatasetId)->dataset.rows.size()==2);
        assert(history.CommitDatasetRegistry(loaded,{}).Applied());
        assert(history.Undo() && history.Datasets().Resolve(old.outputDatasetId)->dataset==historical);
        assert(history.Redo() && history.Datasets().Resolve(old.outputDatasetId)->revision==10);
        auto approved=roundTrip(history.Datasets());
        assert(approved.Replace(old.sourceDatasetId,4,edit).Succeeded());
        assert(approved.Resolve(old.outputDatasetId)->dataset.rows.size()==3);
        assert(approved.Resolve(old.outputDatasetId)->revision==11);
        col.valueType=DatasetValueType::Categorical;
        compare(false);
        step.filters.front().comparison=DatasetFilterComparison::Equal;
        step.filters.front().operand=DatasetCell::Category("a");
        compare(true);
        step.filters.front().operand=DatasetCell::Category("unknown");
        compare(false);
    }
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

    {
        filter.filters.resize(1);
        sort.sortKeys[0].columnId="value";
        sort.columnIds={"value"};
        sort.sortKeys[0].direction=SortDirection::Descending;
        const auto view=EvaluateTransformationPipeline(source,Pipeline({filter,sort}));
        assert(view.IsReady() && view.dataset.rows.size()==3 && view.dataset.rows[0].stableId==30);
        Application::GridSelection selection;
        assert(selection.select({0,0,3,3}) && selection.select({1,0,3,2},true));
        const auto edited=Application::TrimDatasetText(view.dataset,{}, {},256u<<20,nullptr,
            &selection,Application::SelectionEdit::Clear);
        assert(edited.modifiedCells==5 && view.dataset.rows[0].cells[1].value==30);
        for(int i=0;i<3;i++){
            const auto& row=edited.dataset.rows[i];
            assert(row.stableId==view.dataset.rows[i].stableId && row.cells[2].status==DatasetCellStatus::Missing);
            assert((row.cells[1].status==DatasetCellStatus::Missing)==(row.stableId==30));
        }
        assert(source.rows[3].stableId==40 && source.rows[3].cells[1].value==50);
    }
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

    const auto patientsImport=DataImport::BuildTypedDataset(
        DataImport::ParseDelimitedText(
            "ID,Age,Group\nP01,45,A\nP02,52,A\nP03,38,B").table,
        {DataImport::HeaderMode::FirstRowHeader});
    const auto measurementsImport=DataImport::BuildTypedDataset(
        DataImport::ParseDelimitedText(
            "ID,Date,Value\nP01,2026-01-01,10\nP02,2026-01-01,30\n"
            "P03,2026-01-01,40\nP03,2026-01-02,40").table,
        {DataImport::HeaderMode::FirstRowHeader});
    assert(patientsImport.Succeeded()&&measurementsImport.Succeeded());
    auto patients=patientsImport.dataset;
    auto measurements=measurementsImport.dataset;
    patients.sourceId="dataset.patients";
    measurements.sourceId="dataset.measurements";
    auto join=Base(TransformationStepKind::JoinDatasets,"step.join");
    join.join.leftKeyColumnIds={"column.1"};
    join.join.rightKeyColumnIds={"column.1"};
    auto group=Base(TransformationStepKind::GroupAggregate,"step.group");
    group.grouping.groupColumnIds={"column.3"};
    group.grouping.aggregations={{GroupAggregationKind::Mean,
        "column.3.right","mean.value","Mean Value",
        MissingValuePolicy::Exclude}};
    TransformationPipeline multiStep{"pipeline.join.group",
        DatasetId{"dataset.patients"},DatasetId{"dataset.summary"},
        L"Patient summary",{join,group},DatasetId{"dataset.measurements"}};
    const auto joinedPrefix=EvaluateTransformationPipelinePrefix(
        patients,&measurements,multiStep,1);
    assert(joinedPrefix.IsReady()&&joinedPrefix.dataset.rows.size()==4&&
        joinedPrefix.dataset.columns.size()==6&&
        joinedPrefix.dataset.columns[5].id=="column.3.right"&&
        joinedPrefix.dataset.columns[5].displayName=="Value (right)");
    const auto grouped=EvaluateTransformationPipeline(
        patients,&measurements,multiStep);
    assert(grouped.IsReady()&&grouped.dataset.rows.size()==2&&
        grouped.dataset.columns[0].id=="column.3"&&
        grouped.dataset.columns[1].id=="mean.value"&&
        FormatDatasetCell(grouped.dataset.columns[0],
            grouped.dataset.rows[0].cells[0])=="A"&&
        std::fabs(grouped.dataset.rows[0].cells[1].value-20.0)<1e-10&&
        FormatDatasetCell(grouped.dataset.columns[0],
            grouped.dataset.rows[1].cells[0])=="B"&&
        std::fabs(grouped.dataset.rows[1].cells[1].value-40.0)<1e-10);
    auto disabledJoin=multiStep;
    disabledJoin.steps[0].enabled=false;
    assert(EvaluateTransformationPipelinePrefix(patients,&measurements,
        disabledJoin,1).IsReady());
    assert(!EvaluateTransformationPipeline(patients,&measurements,
        disabledJoin).IsReady());
    auto reordered=multiStep;
    std::swap(reordered.steps[0],reordered.steps[1]);
    assert(!EvaluateTransformationPipelinePrefix(patients,&measurements,
        reordered,1).IsReady());
    assert(!EvaluateTransformationPipelinePrefix(patients,&measurements,
        multiStep,3).IsReady());

    Application::DatasetRegistry pipelineRegistry;
    assert(pipelineRegistry.Create({DatasetId{"dataset.patients"},L"Patients",
        1,patients,{}}).Succeeded());
    assert(pipelineRegistry.Create({DatasetId{"dataset.measurements"},
        L"Measurements",1,measurements,{}}).Succeeded());
    assert(pipelineRegistry.UpsertPipeline(multiStep).Succeeded());
    Application::DatasetConsumerBindings pipelineBindings;
    pipelineBindings.mainChart=DatasetId{"dataset.summary"};
    Application::EditorStateSession pipelineSession;
    assert(pipelineSession.CommitDatasetRegistry(pipelineRegistry,
        pipelineBindings).Applied());
    assert(pipelineSession.Undo()&&pipelineSession.Datasets().Size()==0);
    assert(pipelineSession.Redo());
    const auto* restoredPipeline=pipelineSession.Datasets().ResolvePipeline(
        "pipeline.join.group");
    const auto* restoredSummary=pipelineSession.Datasets().Resolve(
        DatasetId{"dataset.summary"});
    assert(restoredPipeline&&*restoredPipeline==multiStep&&restoredSummary&&
        restoredSummary->dataset==grouped.dataset);
}
