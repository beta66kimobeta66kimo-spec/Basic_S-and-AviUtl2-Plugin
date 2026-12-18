#include "Application/DatasetRegistry.h"
#include "Application/DatasetColumnSnapshot.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "Application/PersistentValueRecords.h"

#include <cassert>
#include <chrono>
#include "DatasetClipboard.h"
#include "DelimitedTextParser.h"
#include <numeric>
#include <iostream>
#include <vector>

namespace
{
DataModel::TypedDataset Dataset(double value)
{
    DataModel::TypedDataset result;
    result.sourceId="fixture";
    result.columns={{"value","Value",DataModel::DatasetColumnRole::Value,
        DataModel::DatasetValueType::Numeric}};
    result.rows={{1,{DataModel::DatasetCell::Finite(value)}}};
    return result;
}
}

int main(int argc,char** argv)
{
    using namespace Application;
    if(argc==2&&std::string(argv[1])=="--transfer"||argc==1){
        const bool transfer=argc==2;
        for(size_t n:{1000u,10000u,100000u}){
            if(!transfer&&n>1000)break;
            using namespace DataModel;
            using C=DatasetCell;
            using K=DatasetValueType;
            TypedDataset data;
            data.sourceId="transfer";
            for(size_t j=0;j<12;++j){
                std::string id="field"+std::to_string(j);
                data.columns.push_back({id,id,DatasetColumnRole::Value,
                    j==0?K::Int64:j==1||j==2?K::Textual:j==3?K::Boolean:j==4?K::Categorical:K::Numeric});
            }
            data.columns[4].categories.push_back({"g.1","Label"});
            std::vector<size_t> selection(n);std::iota(selection.begin(),selection.end(),0);
            for(size_t i=0;i<n;++i){
                DatasetRow row{i+1,{C::Integer(9007199254740993LL+i),C::Text("00017"),
                    C::Text(i%3?"\\text":"\xe4\xb8\xad\xe6\x96\x87\nA\t\"B\""),C::Boolean(i%2),C::Category("g.1")}};
                row.cells.resize(12,C::Finite(1.25));
                if(i%7==0)row.cells[7]=C::Missing();
                data.rows.push_back(std::move(row));
            }
            assert(data.IsValid());
            std::string bytes;
            auto timed=[](auto run){
                auto t=std::chrono::steady_clock::now();run();
                return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
            };
            for(int rep=0;rep<(transfer?3:1);++rep){
                double copy=timed([&]{assert(SerializeClipboardRows(data,selection,bytes).IsSuccess());});
                DataImport::ParseResult parsed;
                double parse=timed([&]{parsed=DataImport::ParseDelimitedText(bytes,DataImport::DelimiterMode::Tab);});
                assert(parsed.Succeeded()&&parsed.table.rows.size()==n);
                DatasetId id{"bulk.test"};
                DatasetRegistry reg;
                auto blank=data;blank.rows.clear();
                assert(reg.Create({id,L"Transfer",1,blank,{}}).Succeeded());
                EditorStateSession session;assert(session.CommitDatasetRegistry(reg,{}).Applied());
                auto snapshot=*reg.Capture(id);
                DatasetTableDraft draft(*reg.Resolve(id));
                double write=timed([&]{assert(draft.PasteCells(0,0,parsed.table.rows,true).Succeeded());});
                assert(draft.Dataset()==data);
                double commit=timed([&]{assert(draft.Apply(reg).Succeeded());assert(session.CommitDatasetRegistry(reg,{}).Applied());});
                assert(snapshot.Dataset().rows.empty()&&!draft.Apply(reg).Succeeded());
                double undo=timed([&]{assert(session.Undo());});
                assert(session.Datasets().Resolve(id)->dataset.rows.empty());
                double redo=timed([&]{assert(session.Redo());});
                assert(session.Datasets().Resolve(id)->dataset==data);
                if(transfer)std::cout<<n<<","<<rep<<","<<bytes.size()<<","<<copy<<","<<parse<<","<<write<<","<<commit<<","<<undo<<","<<redo<<std::endl;
            }
        }
        if(transfer)return 0;
    }
    {
        const bool bench=argc==2&&std::string(argv[1])=="--batch";
        const size_t n=bench?100000:515;
        auto data=Dataset(0);data.rows.clear();
        for(int j=1;j<12;++j){
            auto c=data.columns.front();c.id=c.displayName="x"+std::to_string(j);data.columns.push_back(c);
        }
        for(size_t i=0;i<n;++i)data.rows.push_back({i+1,std::vector<DataModel::DatasetCell>(12,DataModel::DatasetCell::Finite(0))});
        DatasetTableDraft source({DatasetId{"bulk"},L"Bulk",1,data,{}});
        std::vector<std::vector<std::string>> values(n,std::vector<std::string>(12,"12.50"));
        auto candidate=source;
        std::stop_source stop;stop.request_stop();
        assert(candidate.PasteCells(0,0,values,false,stop.get_token()).status==DatasetTableEditStatus::Cancelled);
        values.back().back()="bad";
        assert(!candidate.PasteCells(0,0,values,false).Succeeded()&&candidate.Dataset()==data);
        values.back().back()="12.50";
        for(int rep=0;rep<(bench?6:1);++rep){
            auto slow=source,fast=source;
            auto old=[&]{
                for(size_t i=0;i<n;++i)for(size_t j=0;j<12;++j)
                    assert(slow.SetCell(i,j,values[i][j],false).Succeeded());
            };
            auto batch=[&]{assert(fast.PasteCells(0,0,values,false).Succeeded());};
            auto timed=[&](auto call){
                auto t=std::chrono::steady_clock::now();call();
                return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
            };
            double a=0,b=0;
            if(rep%2){b=timed(batch);a=timed(old);}else{a=timed(old);b=timed(batch);}
            assert(fast.Dataset()==slow.Dataset()&&source.Dataset()==data);
            if(bench)std::cout<<rep<<","<<a<<","<<b<<","<<timed(batch)<<"\n";
        }
        if(bench)return 0;
        assert(candidate.PasteCells(514,10,{{"1","2"},{"3","4"}},false).Succeeded());
        assert(candidate.Dataset().rows[515].stableId==516&&candidate.Dataset().rows[515].cells[11].value==4);
    }
    {
        const DatasetId id{"numeric.edit.precision"};
        DatasetTableDraft draft({id,L"Precision",1,Dataset(7),{}});
        assert(!draft.SetCell(0,0,"9007199254740993").Succeeded());
        assert(!draft.SetCell(0,0,"9223372036854775808").Succeeded());
        assert(draft.Dataset().rows[0].cells[0].value==7);
        assert(draft.SetCell(0,0,"9007199254740992").Succeeded());
        assert(draft.Dataset().rows[0].cells[0].value==9007199254740992.0);
        const auto original=draft.Dataset();
        const DataModel::DatasetColumn added{"exact","Exact",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Int64};
        assert(draft.AddColumn(added).Succeeded());
        assert(draft.Dataset().rows[0].cells[1].status==DataModel::DatasetCellStatus::Missing);
        assert(!draft.AddColumn(added).Succeeded());
        assert(draft.SetCell(0,1,"9223372036854775807").Succeeded());
        assert(draft.SetColumnUnit(1,"count").Succeeded());
        assert(draft.Dataset().columns[1].unit=="count");
        assert(draft.RemoveColumn(0).Succeeded());
        assert(draft.Dataset().columns[0].id=="exact" &&
            draft.Dataset().rows[0].cells[0].IntegerValue()==(std::numeric_limits<std::int64_t>::max)());
        assert(!draft.RemoveColumn(0).Succeeded());
        assert(draft.PasteCells(0,0,{{"9007199254740993"},{"-9223372036854775808"}},false).Succeeded());
        assert(draft.Dataset().rows.size()==2 && draft.Dataset().rows[0].cells[0].IntegerValue()==9007199254740993LL &&
            draft.Dataset().rows[1].cells[0].IntegerValue()==(std::numeric_limits<std::int64_t>::min)());
        const auto beforeRejected=draft.Dataset();
        assert(!draft.PasteCells(0,0,{{"7"},{"invalid"}},false).Succeeded());
        assert(draft.Dataset()==beforeRejected);
        assert(draft.PasteCells(0,0,{{"<missing>"}},true).Succeeded());
        assert(draft.Dataset().rows[0].cells[0].status==DataModel::DatasetCellStatus::Missing);
        assert(original.columns.size()==1 && original.rows[0].cells[0].value==9007199254740992.0);
    }
    {
        auto data=Dataset(0);data.rows.clear();
        for(std::uint64_t i=0;i<1000;++i)data.rows.push_back({i+1,{DataModel::DatasetCell::Finite(double(i))}});
        const DatasetId id{"cow.history"};
        DatasetRegistry registry;
        assert(registry.Create({id,L"COW",1,std::move(data),{}}).Succeeded());
        EditorStateSession session;
        assert(session.CommitDatasetRegistry(registry,{}).Applied());
        const auto old=session.Datasets().Capture(id);
        DatasetTableDraft draft(*registry.Resolve(id));
        assert(&draft.Dataset().rows[700]==&old->Dataset().rows[700]);
        assert(draft.SetCell(20,0,"-20").Succeeded());
        assert(draft.RenameColumn(0,"Renamed").Succeeded());
        assert(draft.Apply(registry).Succeeded());
        assert(&registry.Resolve(id)->dataset.rows[700]==&old->Dataset().rows[700]);
        assert(old->Dataset().rows[20].cells[0].value==20);
        assert(session.CommitDatasetRegistry(registry,{}).Applied());
        assert(session.Undo());
        assert(session.Datasets().Resolve(id)->dataset.rows[20].cells[0].value==20);
        assert(session.Datasets().Resolve(id)->dataset.columns[0].displayName=="Value");
        assert(session.Redo());
        assert(session.Datasets().Resolve(id)->dataset.rows[20].cells[0].value==-20);
        assert(session.Datasets().Resolve(id)->dataset.columns[0].displayName=="Renamed");
    }
    for(const std::uint32_t schema:{1u,2u,3u})
    {
        auto data=Dataset(1);
        data.schemaVersion=schema;
        data.rows.push_back({2,{DataModel::DatasetCell::Missing()}});
        data.rows.push_back({3,{DataModel::DatasetCell::Finite(std::numeric_limits<double>::quiet_NaN())}});
        data.rows.push_back({4,{DataModel::DatasetCell::Finite(std::numeric_limits<double>::infinity())}});
        if(schema==3)
            data.rows.push_back({5,{DataModel::DatasetCell::Invalid("unparsed UTF-8 value")}});
        DatasetRegistry registry;
        const DatasetId id{"schema.fixture"};
        assert(registry.Create({id,L"Schema",1,data,{}}).Succeeded());
        EditorStateSession session;
        assert(session.CommitDatasetRegistry(registry,{}).Applied());
        WorkflowDocumentController workflow{Workflow::WorkflowId{"schema.fixture"}};
        std::vector<std::byte> bytes;
        assert(ProjectSerializer::Encode(CaptureBasicSDocument(session,workflow),bytes).IsSuccess());
        BasicSDocumentSnapshot decoded;
        assert(ProjectSerializer::Decode(bytes,decoded).IsSuccess());
        assert(decoded.datasets.Resolve(id)->dataset==data);
        auto migrated=data;migrated.schemaVersion=DataModel::kTypedDatasetSchemaVersion;
        assert(migrated.IsValid());
        assert(migrated.rows==data.rows);
        assert(decoded.datasets.Replace(id,1,migrated).status==
            (schema==3?DatasetRegistryStatus::NoChange:DatasetRegistryStatus::Success));
        auto unknown=data;unknown.schemaVersion=99;
        const auto rejected=registry.Replace(id,1,unknown);
        assert(rejected.status==DatasetRegistryStatus::InvalidDataset && !rejected.diagnostic.empty());
        assert(registry.Resolve(id)->dataset==data);
    }
    {
        auto typed=Dataset(0);
        typed.columns[0].valueType=DataModel::DatasetValueType::Int64;
        typed.rows[0].cells[0]=DataModel::DatasetCell::Integer(9007199254740993LL);
        typed.columns.push_back({"flag","Flag",DataModel::DatasetColumnRole::Value,
            DataModel::DatasetValueType::Boolean});
        typed.rows[0].cells.push_back(DataModel::DatasetCell::Boolean(false));
        typed.rows.push_back({2,{DataModel::DatasetCell::Integer((std::numeric_limits<std::int64_t>::max)()),
            DataModel::DatasetCell::Boolean(true)}});
        typed.rows.push_back({3,{DataModel::DatasetCell::Integer((std::numeric_limits<std::int64_t>::min)()),
            DataModel::DatasetCell::Missing()}});
        typed.rows.push_back({4,{DataModel::DatasetCell::Missing(),DataModel::DatasetCell::Invalid("invalid boolean")}});
        assert(typed.IsValid());
        auto legacy=typed;legacy.schemaVersion=DataModel::kTypedDatasetSchemaVersionV2;
        assert(!legacy.IsValid());
        const DatasetId id{"exact.integer"};
        DatasetRegistry registry;
        assert(registry.Create({id,L"Exact",1,typed,{}}).Succeeded());
        const auto column=DatasetColumnSnapshot::Capture(*registry.Capture(id),"value");
        assert(column && column->Values<std::int64_t>());
        assert((*column->Values<std::int64_t>())[0]==9007199254740993LL);
        assert((*column->Values<std::int64_t>())[1]==(std::numeric_limits<std::int64_t>::max)());
        assert((*column->Values<std::int64_t>())[2]==(std::numeric_limits<std::int64_t>::min)());
        assert(column->Statuses()[3]==DataModel::DatasetCellStatus::Missing);
        assert(!column->Values<double>());
        assert(column->Statuses()[0]==DataModel::DatasetCellStatus::Finite);
        assert(!DatasetColumnSnapshot::Capture(*registry.Capture(id),"unknown"));
        DatasetTableDraft draft(*registry.Resolve(id));
        assert(draft.SetCell(0,0,"-9223372036854775808").Succeeded());
        assert(draft.Dataset().rows[0].cells[0].IntegerValue()==
            (std::numeric_limits<std::int64_t>::min)());
        assert(!draft.SetCell(0,0,"9223372036854775808").Succeeded());
        assert(!draft.SetCell(0,0,"1.5").Succeeded());
        assert(!draft.SetCell(0,1,"yes").Succeeded());
        assert(draft.SetCell(0,1,"true").Succeeded());
        assert(draft.Apply(registry).Succeeded());
        EditorStateSession session;
        assert(session.CommitDatasetRegistry(registry,{}).Applied());
        WorkflowDocumentController workflow{Workflow::WorkflowId{"exact.integer"}};
        std::vector<std::byte> bytes;
        assert(ProjectSerializer::Encode(CaptureBasicSDocument(session,workflow),bytes).IsSuccess());
        BasicSDocumentSnapshot decoded;
        assert(ProjectSerializer::Decode(bytes,decoded).IsSuccess());
        assert(decoded.datasets.Resolve(id)->dataset==draft.Dataset());
    }
    {
        DatasetRegistry source;
        const DatasetId id{"snapshot.fixture"};
        assert(source.Create({id,L"Original",1,Dataset(7),{}}).Succeeded());
        const auto snapshot=source.Capture(id);
        assert(snapshot && snapshot->Revision()==1);
        const auto shared=*snapshot;
        assert(&shared.Dataset()==&snapshot->Dataset());
        assert(snapshot->ColumnIndex("value")==0);
        assert(!snapshot->ColumnIndex("unknown"));
        assert(snapshot->Rows(0,100).size()==1);
        assert(snapshot->Rows(1,100).empty());
        assert(snapshot->Cell(0,0)->value==7);
        assert(!snapshot->Cell(0,1) && !snapshot->Cell(1,0));
        assert(source.Rename(id,L"Renamed").Succeeded());
        assert(source.Resolve(id)->id==snapshot->Id());
        assert(source.Replace(id,snapshot->Revision(),Dataset(8)).status==
            DatasetRegistryStatus::RevisionConflict);
        assert(source.Replace(id,2,Dataset(9)).Succeeded());
        assert(source.Remove(id).Succeeded());
        assert(!source.Capture(id));
        assert(snapshot->Cell(0,0)->value==7);
        assert(snapshot->Rows(0,1)[0].stableId==1);
        // A reused revision is not sufficient to accept an old task result.
        assert(source.Create({id,L"Recreated",1,Dataset(99),{}}).Succeeded());
        assert(source.Replace(*snapshot,Dataset(10)).status==
            DatasetRegistryStatus::RevisionConflict);
        assert(source.Resolve(id)->dataset==Dataset(99));
        const auto current=source.Capture(id);
        assert(source.Replace(*current,Dataset(101)).Succeeded());
        assert(current->Cell(0,0)->value==99);
        auto exhausted=Dataset(1);
        exhausted.rows[0].stableId=(std::numeric_limits<std::uint64_t>::max)();
        DatasetTableDraft draft({id,L"Exhausted",1,exhausted,{}});
        assert(draft.AddRow().status==DatasetTableEditStatus::InvalidValue);
        assert(draft.Dataset()==exhausted);
        DatasetRegistry maxRevision;
        assert(maxRevision.Create({id,L"Maximum",
            (std::numeric_limits<std::uint64_t>::max)(),Dataset(1),{}}).Succeeded());
        assert(maxRevision.Rename(id,L"Changed").status==DatasetRegistryStatus::RevisionConflict);
        assert(maxRevision.Replace(id,(std::numeric_limits<std::uint64_t>::max)(),
            Dataset(2)).status==DatasetRegistryStatus::RevisionConflict);
        assert(maxRevision.Resolve(id)->displayName==L"Maximum");
        assert(maxRevision.Resolve(id)->dataset.rows[0].cells[0].value==1);
        // Chart-free datasets survive document history and the existing schema.
        EditorStateSession dataOnly;
        DatasetRegistry dataRegistry;
        assert(dataRegistry.Create({id,L"Data only",1,Dataset(17),{}}).Succeeded());
        assert(dataOnly.CommitDatasetRegistry(dataRegistry,{}).Applied());
        assert(!dataOnly.DatasetChart());
        assert(dataOnly.Undo() && dataOnly.Datasets().Size()==0);
        assert(dataOnly.Redo() && dataOnly.Datasets().Size()==1);
        WorkflowDocumentController workflow{Workflow::WorkflowId{"data.only"}};
        const auto document=CaptureBasicSDocument(dataOnly,workflow);
        std::vector<std::byte> encoded;
        assert(ProjectSerializer::Encode(document,encoded).IsSuccess());
        BasicSDocumentSnapshot restored;
        assert(ProjectSerializer::Decode(encoded,restored).IsSuccess());
        assert(!restored.singleChartDataset);
        assert(!restored.datasetBindings.mainChart);
        assert(restored.datasets.Resolve(id)->dataset==Dataset(17));
    }
    DatasetRegistry registry;
    const DatasetId first{"dataset.first"},second{"dataset.second"};
    assert(registry.Create({first,L"First",1,Dataset(1),{}}).Succeeded());
    assert(registry.Create({second,L"Second",1,Dataset(2),{}}).Succeeded());
    assert(registry.OrderedIds()==std::vector<DatasetId>({first,second}));
    assert(registry.ActiveId()==first);
    assert(registry.Rename(first,L"Renamed").Succeeded());
    const auto revision=registry.Resolve(first)->revision;
    assert(registry.Replace(first,revision-1,Dataset(3)).status==
        DatasetRegistryStatus::RevisionConflict);
    assert(registry.Replace(first,revision,Dataset(3)).Succeeded());
    assert(registry.Duplicate(first,{"dataset.copy"},L"Copy").Succeeded());
    assert(registry.SetDependencies(first,{{DatasetDependencyKind::MainChart,
        "main.chart"}}).Succeeded());
    assert(registry.Remove(first).status==DatasetRegistryStatus::Referenced);

    auto editRegistry=registry;
    DatasetTableDraft draft(*editRegistry.Resolve(first));
    assert(!draft.SetCell(0,0,"not-a-number").Succeeded());
    assert(draft.Dataset().rows[0].cells[0].value==3.0);
    assert(draft.SetCell(0,0,"0").Succeeded());
    assert(draft.Dataset().rows[0].cells[0].status==
        DataModel::DatasetCellStatus::Finite);
    assert(draft.SetCell(0,0,"",true).Succeeded());
    assert(draft.Dataset().rows[0].cells[0].status==
        DataModel::DatasetCellStatus::Missing);
    assert(draft.AddRow().Succeeded());
    assert(draft.Dataset().rows[0].stableId!=draft.Dataset().rows[1].stableId);
    assert(draft.Apply(editRegistry).Succeeded());
    assert(draft.Apply(editRegistry).status==DatasetRegistryStatus::RevisionConflict);

    EditorStateSession session;
    DatasetConsumerBindings bindings;bindings.mainChart=first;
    bindings.mainAnalysis=second;bindings.statisticalInference=second;
    assert(session.CommitDatasetRegistry(registry,bindings).Applied());
    assert(session.CanUndo());
    assert(session.Undo());assert(session.Datasets().Size()==0);
    assert(session.Redo());assert(session.Datasets().Size()==3);

    WorkflowDocumentController workflow{Workflow::WorkflowId{"registry.test"}};
    auto snapshot=CaptureBasicSDocument(session,workflow);
    std::vector<std::byte> bytes;
    assert(ProjectSerializer::Encode(snapshot,bytes).IsSuccess());
    BasicSDocumentSnapshot decoded;
    assert(ProjectSerializer::Decode(bytes,decoded).IsSuccess());
    assert(decoded.datasets.Size()==3);
    assert(decoded.datasetBindings.mainChart==first);
    assert(decoded.datasetBindings.mainAnalysis==second&&
        decoded.datasetBindings.statisticalInference==second);
    assert(decoded.datasets.Resolve(first)->dataset==Dataset(3));
    assert(decoded.datasets.Resolve(first)->displayName==L"Renamed");
    assert(ProjectSerializer::EncodeCompatible(snapshot,13,bytes).status==
        ProjectSerializerStatus::UnsupportedPersistentState);

    BasicSProjectRecord legacy;
    legacy.workflow.workflowId=Workflow::WorkflowId{"legacy.registry"};
    EditorStateSession::DatasetChartState legacyMain;
    legacyMain.dataset=Dataset(8);legacyMain.mapping.yColumnId="value";
    legacy.singleChartDataset=legacyMain;
    MigrateLegacyDatasetRegistry(legacy);
    assert(legacy.datasets.size()==1);
    assert(legacy.datasetBindings.mainChart==legacy.datasets[0].id);
    assert(legacy.datasetBindings.statisticalInference==legacy.datasets[0].id);

    // Dashboard cards validate against their own DatasetId bindings rather
    // than accidentally reusing the Main Chart Dataset for every card.
    DashboardState dashboard;dashboard.layout=DashboardLayout::OneByTwo;
    DashboardCard left;left.stableId="left";left.slot=0;
    left.mapping.mode=DataModel::DatasetChartMappingMode::Explicit;
    left.mapping.yColumnId="value";
    DashboardCard right=left;right.stableId="right";right.slot=1;
    dashboard.cards={left,right};
    DatasetConsumerBindings dashboardBindings;
    dashboardBindings.dashboardCards={{"left",first},{"right",second}};
    std::wstring dashboardError;
    assert(ValidateDashboardState(dashboard,registry,dashboardBindings,
        dashboardError));
    dashboardBindings.dashboardCards.erase("right");
    assert(!ValidateDashboardState(dashboard,registry,dashboardBindings,
        dashboardError));

    assert(DeterministicDatasetId("main.dataset")==
        DeterministicDatasetId("main.dataset"));
    assert(DeterministicDatasetId("main.dataset")!=
        DeterministicDatasetId("workflow.resource.main.dataset"));

    // Editor drafts, document history, and persistence retain complete UTF-8
    // display names without changing stable column identity.
    DatasetRegistry namesRegistry;
    auto namesDataset=Dataset(9);
    namesDataset.columns[0].displayName=
        "\xE7\x97\x85\xE6\x82\xA3\xE7\xB7\xA8\xE8\x99\x9F Patient ID";
    const DatasetId namesId{"dataset.names"};
    assert(namesRegistry.Create({namesId,L"Patients",1,namesDataset,{}}).Succeeded());
    DatasetTableDraft namesDraft(*namesRegistry.Resolve(namesId));
    const std::string fullName =
        "\xE5\xAE\x8C\xE6\x95\xB4\xE6\xAC\x84\xE4\xBD\x8D"
        "\xE5\x90\x8D\xE7\xA8\xB1 Full Name";
    assert(namesDraft.RenameColumn(0,fullName).Succeeded());
    assert(namesDraft.Apply(namesRegistry).Succeeded());
    DatasetConsumerBindings namesBindings;namesBindings.mainChart=namesId;
    EditorStateSession namesSession;
    assert(namesSession.CommitDatasetRegistry(namesRegistry,namesBindings).Applied());
    assert(namesSession.Undo()&&namesSession.Datasets().Size()==0);
    assert(namesSession.Redo()&&namesSession.Datasets().Resolve(namesId)->
        dataset.columns[0].displayName==fullName);
    WorkflowDocumentController namesWorkflow{Workflow::WorkflowId{"names.test"}};
    const auto namesSnapshot=CaptureBasicSDocument(namesSession,namesWorkflow);
    assert(ProjectSerializer::Encode(namesSnapshot,bytes).IsSuccess());
    BasicSDocumentSnapshot namesDecoded;
    assert(ProjectSerializer::Decode(bytes,namesDecoded).IsSuccess());
    assert(namesDecoded.datasetBindings.mainChart==namesId&&
        namesDecoded.datasets.Resolve(namesId)->dataset.columns[0].id=="value"&&
        namesDecoded.datasets.Resolve(namesId)->dataset.columns[0].displayName==
            fullName);
}
