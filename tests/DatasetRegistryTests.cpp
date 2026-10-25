#include "Application/DatasetRegistry.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "Application/PersistentValueRecords.h"

#include <cassert>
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

int main()
{
    using namespace Application;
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
}
