#include "Workflow/WorkflowEditorContext.h"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string_view>
#include <utility>

namespace
{
using namespace Workflow;

void Require(bool condition, std::string_view message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

WorkflowNode Node(const char* id, const char* type,
    const char* label, const char* name)
{
    return {NodeId{id}, type, label, name};
}

WorkflowNode DataNode(const char* id, const char* name,
    const char* resource)
{
    auto node = Node(id, "data", "Data", name);
    Require(node.SetDataReference(
        DataReference{ResourceId{resource}, ValueType::Series}),
        "data fixture resource is valid");
    return node;
}

class ScalarSourceEvaluator final : public INodeEvaluator
{
public:
    explicit ScalarSourceEvaluator(double value) : value_(value) {}

    NodeEvaluationResult Evaluate(
        const NodeEvaluationContext&) const override
    {
        NodeOutputs outputs;
        outputs.emplace(PortId{"out"}, *RuntimeValue::Scalar(value_));
        return NodeEvaluationResult::Success(std::move(outputs));
    }

private:
    double value_ = 0.0;
};

void TestEmptyAndAtomicSelection()
{
    WorkflowGraph graph;
    auto data = DataNode("data.rain", "Rainfall", "rainfall");
    Require(graph.AddNode(std::move(data)) == NodeAddError::None,
        "data node added");
    WorkflowEditorSession session(WorkflowId{"workflow.main"}, graph);

    Require(session.Current().status == EditorContextStatus::Empty &&
        !session.Current().activeNodeId && session.Revision() == 0,
        "new session has an empty context");
    const auto selected = session.SetActiveNode(NodeId{"data.rain"});
    Require(selected.IsSuccess() &&
        session.Current().activeNodeId == NodeId{"data.rain"} &&
        session.Current().activeNodeKind == NodeKind::Data &&
        session.Current().activeResourceId == ResourceId{"rainfall"} &&
        session.Current().editorTarget == EditorTarget::Data,
        "valid data selection resolves full active context");

    const WorkflowEditorContext before = session.Current();
    Require(session.SetActiveNode(NodeId{"bad id"}).status ==
        EditorContextStatus::MalformedNodeId &&
        session.SetActiveNode(NodeId{"missing"}).status ==
        EditorContextStatus::NodeMissing &&
        session.Current().activeNodeId == before.activeNodeId &&
        session.Current().activeResourceId == before.activeResourceId &&
        session.Current().editorTarget == before.editorTarget,
        "failed navigation is atomic and preserves prior context");

    WorkflowEditorSession invalid(WorkflowId{"bad workflow"}, graph);
    Require(invalid.Current().status == EditorContextStatus::InvalidWorkflow &&
        invalid.SetActiveNode(NodeId{"data.rain"}).status ==
            EditorContextStatus::InvalidWorkflow,
        "malformed workflow identity is rejected safely");
}

void TestMultipleDataInstancesAndDisplayIdentity()
{
    WorkflowGraph graph;
    Require(graph.AddNode(DataNode("data.rain", "Rainfall", "rainfall")) ==
        NodeAddError::None &&
        graph.AddNode(DataNode("data.temp", "Temperature", "temperature")) ==
        NodeAddError::None, "two same-label data nodes added");
    WorkflowEditorSession session(WorkflowId{"workflow.weather"}, graph);

    Require(session.SetActiveNode(NodeId{"data.rain"}).IsSuccess() &&
        session.ActiveResource() == ResourceId{"rainfall"} &&
        session.Current().editorTarget == EditorTarget::Data,
        "rainfall resolves independently");
    Require(session.SetActiveNode(NodeId{"data.temp"}).IsSuccess() &&
        session.ActiveResource() == ResourceId{"temperature"} &&
        session.Current().editorTarget == EditorTarget::Data,
        "temperature resolves independently on the same editor target");

    WorkflowNode* temperature = graph.FindNode(NodeId{"data.temp"});
    temperature->SetName("Renamed Temperature");
    temperature->SetLabel("Localized Data Label");
    const auto display = session.Display();
    Require(session.Current().activeNodeId == NodeId{"data.temp"} &&
        session.ActiveResource() == ResourceId{"temperature"} &&
        session.Current().activeNodeKind == NodeKind::Data &&
        display.name == "Renamed Temperature" &&
        display.label == "Localized Data Label" &&
        display.targetTitle == "Data",
        "rename and localized label update presentation without changing identity");
}

void TestSemanticTargetMapping()
{
    Require(ResolveNodeKind("data") == NodeKind::Data &&
        ResolveNodeKind("matrix") == NodeKind::Matrix &&
        ResolveNodeKind("chart") == NodeKind::Chart &&
        ResolveNodeKind("style") == NodeKind::Style &&
        ResolveNodeKind("animation") == NodeKind::Animation &&
        ResolveNodeKind("visual-element") == NodeKind::Visual &&
        ResolveNodeKind("composite") == NodeKind::Composite &&
        ResolveNodeKind("statistics") == NodeKind::Statistics &&
        ResolveNodeKind("unknown.type") == NodeKind::Unknown,
        "stable type identity maps to semantic node kinds");
    Require(DefaultEditorTarget(NodeKind::Data) == EditorTarget::Data &&
        DefaultEditorTarget(NodeKind::Matrix) == EditorTarget::Matrix &&
        DefaultEditorTarget(NodeKind::Chart) == EditorTarget::Chart &&
        DefaultEditorTarget(NodeKind::Style) == EditorTarget::Style &&
        DefaultEditorTarget(NodeKind::Animation) == EditorTarget::Animation &&
        DefaultEditorTarget(NodeKind::Visual) == EditorTarget::Style &&
        DefaultEditorTarget(NodeKind::Composite) == EditorTarget::Composite &&
        DefaultEditorTarget(NodeKind::Statistics) == EditorTarget::Analysis &&
        DefaultEditorTarget(NodeKind::Unknown) == EditorTarget::None,
        "node kinds have deterministic current and reserved editor targets");

    WorkflowGraph graph;
    auto matrix = Node("matrix.main", "matrix", "Localized Matrix", "M");
    Require(matrix.SetDataReference(
        DataReference{ResourceId{"matrix.resource"}, ValueType::Matrix}),
        "matrix resource added");
    Require(graph.AddNode(std::move(matrix)) == NodeAddError::None &&
        graph.AddNode(Node("chart.main", "chart", "Localized Chart", "C")) ==
            NodeAddError::None &&
        graph.AddNode(Node("visual.main", "visual-element", "Localized Visual", "V")) ==
            NodeAddError::None &&
        graph.AddNode(Node("composite.main", "composite", "Composition", "Co")) ==
            NodeAddError::None &&
        graph.AddNode(Node("data.missing", "data", "Data", "Missing Resource")) ==
            NodeAddError::None &&
        graph.AddNode(Node("unknown.main", "custom", "Data", "Not Data")) ==
            NodeAddError::None, "target fixtures added");
    WorkflowEditorSession session(WorkflowId{"workflow.targets"}, graph);
    Require(session.SetActiveNode(NodeId{"matrix.main"}).editorTarget ==
        EditorTarget::Matrix &&
        session.SetActiveNode(NodeId{"chart.main"}).editorTarget ==
        EditorTarget::Chart &&
        session.SetActiveNode(NodeId{"visual.main"}).editorTarget ==
        EditorTarget::Style &&
        session.SetActiveNode(NodeId{"composite.main"}).editorTarget ==
        EditorTarget::Composite,
        "reserved targets navigate without requiring their future UI");
    const auto before = session.Current().activeNodeId;
    Require(session.SetActiveNode(NodeId{"unknown.main"}).status ==
        EditorContextStatus::UnsupportedNode &&
        session.Current().activeNodeId == before,
        "a Data-looking label cannot route an unsupported semantic type");
    Require(session.SetActiveNode(NodeId{"data.missing"}).status ==
        EditorContextStatus::MissingRequiredResource &&
        session.Current().activeNodeId == before,
        "resource-bearing node type rejects a missing required reference atomically");
}

void TestRemovalAndResourceFailure()
{
    std::set<std::string> resources{"rainfall", "temperature"};
    WorkflowGraph graph;
    Require(graph.AddNode(DataNode("data.rain", "Rainfall", "rainfall")) ==
        NodeAddError::None &&
        graph.AddNode(DataNode("data.temp", "Temperature", "temperature")) ==
        NodeAddError::None &&
        graph.AddNode(DataNode("data.other", "Other", "temperature")) ==
        NodeAddError::None, "resource fixtures added");
    WorkflowEditorSession session(WorkflowId{"workflow.resources"}, graph,
        [&resources](const DataReference& reference)
        {
            return resources.contains(reference.resourceId.Value());
        });
    Require(session.SetActiveNode(NodeId{"data.rain"}).IsSuccess(),
        "active resource initially resolves");
    Require(graph.RemoveNode(NodeId{"data.other"}), "inactive node removed");
    session.Reconcile();
    Require(session.Current().IsActive() &&
        session.Current().activeNodeId == NodeId{"data.rain"},
        "removing an inactive node leaves context unchanged");

    resources.erase("rainfall");
    session.Reconcile();
    Require(session.Current().status == EditorContextStatus::InvalidResource &&
        session.Current().activeNodeId == NodeId{"data.rain"} &&
        session.Current().activeResourceId == ResourceId{"rainfall"},
        "resource removal reports invalid identity without fallback");
    Require(session.SetActiveNode(NodeId{"data.rain"}).status ==
        EditorContextStatus::InvalidResource &&
        session.Current().status == EditorContextStatus::InvalidResource,
        "invalid active resource fails explicitly without fallback");
    Require(session.SetActiveNode(NodeId{"data.temp"}).IsSuccess() &&
        session.Current().activeResourceId == ResourceId{"temperature"},
        "unrelated valid data resource remains independently navigable");
    const auto temperatureContext = session.Current();
    Require(session.SetActiveNode(NodeId{"data.rain"}).status ==
        EditorContextStatus::InvalidResource &&
        session.Current().activeNodeId == temperatureContext.activeNodeId &&
        session.Current().activeResourceId == temperatureContext.activeResourceId,
        "failed resource navigation preserves the prior valid context atomically");

    resources.insert("rainfall");
    Require(session.SetActiveNode(NodeId{"data.rain"}).IsSuccess(),
        "restored resource can be selected again");
    Require(graph.RemoveNode(NodeId{"data.rain"}), "active node removed");
    session.Reconcile();
    Require(session.Current().status == EditorContextStatus::NodeRemoved &&
        !session.Current().activeNodeId &&
        session.Current().editorTarget == EditorTarget::None &&
        graph.NodeCount() == 1 && graph.ConnectionCount() == 0,
        "active-node removal clears identity without arbitrary replacement");
}

void TestRuntimeSeparationAndStatusQuery()
{
    WorkflowGraph graph;
    auto rainfall = DataNode("data.rain", "Rainfall", "rainfall");
    auto temperature = DataNode("data.temp", "Temperature", "temperature");
    auto chart = Node("chart.main", "chart", "Chart", "Chart");
    Require(rainfall.AddPort({PortId{"out"}, rainfall.Id(),
        PortDirection::Output, ValueType::Scalar, false,
        ConnectionCardinality::Multiple}) &&
        temperature.AddPort({PortId{"out"}, temperature.Id(),
        PortDirection::Output, ValueType::Scalar, false,
        ConnectionCardinality::Multiple}) &&
        chart.AddPort({PortId{"out"}, chart.Id(), PortDirection::Output,
        ValueType::Scalar, false, ConnectionCardinality::Multiple}),
        "runtime output ports added");
    Require(graph.AddNode(std::move(rainfall)) == NodeAddError::None &&
        graph.AddNode(std::move(temperature)) == NodeAddError::None,
        "runtime nodes added");
    Require(graph.AddNode(std::move(chart)) == NodeAddError::None,
        "runtime chart node added");
    WorkflowRuntime runtime(std::move(graph));
    Require(runtime.RegisterEvaluator(NodeId{"data.rain"},
        std::make_shared<ScalarSourceEvaluator>(10.0)) &&
        runtime.RegisterEvaluator(NodeId{"data.temp"},
        std::make_shared<ScalarSourceEvaluator>(20.0)) &&
        runtime.RegisterEvaluator(NodeId{"chart.main"},
        std::make_shared<ScalarSourceEvaluator>(30.0)),
        "runtime evaluators registered");
    Require(runtime.Execute().IsSuccess(), "runtime initially evaluated");

    WorkflowEditorSession session(
        WorkflowId{"workflow.runtime"}, runtime.Graph());
    const auto generation = runtime.Generation();
    const auto rainCount = runtime.Status(NodeId{"data.rain"})->evaluationCount;
    Require(session.SetActiveNode(NodeId{"data.rain"}).IsSuccess() &&
        session.ActiveNodeStatus(runtime) &&
        session.ActiveNodeStatus(runtime)->state == NodeExecutionState::Succeeded,
        "context can query active runtime status without mutating it");
    Require(session.SetActiveNode(NodeId{"chart.main"}).IsSuccess() &&
        session.SetEditorTarget(EditorTarget::Style).IsSuccess() &&
        session.Current().editorTarget == EditorTarget::Style &&
        runtime.Generation() == generation &&
        runtime.Status(NodeId{"data.rain"})->evaluationCount == rainCount &&
        runtime.Status(NodeId{"data.rain"})->state ==
            NodeExecutionState::Succeeded,
        "navigation and rejected target changes do not dirty or execute runtime");

    Require(session.SetActiveNode(NodeId{"data.temp"}).IsSuccess() &&
        runtime.SetNodeName(NodeId{"data.temp"}, "Renamed Temperature") &&
        runtime.SetNodeLabel(NodeId{"data.temp"}, "Localized Data") &&
        session.Display().name == "Renamed Temperature" &&
        runtime.Status(NodeId{"data.temp"})->state ==
            NodeExecutionState::Succeeded,
        "metadata updates presentation without dirtying runtime");
    const auto targeted = runtime.Execute(NodeId{"data.temp"});
    Require(targeted.IsSuccess() && targeted.evaluatedNodes.empty() &&
        runtime.Generation() > generation,
        "targeted execution remains independently callable after navigation");

    WorkflowGraph otherGraph;
    Require(otherGraph.AddNode(DataNode(
        "data.temp", "Other Workflow Temperature", "temperature.other")) ==
        NodeAddError::None, "same NodeId may exist in another workflow graph");
    WorkflowRuntime otherRuntime(std::move(otherGraph));
    Require(session.ActiveNodeStatus(otherRuntime) == nullptr,
        "status queries never cross the active workflow boundary by NodeId alone");
}
}

int main()
{
    TestEmptyAndAtomicSelection();
    TestMultipleDataInstancesAndDisplayIdentity();
    TestSemanticTargetMapping();
    TestRemovalAndResourceFailure();
    TestRuntimeSeparationAndStatusQuery();
    std::cout << "Workflow editor context tests passed\n";
    return EXIT_SUCCESS;
}
