#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataImportModel.h"
#include "DataViewPresentation.h"
#include "DataTransformationPipeline.h"
#include <fstream>
#include <limits>
#include <iostream>
#include <stdexcept>
#include <chrono>

void Check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv){try{
    Check(argc==2,"Provide the user CSV path");
    std::ifstream file(argv[1],std::ios::binary);Check(bool(file),"Input unavailable");
    std::string bytes{std::istreambuf_iterator<char>(file),{}};
    const auto parsed=DataImport::ParseDelimitedText(bytes);Check(parsed.Succeeded(),"Parse");
    const auto imported=DataImport::BuildTypedDataset(parsed.table,{DataImport::HeaderMode::FirstRowHeader});
    Check(imported.Succeeded(),"Import");
    Check(imported.dataset.rows.size()==100000 && imported.dataset.columns.size()==12,"Wrong fixture dimensions");
    using namespace Application;using namespace DataModel;
    {
        TypedDataset wide;
        wide.sourceId="mixed";
        for(int i=0;i<128;++i)
            wide.columns.push_back({"c"+std::to_string(i),"Measure "+std::to_string(i),
                DatasetColumnRole::Value,DatasetValueType::Int64});
        wide.columns[2].valueType=DatasetValueType::Boolean;
        wide.columns[3].valueType=DatasetValueType::Numeric;
        wide.columns[4].valueType=DatasetValueType::Textual;
        for(int i=0;i<6;++i)
        {
            DatasetRow row;
            row.stableId=100+i;
            row.cells.assign(128,DatasetCell::Integer(i));
            row.cells[2]=DatasetCell::Boolean(i%2!=0);
            row.cells[3]=DatasetCell::Finite(i==0?std::numeric_limits<double>::infinity():i+.5);
            row.cells[4]=DatasetCell::Text("00042");
            row.cells[5]=DatasetCell::Integer(9007199254740993LL);
            if(i==1)row.cells[127]=DatasetCell::Missing();
            if(i==2)row.cells[127]=DatasetCell::Invalid("bad");
            wide.rows.push_back(std::move(row));
        }
        Check(wide.IsValid(),"Wide typed fixture");
        DatasetChartMapping map;map.mode=DatasetChartMappingMode::Explicit;
        map.xColumnId="c0";map.yColumnId="c127";map.additionalValueColumnIds={"c1"};
        const auto projected=ResolveDatasetChartView(wide,map);
        Check(projected.IsReady() && projected.series.size()==2 &&
            projected.series[0].alignedValues.size()==6 &&
            projected.series[0].alignedValues[5].sourceRowId==105,"Wide projection");
        map.additionalValueColumnIds={"c5"};
        Check(!ResolveDatasetChartView(wide,map).IsReady(),"Unsafe Int64 must block only selected values");
        map.additionalValueColumnIds.clear();
        map.seriesColumnId="c1";
        Check(ResolveDatasetChartView(wide,map).series.size()==6,"Integer partitions");
        map.seriesColumnId.clear();
        map.tabType=DatasetTabType::DataView;
        map.parallelPresentationMode=DatasetParallelPresentationMode::Tabbed;
        map.dataViewDimensionColumnId="c2";
        Check(ResolveDataViewPartitions(wide,map).partitions.size()==2,"Boolean partitions");
        std::cout<<"PASS: 128 columns, mixed types, unused infinity, missing/invalid, Int64, multi-value, group and Boolean tabs.\n";
    }
    DatasetRegistry registry;const DatasetId source{"integration.source"};
    Check(registry.Create({source,L"Imported",1,imported.dataset,{}}).Succeeded(),"Create");
    EditorStateSession session;Check(session.CommitDatasetRegistry(registry,{}).Applied(),"Unbound import");
    Check(!session.DatasetChart(),"Import must not create a chart");
    DatasetConsumerBindings bindings;bindings.mainChart=source;
    EditorStateSession::DatasetChartState chart;chart.dataset=imported.dataset;
    chart.mapping.mode=DatasetChartMappingMode::Explicit;
    chart.mapping.xColumnId="column.1";chart.mapping.yColumnId="column.4";
    Check(session.CommitDocument(session.State(),chart,session.Dashboard(),registry,bindings).Applied(),"Bind existing Int64 dataset");
    const auto original=registry.Capture(source);Check(original.has_value(),"Snapshot");
    DatasetTableDraft draft(*registry.Resolve(source));
    Check(draft.SetCell(0,3,"25").Succeeded(),"Edit Int64");
    Check(registry.Replace(*original,draft.Dataset()).Succeeded(),"Replace version");
    Check(session.CommitDocument(session.State(),session.DatasetChart(),session.Dashboard(),registry,bindings).Applied(),"Refresh bound snapshot");
    Check(session.DatasetChart()->dataset.rows[0].cells[3].IntegerValue()==25,"Chart snapshot stale");
    Check(original->Dataset()==imported.dataset,"Old snapshot changed");
    const auto view=ResolveDatasetChartView(session.DatasetChart()->dataset,chart.mapping);
    Check(view.IsReady(),"Int64 rendering");
    Check(view.series.size()==1 && view.series[0].alignedValues.size()==100000 &&
        view.series[0].alignedValues.front().value==25 &&
        view.series[0].alignedValues.front().sourceRowId==original->Dataset().rows[0].stableId,
        "Updated chart value or source identity");
    TransformationStep step;step.stableId="scale";step.kind=TransformationStepKind::ScaleOffset;
    step.columnIds={"column.4"};step.outputColumnId="age.scaled";step.outputDisplayName="Scaled Age";step.scale=2;step.offset=1;
    TransformationPipeline pipeline{"integration.pipeline",source,DatasetId{"integration.derived"},L"Derived",{step}};
    Check(registry.UpsertPipeline(pipeline).Succeeded(),"Transform");
    const auto& input=registry.Resolve(source)->dataset;
    const auto& output=registry.Resolve(pipeline.outputDatasetId)->dataset;
    Check(output.rows.size()==input.rows.size(),"Transform row count");
    for(std::size_t r=0;r<input.rows.size();++r){
        Check(output.rows[r].stableId==input.rows[r].stableId,"Row ID changed");
        for(std::size_t c=0;c<input.columns.size();++c){
            Check(output.columns[c]==input.columns[c],"Column metadata changed");
            Check(output.rows[r].cells[c]==input.rows[r].cells[c],"Original cell changed");}
        const auto& value=input.rows[r].cells[3];
        if(value.IntegerValue())Check(output.rows[r].cells.back().value==2*double(*value.IntegerValue())+1,"Incorrect transformed value");
        else Check(output.rows[r].cells.back().status==value.status,"Missing/Invalid status changed");
    }
    bindings.mainChart=pipeline.outputDatasetId;chart.dataset=output;chart.mapping.yColumnId="age.scaled";
    Check(session.CommitDocument(session.State(),chart,session.Dashboard(),registry,bindings).Applied(),"Bind derived");
    Check(session.Undo() && session.DatasetBindings().mainChart==source &&
        session.DatasetChart()->mapping.yColumnId=="column.4","Undo chart binding");
    Check(session.Redo() && session.DatasetBindings().mainChart==pipeline.outputDatasetId &&
        session.DatasetChart()->mapping.yColumnId=="age.scaled","Redo chart binding");
    WorkflowDocumentController workflow{Workflow::WorkflowId{"integration.workflow"}};
    std::vector<std::byte> encoded;BasicSDocumentSnapshot reopened;
    const auto encoding=ProjectSerializer::Encode(CaptureBasicSDocument(session,workflow),encoded);
    if(!encoding.IsSuccess())throw std::runtime_error("Encode: "+encoding.diagnostic);
    std::cout<<"Encoded bytes: "<<encoded.size()<<'\n';
    Check(ProjectSerializer::Decode(encoded,reopened).IsSuccess(),"Decode");
    Check(reopened.datasets.Resolve(source)->dataset==input,"Source roundtrip");
    Check(reopened.datasets.Resolve(pipeline.outputDatasetId)->dataset==output,"Derived roundtrip");
    encoded.clear();encoded.shrink_to_fit();reopened={};
    const auto scratch=std::filesystem::temp_directory_path()/
        ("BasicS-cross-workspace-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".bspj");
    Check(!std::filesystem::exists(scratch),"Scratch path collision");
    struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code error;std::filesystem::remove(path,error);}} cleanup{scratch};
    Check(ProjectSerializer::Save(CaptureBasicSDocument(session,workflow),scratch).IsSuccess(),"Disk Save");
    Check(ProjectSerializer::Load(scratch,reopened).IsSuccess(),"Disk Open");
    Check(reopened.datasetBindings.mainChart==pipeline.outputDatasetId && reopened.singleChartDataset &&
        reopened.singleChartDataset->mapping.yColumnId=="age.scaled","Reopened chart binding");
    const auto projected=ResolveDatasetChartView(reopened.singleChartDataset->dataset,reopened.singleChartDataset->mapping);
    Check(projected.IsReady() && projected.series.size()==1 && projected.series[0].alignedValues.size()==output.rows.size(),"Reopened series");
    for(std::size_t i=0;i<output.rows.size();++i){
        const auto& point=projected.series[0].alignedValues[i];
        Check(point.sourceRowId==output.rows[i].stableId,"Chart row alignment");
        if(output.rows[i].cells.back().HasFiniteValue())
            Check(point.value==output.rows[i].cells.back().value,"Reopened chart value");
    }
    std::cout<<"Chart projection: edited value, Undo/Redo binding, reopened mapping and 100000 aligned rows PASS\n";
    Check(reopened.datasets.Resolve(source)->dataset==input && reopened.datasets.Resolve(pipeline.outputDatasetId)->dataset==output,"Disk equality");
    auto removed=output;removed.columns.back().id="replacement.id";
    Check(!ResolveDatasetChartView(removed,chart.mapping).IsReady(),"Deleted column silently rebound");
    Check(session.Datasets().Resolve(pipeline.outputDatasetId)->dataset==output,"Validation mutated live data");
    std::cout<<"PASS: 100000 x 12 import without chart, bind existing Int64, edit/version isolation, full transformation values/IDs/types, derived binding, Undo/Redo, Encode/Decode, disk Save/Open, invalid-column mapping. Core integration only; GUI MANUAL PENDING.\n";
}catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
