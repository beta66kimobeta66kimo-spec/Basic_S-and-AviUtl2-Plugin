#include "DataTransformationPipeline.h"
#include "DatasetRelationalTransform.h"
#include "Application/DatasetRegistry.h"
#include "DataImportModel.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
using namespace DataModel;
void Require(bool condition,const char* message)
{if(!condition){std::cerr<<message<<'\n';std::exit(1);}}
bool Near(double left,double right)
{return std::abs(left-right)<1.0e-10;}

TypedDataset Left()
{
 TypedDataset d;d.sourceId="left";d.originalObservationCount=4;
 d.columns={{"id","Id",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
  {"group","Group",DatasetColumnRole::Value,DatasetValueType::Textual},
  {"value","Value",DatasetColumnRole::Value,DatasetValueType::Numeric,
   std::string{"kg"}}};
 d.rows={{1,{DatasetCell::Finite(1),DatasetCell::Text("A"),DatasetCell::Finite(10)}},
  {2,{DatasetCell::Finite(2),DatasetCell::Text("A"),DatasetCell::Missing()}},
  {3,{DatasetCell::Finite(2),DatasetCell::Text("B"),DatasetCell::Finite(30)}},
  {4,{DatasetCell::Missing(),DatasetCell::Text("B"),DatasetCell::Finite(40)}}};
 Require(d.IsValid(),"left fixture");return d;
}
TypedDataset Right()
{
 TypedDataset d;d.sourceId="right";d.originalObservationCount=4;
 d.columns={{"id","Id",DatasetColumnRole::IndependentVariable,DatasetValueType::Numeric},
  {"value","Label",DatasetColumnRole::Value,DatasetValueType::Textual}};
 d.rows={{11,{DatasetCell::Finite(1),DatasetCell::Text("one")}},
  {12,{DatasetCell::Finite(2),DatasetCell::Text("two-a")}},
  {13,{DatasetCell::Finite(2),DatasetCell::Text("two-b")}},
  {14,{DatasetCell::Missing(),DatasetCell::Text("missing")}}};
 Require(d.IsValid(),"right fixture");return d;
}
void TestJoin()
{
 DatasetJoinSpecification spec;spec.leftKeyColumnIds={"id"};spec.rightKeyColumnIds={"id"};
 const auto inner=JoinDatasets(Left(),Right(),spec,"joined","join.1");
 Require(inner.IsReady()&&inner.dataset.rows.size()==5&&inner.matchedRows==5,
  "inner one-to-many/many-to-many expansion");
 Require(inner.dataset.columns.size()==5&&inner.dataset.columns[3].id=="id.right"&&
  inner.dataset.columns[4].id=="value.right","collision names deterministic");
 Require(inner.dataset.rows[0].cells[4].textValue=="one"&&
  inner.dataset.rows[1].cells[4].textValue=="two-a"&&
  inner.dataset.rows[2].cells[4].textValue=="two-b","join ordering deterministic");
 Require(inner.dataset.lineage.size()==2&&
  inner.dataset.lineage[0].sourceDatasetId=="left"&&
  inner.dataset.lineage[1].sourceDatasetId=="right","both lineages retained");
 spec.mode=DatasetJoinMode::Left;
 const auto left=JoinDatasets(Left(),Right(),spec,"left.join","join.2");
 Require(left.IsReady()&&left.dataset.rows.size()==6&&left.unmatchedLeftRows==1&&
  left.dataset.rows.back().cells[3].status==DatasetCellStatus::Missing,
  "left join preserves unmatched and missing keys never match");
 auto incompatible=Right();incompatible.columns[0].unit="seconds";
 const auto incompatibleResult=JoinDatasets(Left(),incompatible,spec,"bad","join.3");
 Require(!incompatibleResult.IsReady()&&
  incompatibleResult.diagnostic.find("left dataset 'left'")!=std::string::npos&&
  incompatibleResult.diagnostic.find("right dataset 'right'")!=std::string::npos&&
  incompatibleResult.diagnostic.find("column 'Id' [id]")!=std::string::npos&&
  incompatibleResult.diagnostic.find("type=Numeric")!=std::string::npos&&
  incompatibleResult.diagnostic.find("unit=seconds")!=std::string::npos&&
  incompatibleResult.diagnostic.find("units differ")!=std::string::npos,
  "incompatible key units rejected");
 TypedDataset empty=Right();empty.rows.clear();
 Require(JoinDatasets(Left(),empty,spec,"empty","join.4").dataset.rows.size()==4,
  "left join empty input preserves left rows");
}

void TestImportedTextIdentifierJoin()
{
 const auto parse=[](std::string_view csv)
 {const auto result=DataImport::ParseDelimitedText(csv);Require(result.Succeeded(),
   "join CSV parses");return result.table;};
 auto patients=DataImport::BuildTypedDataset(parse(
  "ID,Age,Group\nP01,45,A\nP02,52,B\nP03,38,A"),
  {DataImport::HeaderMode::FirstRowHeader});
 auto measurements=DataImport::BuildTypedDataset(parse(
  "ID,Date,Value\nP01,2026-01-01,10\nP01,2026-01-02,11\n"
  "P02,2026-01-01,12\nP03,2026-01-01,13"),
  {DataImport::HeaderMode::FirstRowHeader});
 Require(patients.Succeeded()&&measurements.Succeeded(),
  "Patients and Measurements import");
 patients.dataset.sourceId="Patients";measurements.dataset.sourceId="Measurements";
 DatasetJoinSpecification specification;
 specification.leftKeyColumnIds={"column.1"};
 specification.rightKeyColumnIds={"column.1"};
 const auto joined=JoinDatasets(patients.dataset,measurements.dataset,
  specification,"patients.measurements","join.imported.ids");
 Require(joined.IsReady(),"equivalent textual ID columns are join-compatible");
 Require(joined.dataset.rows.size()==4,
  "equivalent textual ID columns produce four Inner Join rows");
 Require(joined.dataset.columns.size()==6,
  "imported join preserves all source columns");
 Require(joined.dataset.columns[0].displayName=="ID"&&
  joined.dataset.columns[1].displayName=="Age"&&
  joined.dataset.columns[2].displayName=="Group"&&
  joined.dataset.columns[3].displayName=="ID (right)"&&
  joined.dataset.columns[4].displayName=="Date (right)"&&
  joined.dataset.columns[5].displayName=="Value (right)",
  "imported join preserves complete column names with deterministic collision suffixes");

 auto incompatible=measurements.dataset;
 incompatible.columns[0].valueType=DatasetValueType::Categorical;
 incompatible.columns[0].categories={{"p01","P01"},{"p02","P02"},{"p03","P03"}};
 for(auto& row:incompatible.rows)
  row.cells[0]=DatasetCell::Category(row.cells[0].textValue=="P01"?"p01":
   row.cells[0].textValue=="P02"?"p02":"p03");
 const auto rejected=JoinDatasets(patients.dataset,incompatible,specification,
  "bad","join.incompatible.ids");
 Require(!rejected.IsReady()&&
  rejected.diagnostic.find("Textual vs Categorical")!=std::string::npos&&
  rejected.diagnostic.find("physical types differ")!=std::string::npos,
  "incompatible physical key types remain fail-closed with actionable detail");
}
void TestGrouping()
{
 DatasetGroupedAggregationSpecification spec;spec.groupColumnIds={"group"};
 spec.aggregations={
  {GroupAggregationKind::CountRows,"","rows","Rows"},
  {GroupAggregationKind::CountValid,"value","valid","Valid"},
  {GroupAggregationKind::Sum,"value","sum","Sum"},
  {GroupAggregationKind::Mean,"value","mean","Mean"},
  {GroupAggregationKind::Median,"value","median","Median"},
  {GroupAggregationKind::Minimum,"value","min","Minimum"},
  {GroupAggregationKind::Maximum,"value","max","Maximum"}};
 const auto grouped=AggregateDatasetGroups(Left(),spec,"grouped","group.1");
 Require(grouped.IsReady()&&grouped.dataset.rows.size()==2,
  "group output ready");
 const auto& a=grouped.dataset.rows[0].cells;
 Require(a[0].textValue=="A"&&Near(a[1].value,2)&&Near(a[2].value,1)&&
  Near(a[3].value,10)&&Near(a[4].value,10)&&Near(a[5].value,10),
  "row count, valid count, sum, mean, median independent reference");
 Require(grouped.dataset.columns[3].unit==std::optional<std::string>{"kg"}&&
  !grouped.dataset.columns[1].unit,"units retained only for dimensional aggregates");
 auto fail=spec;fail.aggregations[2].missingPolicy=MissingValuePolicy::Fail;
 Require(!AggregateDatasetGroups(Left(),fail,"bad","group.2").IsReady(),
  "missing policy fail is explicit");
 auto multi=Left();
 multi.columns.push_back({"period","Period",DatasetColumnRole::Value,
  DatasetValueType::Categorical});
 multi.columns.back().categories={{"p1","P1"},{"p2","P2"}};
 multi.rows[0].cells.push_back(DatasetCell::Category("p1"));
 multi.rows[1].cells.push_back(DatasetCell::Category("p2"));
 multi.rows[2].cells.push_back(DatasetCell::Category("p1"));
 multi.rows[3].cells.push_back(DatasetCell::Category("p2"));
 auto multiSpec=spec;multiSpec.groupColumnIds={"group","period"};
 const auto multiGrouped=AggregateDatasetGroups(multi,multiSpec,
  "multi.grouped","group.multi");
 Require(multiGrouped.IsReady()&&multiGrouped.dataset.rows.size()==4&&
  multiGrouped.dataset.columns[0].id=="group"&&
  multiGrouped.dataset.columns[1].id=="period",
  "multiple grouping keys preserve first-seen deterministic group order");
}
void TestTemporal()
{
 TypedDataset d;d.sourceId="dates";
 d.columns={{"text","Timestamp",DatasetColumnRole::Value,DatasetValueType::Textual}};
 d.rows={{1,{DatasetCell::Text("2024-02-29")}},
  {2,{DatasetCell::Text("2024-03-01")}},
  {3,{DatasetCell::Missing()}}};
 DatasetTemporalParseSpecification spec{"text","date","Date",
  TemporalInputFormat::IsoDate,MissingValuePolicy::Exclude};
 const auto parsed=ParseDatasetTemporalColumn(d,spec,"dated","temporal.1");
 Require(parsed.IsReady()&&parsed.dataset.columns.back().temporalKind==
  DatasetTemporalKind::DateDaysSinceUnixEpoch&&
  parsed.dataset.rows[1].cells.back().temporalValue-
   parsed.dataset.rows[0].cells.back().temporalValue==1&&
  parsed.dataset.rows[2].cells.back().status==DatasetCellStatus::Missing,
  "strict date parsing and missing preservation");
 auto invalid=d;invalid.rows[0].cells[0]=DatasetCell::Text("03/04/2024");
 Require(!ParseDatasetTemporalColumn(invalid,spec,"bad","temporal.2").IsReady(),
  "ambiguous date rejected");
 TypedDataset times;times.sourceId="times";
 times.columns={{"t","Time",DatasetColumnRole::IndependentVariable,
  DatasetValueType::Temporal}};
 times.columns[0].temporalKind=DatasetTemporalKind::DateDaysSinceUnixEpoch;
 times.rows={{1,{DatasetCell::Temporal(10)}},{2,{DatasetCell::Temporal(12)}},
  {3,{DatasetCell::Temporal(12)}},{4,{DatasetCell::Missing()}},
  {5,{DatasetCell::Temporal(15)}}};
 const auto analysis=AnalyzeDatasetTemporalColumn(times,"t",1);
 Require(analysis.IsReady()&&analysis.orderedRowIds==
  std::vector<std::uint64_t>({1,2,3,5})&&analysis.duplicateRowIds==
  std::vector<std::uint64_t>({3})&&analysis.gapAfterRowIds==
  std::vector<std::uint64_t>({1,3})&&analysis.missingCount==1,
  "temporal ordering duplicate and gap diagnostics");
}
void TestPipelineAndModerateJoin()
{
 TransformationPipeline pipeline;pipeline.stableId="pipeline.join";
 pipeline.sourceDatasetId=DatasetId{"left"};
 pipeline.secondarySourceDatasetId=DatasetId{"right"};
 pipeline.outputDatasetId=DatasetId{"joined"};pipeline.outputDisplayName=L"Joined";
 TransformationStep step;step.stableId="join";
 step.kind=TransformationStepKind::JoinDatasets;
 step.join.leftKeyColumnIds={"id"};step.join.rightKeyColumnIds={"id"};
 pipeline.steps={step};
 const auto leftFixture=Left();const auto rightFixture=Right();
 Require(EvaluateTransformationPipeline(leftFixture,&rightFixture,pipeline).IsReady(),
  "shared pipeline evaluates explicit secondary input");
 Require(!EvaluateTransformationPipeline(leftFixture,pipeline).IsReady(),
  "missing secondary input fails closed");

 TypedDataset left=Left(),right=Right();left.rows.clear();right.rows.clear();
 for(std::uint64_t i=1;i<=5000;++i)
 {left.rows.push_back({i,{DatasetCell::Finite(static_cast<double>(i)),
   DatasetCell::Text("G"),DatasetCell::Finite(static_cast<double>(i))}});
  right.rows.push_back({i+10000,{DatasetCell::Finite(static_cast<double>(i)),
   DatasetCell::Text("V")}});}
 DatasetJoinSpecification join;join.leftKeyColumnIds={"id"};join.rightKeyColumnIds={"id"};
 const auto start=std::chrono::steady_clock::now();
 const auto result=JoinDatasets(left,right,join,"large","join.large");
 const auto elapsed=std::chrono::duration<double,std::milli>(
  std::chrono::steady_clock::now()-start).count();
 Require(result.IsReady()&&result.dataset.rows.size()==5000,
  "moderate indexed join result");
 std::cout<<"5000-row indexed join: "<<elapsed<<" ms\n";
}
void TestRegistryRefresh()
{
 Application::DatasetRegistry registry;
 auto left=Left();auto right=Right();
 Require(registry.Create({DatasetId{"left"},L"Left",1,left,{}}).Succeeded()&&
  registry.Create({DatasetId{"right"},L"Right",1,right,{}}).Succeeded(),
  "registry owns both explicit Join sources");
 TransformationPipeline pipeline;pipeline.stableId="registry.join";
 pipeline.sourceDatasetId=DatasetId{"left"};
 pipeline.secondarySourceDatasetId=DatasetId{"right"};
 pipeline.outputDatasetId=DatasetId{"joined"};pipeline.outputDisplayName=L"Joined";
 TransformationStep step;step.stableId="join";
 step.kind=TransformationStepKind::JoinDatasets;
 step.join.leftKeyColumnIds={"id"};step.join.rightKeyColumnIds={"id"};
 pipeline.steps={step};
 Require(registry.UpsertPipeline(pipeline).Succeeded()&&
  registry.Resolve(DatasetId{"joined"})->dataset.rows.size()==5,
  "registry materializes deterministic Join output");
 right.rows.push_back({15,{DatasetCell::Finite(1),DatasetCell::Text("one-b")}});
 const auto* current=registry.Resolve(DatasetId{"right"});
 Require(current&&registry.Replace(DatasetId{"right"},current->revision,
  right).Succeeded()&&registry.Resolve(DatasetId{"joined"})->dataset.rows.size()==6,
  "upstream secondary replacement invalidates and refreshes Join output");
}
}
int main()
{
 TestJoin();TestImportedTextIdentifierJoin();TestGrouping();TestTemporal();TestPipelineAndModerateJoin();
 TestRegistryRefresh();
 std::cout<<"Dataset relational transformation tests passed\n";return 0;
}
