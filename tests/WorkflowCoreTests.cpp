#include "MatrixData.h"
#include "Statistics.h"
#include "Workflow/WorkflowGraph.h"
#include "Workflow/WorkflowValue.h"
#include "XYDataModel.h"

#include <cstdlib>
#include <iostream>
#include <string_view>
#include <utility>
#include <vector>

namespace
{
using namespace Workflow;

void Require(bool condition, std::string_view message)
{
    if (condition) return;
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

PortDescriptor Port(const char* id, const char* owner,
    PortDirection direction, ValueType type,
    ConnectionCardinality cardinality = ConnectionCardinality::Single,
    bool required = false)
{
    return {PortId{id}, NodeId{owner}, direction, type, required, cardinality};
}

WorkflowNode Node(const char* id, const char* type,
    const char* label, const char* name)
{
    return {NodeId{id}, type, label, name};
}

WorkflowConnection Connection(const char* id, const char* sourceNode,
    const char* sourcePort, const char* targetNode, const char* targetPort)
{
    return {ConnectionId{id}, NodeId{sourceNode}, PortId{sourcePort},
        NodeId{targetNode}, PortId{targetPort}};
}

WorkflowGraph BuildSeriesGraph(ConnectionCardinality targetCardinality =
    ConnectionCardinality::Single)
{
    WorkflowGraph graph;
    auto source = Node("node.data", "data", "Data", "Rainfall");
    Require(source.AddPort(Port("series.out", "node.data",
        PortDirection::Output, ValueType::Series,
        ConnectionCardinality::Multiple)), "source output port is valid");
    auto target = Node("node.chart", "chart", "Chart", "Rain Chart");
    Require(target.AddPort(Port("series.in", "node.chart",
        PortDirection::Input, ValueType::Series, targetCardinality, true)),
        "target input port is valid");
    Require(graph.AddNode(std::move(source)) == NodeAddError::None,
        "source node added");
    Require(graph.AddNode(std::move(target)) == NodeAddError::None,
        "target node added");
    return graph;
}

void TestStableIdentityAndNameLabelIndependence()
{
    WorkflowGraph graph = BuildSeriesGraph();
    const NodeId stableId{"node.data"};
    WorkflowNode* node = graph.FindNode(stableId);
    Require(node && node->Label() == "Data" && node->Name() == "Rainfall",
        "node lookup uses stable ID and preserves independent label/name");
    node->SetName("Renamed Rainfall");
    Require(node->Id() == stableId && node->Label() == "Data" &&
        node->Name() == "Renamed Rainfall",
        "renaming Name changes neither Label nor stable ID");
    node->SetLabel("Dataset");
    Require(node->Id() == stableId && node->Label() == "Dataset" &&
        node->Name() == "Renamed Rainfall",
        "changing Label changes neither Name nor stable ID");
    Require(graph.AddConnection(Connection("connection.identity", "node.data",
        "series.out", "node.chart", "series.in")).IsValid() &&
        graph.FindConnection(ConnectionId{"connection.identity"}) != nullptr,
        "Name and Label changes do not affect connection identity");
    Require(graph.AddNode(Node("node.data", "data", "Data", "Other")) ==
        NodeAddError::DuplicateNodeId, "duplicate stable node IDs are rejected");
}

void TestDataOwnershipAndExistingAdapters()
{
    const DataModel::DataSeries series{{{0.0, 10.0}, {1.0, 20.0}}};
    const MatrixData matrix(1, 2, {10.0, 20.0});
    const StatisticsSummary summary{2, 15.0, 15.0, 25.0, 5.0};
    const auto seriesRef = ReferenceSeries(ResourceId{"rainfall"}, series);
    const auto matrixRef = ReferenceMatrix(ResourceId{"matrix.rainfall"}, matrix);
    const auto statsRef = ReferenceStatistics(ResourceId{"stats.rainfall"}, summary);
    Require(seriesRef && seriesRef->type == ValueType::Series,
        "existing DataSeries is reused through a validated reference adapter");
    Require(matrixRef && matrixRef->type == ValueType::Matrix,
        "existing MatrixData is reused through a validated reference adapter");
    Require(statsRef && statsRef->type == ValueType::StatisticsResult,
        "existing StatisticsSummary is reused through a validated reference adapter");
    Require(!ReferenceSeries(ResourceId{"bad id"}, series),
        "malformed resource identity is rejected");
    Require(!ReferenceMatrix(ResourceId{"matrix.bad"}, MatrixData{}),
        "invalid existing payload is rejected without duplication or fallback");

    auto rainfall = Node("node.rain", "data", "Data", "Rainfall");
    auto temperature = Node("node.temp", "data", "Data", "Temperature");
    Require(rainfall.SetDataReference(*seriesRef),
        "first Data node accepts its resource reference");
    Require(temperature.SetDataReference(
        DataReference{ResourceId{"temperature"}, ValueType::Series}),
        "second Data node accepts a distinct resource reference");
    Require(rainfall.Data()->resourceId != temperature.Data()->resourceId,
        "multiple Data nodes retain independent data identities");
}

void TestCompatibleAndDirectionalConnections()
{
    WorkflowGraph graph = BuildSeriesGraph();
    const WorkflowConnection valid = Connection("connection.main", "node.data",
        "series.out", "node.chart", "series.in");
    Require(graph.ValidateConnection(valid).IsValid(),
        "compatible Output-to-Input connection validates");
    Require(graph.AddConnection(valid).IsValid() && graph.ConnectionCount() == 1,
        "compatible connection is stored");
    const WorkflowConnection* found = graph.FindConnection(ConnectionId{"connection.main"});
    Require(found && found->sourceNodeId == NodeId{"node.data"} &&
        found->targetNodeId == NodeId{"node.chart"},
        "connection identity lookup is deterministic");

    auto inputSource = Node("node.input", "transform", "Input", "Input");
    Require(inputSource.AddPort(Port("input", "node.input", PortDirection::Input,
        ValueType::Series)), "input source fixture added");
    Require(graph.AddNode(std::move(inputSource)) == NodeAddError::None,
        "input source node added");
    Require(graph.ValidateConnection(Connection("connection.input-input",
        "node.input", "input", "node.chart", "series.in")).error ==
        ConnectionError::SourcePortNotOutput, "Input-to-Input is rejected");

    auto outputTarget = Node("node.output", "transform", "Output", "Output");
    Require(outputTarget.AddPort(Port("output", "node.output",
        PortDirection::Output, ValueType::Series,
        ConnectionCardinality::Multiple)), "output target fixture added");
    Require(graph.AddNode(std::move(outputTarget)) == NodeAddError::None,
        "output target node added");
    Require(graph.ValidateConnection(Connection("connection.output-output",
        "node.data", "series.out", "node.output", "output")).error ==
        ConnectionError::TargetPortNotInput, "Output-to-Output is rejected");
}

void TestTypeAndMissingEndpointValidation()
{
    WorkflowGraph graph = BuildSeriesGraph();
    WorkflowNode* chart = graph.FindNode(NodeId{"node.chart"});
    Require(chart && graph.RemovePort(NodeId{"node.chart"}, PortId{"series.in"}),
        "fixture input can be replaced");
    Require(chart->AddPort(Port("matrix.in", "node.chart", PortDirection::Input,
        ValueType::Matrix)), "matrix input added");
    Require(graph.ValidateConnection(Connection("connection.type", "node.data",
        "series.out", "node.chart", "matrix.in")).error ==
        ConnectionError::IncompatibleDataType,
        "incompatible types are rejected without implicit conversion");
    Require(graph.ValidateConnection(Connection("connection.no-source", "missing",
        "series.out", "node.chart", "matrix.in")).error ==
        ConnectionError::MissingSourceNode, "missing source node is reported");
    Require(graph.ValidateConnection(Connection("connection.no-target", "node.data",
        "series.out", "missing", "matrix.in")).error ==
        ConnectionError::MissingTargetNode, "missing target node is reported");
    Require(graph.ValidateConnection(Connection("connection.no-source-port",
        "node.data", "missing", "node.chart", "matrix.in")).error ==
        ConnectionError::MissingSourcePort, "missing source port is reported");
    Require(graph.ValidateConnection(Connection("connection.no-target-port",
        "node.data", "series.out", "node.chart", "missing")).error ==
        ConnectionError::MissingTargetPort, "missing target port is reported");
}

void TestCardinalityFanOutAndDuplicates()
{
    WorkflowGraph graph = BuildSeriesGraph();
    Require(graph.AddConnection(Connection("connection.one", "node.data",
        "series.out", "node.chart", "series.in")).IsValid(),
        "first single-input connection succeeds");

    auto secondSource = Node("node.data2", "data", "Data", "Temperature");
    Require(secondSource.AddPort(Port("series.out", "node.data2",
        PortDirection::Output, ValueType::Series,
        ConnectionCardinality::Multiple)), "second source port added");
    Require(graph.AddNode(std::move(secondSource)) == NodeAddError::None,
        "second source node added");
    Require(graph.ValidateConnection(Connection("connection.two", "node.data2",
        "series.out", "node.chart", "series.in")).error ==
        ConnectionError::SingleInputCardinalityViolation,
        "second producer is rejected by single-input cardinality");
    Require(graph.ValidateConnection(Connection("connection.one", "node.data2",
        "series.out", "node.chart", "series.in")).error ==
        ConnectionError::DuplicateConnectionId,
        "duplicate connection identity is rejected deterministically");
    Require(graph.ValidateConnection(Connection("connection.same-endpoints",
        "node.data", "series.out", "node.chart", "series.in")).error ==
        ConnectionError::DuplicateConnection,
        "duplicate endpoint connection is rejected");

    auto secondTarget = Node("node.chart2", "chart", "Chart", "Second Chart");
    Require(secondTarget.AddPort(Port("series.in", "node.chart2",
        PortDirection::Input, ValueType::Series)), "second target input added");
    Require(graph.AddNode(std::move(secondTarget)) == NodeAddError::None,
        "second target node added");
    Require(graph.AddConnection(Connection("connection.fanout", "node.data",
        "series.out", "node.chart2", "series.in")).IsValid(),
        "one output supports multiple downstream consumers");

    WorkflowGraph multiInput = BuildSeriesGraph(ConnectionCardinality::Multiple);
    auto multiSource = Node("node.data2", "data", "Data", "Temperature");
    Require(multiSource.AddPort(Port("series.out", "node.data2",
        PortDirection::Output, ValueType::Series,
        ConnectionCardinality::Multiple)), "multiple-input source port added");
    Require(multiInput.AddNode(std::move(multiSource)) == NodeAddError::None,
        "multiple-input source node added");
    Require(multiInput.AddConnection(Connection("connection.a", "node.data",
        "series.out", "node.chart", "series.in")).IsValid() &&
        multiInput.AddConnection(Connection("connection.b", "node.data2",
        "series.out", "node.chart", "series.in")).IsValid(),
        "multiple-input cardinality accepts distinct producers");
}

void TestRemovalAndMalformedStateSafety()
{
    WorkflowGraph graph = BuildSeriesGraph();
    Require(graph.AddConnection(Connection("connection.main", "node.data",
        "series.out", "node.chart", "series.in")).IsValid(),
        "removal fixture connection added");
    Require(graph.RemovePort(NodeId{"node.data"}, PortId{"series.out"}) &&
        graph.ConnectionCount() == 0,
        "removing a port removes its dangling connections");
    Require(!graph.RemovePort(NodeId{"node.data"}, PortId{"missing"}),
        "removing a missing port fails safely");

    WorkflowGraph nodeRemoval = BuildSeriesGraph();
    Require(nodeRemoval.AddConnection(Connection("connection.main", "node.data",
        "series.out", "node.chart", "series.in")).IsValid(),
        "node removal fixture connection added");
    Require(nodeRemoval.RemoveNode(NodeId{"node.data"}) &&
        nodeRemoval.NodeCount() == 1 && nodeRemoval.ConnectionCount() == 0,
        "removing a node removes all dangling connections");
    Require(!nodeRemoval.RemoveNode(NodeId{"missing"}),
        "removing a missing node fails safely");

    Require(graph.ValidateConnection(Connection("bad connection", "node.data",
        "series.out", "node.chart", "series.in")).error ==
        ConnectionError::MalformedId, "malformed connection IDs are rejected");
    Require(graph.AddNode(Node("bad node", "data", "Data", "Bad")) ==
        NodeAddError::InvalidNode, "malformed node IDs are rejected");
    auto wrongOwner = Node("node.owner", "data", "Data", "Owner");
    Require(!wrongOwner.AddPort(Port("output", "node.other",
        PortDirection::Output, ValueType::Series)),
        "port ownership mismatch is rejected");
    auto invalidType = Port("output", "node.owner", PortDirection::Output,
        static_cast<ValueType>(999));
    Require(!invalidType.IsValid(), "unknown port value types are rejected");
}
}

int main()
{
    TestStableIdentityAndNameLabelIndependence();
    TestDataOwnershipAndExistingAdapters();
    TestCompatibleAndDirectionalConnections();
    TestTypeAndMissingEndpointValidation();
    TestCardinalityFanOutAndDuplicates();
    TestRemovalAndMalformedStateSafety();
    std::cout << "Workflow core tests passed\n";
    return EXIT_SUCCESS;
}
