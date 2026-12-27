#pragma once

#include "EditorState.h"
#include "Workflow/TemporalEvaluationContext.h"
#include "Workflow/WorkflowCanvasModel.h"
#include "Workflow/WorkflowDocumentSnapshot.h"
#include "Workflow/WorkflowPresentationHistory.h"
#include "Workflow/ResolvedVisualPresentation.h"
#include "Workflow/GeneratedVisual.h"
#include "ResolvedChartPresentation.h"
#include "DatasetStatistics.h"
#include "Application/DashboardState.h"
#include "Application/DatasetRegistry.h"
#include "MindMap/MindMapDocument.h"

#include <chrono>
#include <array>
#include <algorithm>
#include <optional>
#include <memory>
#include <string>
#include <variant>
#include <vector>
#include <functional>

namespace Application
{
enum class CommitStatus
{
    Applied,
    InvalidCandidate
};

struct CommitResult
{
    CommitStatus status = CommitStatus::InvalidCandidate;
    std::wstring error;

    [[nodiscard]] bool Applied() const noexcept
    {
        return status == CommitStatus::Applied;
    }
};

// Application-owned semantic state for frontends which do not have a Host
// transaction.  The candidate is validated by the same Core authority before
// replacing the one canonical EditorState snapshot.
class EditorStateSession
{
    friend class ResearchPageJob;
public:
    enum class HistoryOperation : std::uint8_t { Commit, Undo, Redo, Reset };
    struct HistoryEvent
    {
        HistoryOperation operation = HistoryOperation::Commit;
        std::uint64_t beforeState = 0;
        std::uint64_t afterState = 0;
    };
    using HistoryObserver = std::function<void(const HistoryEvent&)>;
    EditorStateSession();
    explicit EditorStateSession(EditorState initial);

    [[nodiscard]] const EditorState& State() const noexcept;
    [[nodiscard]] std::uint64_t Revision() const noexcept;
    [[nodiscard]] CommitResult Commit(EditorState candidate);
    struct DatasetChartState
    {
        DataModel::TypedDataset dataset;
        DataModel::DatasetChartMapping mapping;
        std::optional<DataModel::DatasetFilterSpecification> filter;
        std::optional<DataModel::DatasetGroupingSpecification> grouping;
        // Reproducible specifications for committed derived columns. The
        // Dataset remains the only value authority; this is provenance, not
        // a second mutable copy of observations.
        std::vector<DataModel::DatasetOperationSpecification> operations;
        auto operator<=>(const DatasetChartState&) const = default;
    };
    [[nodiscard]] const std::optional<DatasetChartState>& DatasetChart() const noexcept
    { return datasetChart_; }
    [[nodiscard]] CommitResult CommitDatasetChart(
        std::optional<DatasetChartState> candidate);
    [[nodiscard]] CommitResult CommitDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart);
    [[nodiscard]] CommitResult CommitDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart,
        std::optional<DashboardState> dashboard);
    [[nodiscard]] CommitResult CommitDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart,
        std::optional<DashboardState> dashboard, DatasetRegistry datasets,
        DatasetConsumerBindings bindings);
    [[nodiscard]] CommitResult CommitDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart,
        std::optional<DashboardState> dashboard, DatasetRegistry datasets,
        DatasetConsumerBindings bindings,
        std::optional<MindMap::Document> mindMap);
    [[nodiscard]] const std::optional<DashboardState>& Dashboard() const noexcept
    { return dashboard_; }
    [[nodiscard]] CommitResult CommitResearchPage(const std::string& cardId);
    [[nodiscard]] CommitResult CommitDashboard(
        std::optional<DashboardState> candidate);
    [[nodiscard]] const std::optional<MindMap::Document>& MindMap() const noexcept
    { return mindMap_; }
    [[nodiscard]] CommitResult CommitMindMap(
        std::optional<MindMap::Document> candidate);
    // View-only Mind Map changes remain persistent but do not create an Undo
    // checkpoint. The current history snapshot follows the same canonical
    // object so a later Undo cannot resurrect stale camera/page selection.
    void UpdateMindMapView(MindMap::Document candidate);
    void ReplaceDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart);
    void ReplaceDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart,
        std::optional<DashboardState> dashboard);
    void ReplaceDocument(EditorState editor,
        std::optional<DatasetChartState> datasetChart,
        std::optional<DashboardState> dashboard,
        std::optional<MindMap::Document> mindMap);
    [[nodiscard]] bool CanUndo() const noexcept;
    [[nodiscard]] bool CanRedo() const noexcept;
    bool Undo();
    bool Redo();
    [[nodiscard]] std::uint64_t HistoryState() const noexcept;
    void SetHistoryObserver(HistoryObserver observer);
    [[nodiscard]] const DatasetRegistry& Datasets() const noexcept
    { return datasets_; }
    [[nodiscard]] const DatasetConsumerBindings& DatasetBindings() const noexcept
    { return datasetBindings_; }
    [[nodiscard]] CommitResult CommitDatasetRegistry(DatasetRegistry registry,
        DatasetConsumerBindings bindings);
    void ReplaceDatasetRegistry(DatasetRegistry registry,
        DatasetConsumerBindings bindings);

private:
    friend class LiveDocumentController;
    struct DocumentState
    {
        EditorState editor;
        std::optional<DatasetChartState> datasetChart;
        std::optional<DashboardState> dashboard;
        DatasetRegistry datasets;
        DatasetConsumerBindings datasetBindings;
        std::optional<MindMap::Document> mindMap;
        std::uint64_t historyState = 0;
    };
    // Only promote the exact normalized state produced by CommitDocument.
    CommitResult PublishValidated(DocumentState&& validated);
    void EnsureHistory();
    EditorState state_{};
    std::optional<DatasetChartState> datasetChart_;
    std::optional<DashboardState> dashboard_;
    DatasetRegistry datasets_;
    DatasetConsumerBindings datasetBindings_;
    std::optional<MindMap::Document> mindMap_;
    std::uint64_t revision_ = 0;
    std::uint64_t checkedPageRevision_ = 0;
    std::uint32_t checkedPages_ = 0;
    std::vector<DocumentState> history_;
    std::size_t historyCursor_ = 0;
    std::uint64_t nextHistoryState_ = 1;
    HistoryObserver historyObserver_;
};

enum class PlaybackState
{
    Stopped,
    Playing,
    Paused,
    Completed
};

// Clock-free playback state machine.  The application supplies elapsed time
// only while Playing; no hidden timer or Host frame source lives here.
class TemporalPlaybackController
{
public:
    void SetDuration(double seconds) noexcept;
    [[nodiscard]] double Duration() const noexcept;
    [[nodiscard]] double Progress() const noexcept;
    [[nodiscard]] PlaybackState State() const noexcept;
    [[nodiscard]] Workflow::TemporalEvaluationContext Context() const noexcept;

    void SetProgress(double normalized) noexcept;
    enum class Motion { Forward, Reverse, Loop, PingPong };
    void Play() noexcept;
    void Play(Motion direction) noexcept;
    [[nodiscard]] Motion Direction() const noexcept {return motion_;}
    void Pause() noexcept;
    void Stop() noexcept;
    // elapsedSincePlay is measured from the most recent Play/Resume call.
    // Timer callbacks are presentation wake-ups only; delayed callbacks jump
    // directly to the correct monotonic-time position instead of accumulating
    // an assumed per-tick duration.
    [[nodiscard]] bool AdvanceFromPlayStart(
        std::chrono::duration<double> elapsedSincePlay) noexcept;
    [[nodiscard]] bool NeedsPresentationWakeups() const noexcept;

private:
    double durationSeconds_ = 3.0;
    double progress_ = 0.0;
    double playStartProgress_ = 0.0;
    Motion motion_=Motion::Forward;
    PlaybackState state_ = PlaybackState::Stopped;
};

class IVisualOutputSink
{
public:
    virtual ~IVisualOutputSink() = default;
    virtual bool Present(const EditorState& state) = 0;
    virtual void Clear() noexcept = 0;
};

// Standalone output is an application snapshot consumed by the existing
// preview renderer.  It deliberately has no FILTER_ITEM or Host descriptor.
class PreviewVisualOutputSink final : public IVisualOutputSink
{
public:
    bool Present(const EditorState& state) override;
    void Clear() noexcept override;
    [[nodiscard]] const EditorState* Current() const noexcept;

private:
    std::optional<EditorState> current_;
};

// One-bit, latest-state presentation scheduler. Request() returns true only
// for the first dirty transition; subsequent input samples are coalesced until
// the frontend consumes the pending presentation.
class PresentationRequestGate
{
public:
    [[nodiscard]] bool Request() noexcept;
    [[nodiscard]] bool Consume() noexcept;
    [[nodiscard]] bool Pending() const noexcept;

private:
    bool pending_ = false;
};

// Bounded, host-independent frame telemetry.  Frontends measure work with a
// monotonic clock and retain only the latest representative samples; it never
// owns a timer and therefore cannot create an idle render loop.
enum class FramePhase : std::size_t
{
    Candidate,
    Validation,
    WorkflowEvaluation,
    AnimationState,
    ChartAssembly,
    Rasterization,
    FramebufferResize,
    FramebufferClear,
    PrimitiveRasterization,
    TextRendering,
    TextFramebufferCopy,
    TextGdi,
    TextComposite,
    ImageRendering,
    DibPresentation,
    ChromeBufferCreation,
    ChromeBitBlt,
    Presentation,
    ActiveFrameInterval,
    InactiveFrameInterval,
    Count
};

struct FramePhaseStatistics
{
    std::size_t sampleCount = 0;
    double averageMilliseconds = 0.0;
    double p95Milliseconds = 0.0;
    double worstMilliseconds = 0.0;
};

class FramePerformanceProfiler
{
public:
    static constexpr std::size_t kSampleCapacity = 240;

    void Record(FramePhase phase, std::chrono::duration<double> duration) noexcept;
    void RecordPresentationRequest(bool coalesced) noexcept;
    void RecordPaint() noexcept;
    [[nodiscard]] FramePhaseStatistics Statistics(FramePhase phase) const;
    [[nodiscard]] std::uint64_t PresentationRequests() const noexcept
    { return requests_; }
    [[nodiscard]] std::uint64_t CoalescedRequests() const noexcept
    { return coalesced_; }
    [[nodiscard]] std::uint64_t Paints() const noexcept { return paints_; }

private:
    struct Samples
    {
        std::array<double, kSampleCapacity> values{};
        std::size_t count = 0;
        std::size_t next = 0;
    };
    std::array<Samples, static_cast<std::size_t>(FramePhase::Count)> samples_{};
    std::uint64_t requests_ = 0, coalesced_ = 0, paints_ = 0;
};

// Host-independent owner for the existing canonical Workflow model/runtime.
// UI frontends may host the mature editor around this controller; the
// controller itself never calls WindowClient, FILTER_ITEM, or Host progress.
class WorkflowDocumentController
{
public:
    explicit WorkflowDocumentController(Workflow::WorkflowId id);

    [[nodiscard]] Workflow::WorkflowCanvasModel& Model() noexcept;
    [[nodiscard]] const Workflow::WorkflowCanvasModel& Model() const noexcept;
    [[nodiscard]] Workflow::ExecutionResult Evaluate(
        std::optional<Workflow::NodeId> target = std::nullopt);
    [[nodiscard]] Workflow::WorkflowDocumentSnapshot CaptureSnapshot() const;
    [[nodiscard]] Workflow::WorkflowDocumentRestoreResult
        BuildReplacement(const Workflow::WorkflowDocumentSnapshot& snapshot,
            std::unique_ptr<Workflow::WorkflowCanvasModel>& replacement) const;
    void Replace(std::unique_ptr<Workflow::WorkflowCanvasModel> replacement);
    [[nodiscard]] Workflow::WorkflowPresentationHistory& History() noexcept;
    [[nodiscard]] const Workflow::WorkflowPresentationHistory& History() const noexcept;

private:
    std::unique_ptr<Workflow::WorkflowCanvasModel> model_;
    std::unique_ptr<Workflow::WorkflowPresentationHistory> history_;
};

inline constexpr std::uint32_t kBasicSDocumentSchemaVersion = 1;
struct BasicSDocumentSnapshot
{
    std::uint32_t schemaVersion = kBasicSDocumentSchemaVersion;
    EditorState singleChart;
    std::optional<EditorStateSession::DatasetChartState> singleChartDataset;
    Workflow::WorkflowDocumentSnapshot workflow;
    std::optional<DashboardState> dashboard;
    DatasetRegistry datasets;
    DatasetConsumerBindings datasetBindings;
    std::optional<MindMap::Document> mindMap;
};

enum class BasicSDocumentRestoreStatus
{
    Success,
    UnsupportedVersion,
    InvalidEditorState,
    InvalidWorkflow
};

struct BasicSDocumentRestoreResult
{
    BasicSDocumentRestoreStatus status =
        BasicSDocumentRestoreStatus::InvalidEditorState;
    std::wstring error;
    [[nodiscard]] bool IsSuccess() const noexcept
    { return status == BasicSDocumentRestoreStatus::Success; }
};

[[nodiscard]] BasicSDocumentSnapshot CaptureBasicSDocument(
    const EditorStateSession& editor,
    const WorkflowDocumentController& workflow);
[[nodiscard]] BasicSDocumentRestoreResult RestoreBasicSDocumentTransactional(
    const BasicSDocumentSnapshot& snapshot, EditorStateSession& editor,
    WorkflowDocumentController& workflow);

class DocumentSession;

enum class DocumentMutationDomain : std::uint8_t
{
    Main,
    Workflow,
    Dashboard,
    CrossDomain
};

enum class DocumentTransactionStatus : std::uint8_t
{
    Success,
    NoChange,
    AlreadyActive,
    NotActive,
    PreparationFailed,
    ValidationFailed,
    RestoreFailed
};

struct DocumentTransactionResult
{
    DocumentTransactionStatus status = DocumentTransactionStatus::NotActive;
    std::wstring error;
    [[nodiscard]] bool Succeeded() const noexcept
    { return status == DocumentTransactionStatus::Success; }
};

// Coordinates the existing Main and Workflow authorities without owning a
// second copy of either. The bounded global journal stores only participant
// state identities and logical order; ordinary edits remain in their existing
// domain histories. Cross-domain candidates are short-lived value snapshots
// and commit one coordinated checkpoint into both participants.
class LiveDocumentController
{
public:
    static constexpr std::size_t kMaximumHistoryEntries = 128;
    using Prepare = std::function<bool(BasicSDocumentSnapshot&, std::wstring&)>;
    using Validate = std::function<bool(const BasicSDocumentSnapshot&,
        std::wstring&)>;

    LiveDocumentController(EditorStateSession& editor,
        WorkflowDocumentController& workflow,
        DocumentSession* lifecycle = nullptr) noexcept;
    ~LiveDocumentController();
    LiveDocumentController(const LiveDocumentController&) = delete;
    LiveDocumentController& operator=(const LiveDocumentController&) = delete;

    [[nodiscard]] BasicSDocumentSnapshot Capture() const;
    [[nodiscard]] std::uint64_t Revision() const noexcept { return revision_; }
    [[nodiscard]] std::uint64_t TransientEpoch() const noexcept
    { return transientEpoch_; }
    [[nodiscard]] bool IsTransactionActive() const noexcept
    { return transaction_.has_value(); }

    [[nodiscard]] bool CanUndo() const noexcept;
    [[nodiscard]] bool CanRedo() const noexcept;
    [[nodiscard]] bool Undo();
    [[nodiscard]] bool Redo();
    [[nodiscard]] bool UpdateMindMapView(MindMap::Document candidate);
    void MarkSavepoint() noexcept;
    void ResetHistoryBaseline(bool markDirty = false) noexcept;

    [[nodiscard]] DocumentTransactionResult BeginTransaction(std::string label);
    [[nodiscard]] DocumentTransactionResult PrepareTransaction(
        const Prepare& prepare);
    [[nodiscard]] DocumentTransactionResult CommitTransaction(
        const Validate& validate = {});
    void CancelTransaction() noexcept;

    // Save/Open path: validates the complete candidate before replacing either
    // live authority. A successful restore invalidates all transient candidates
    // through TransientEpoch but is clean unless explicitly requested.
    [[nodiscard]] DocumentTransactionResult RestoreSnapshot(
        const BasicSDocumentSnapshot& snapshot, bool markDirty = false);

private:
    struct PendingTransaction
    {
        std::string label;
        BasicSDocumentSnapshot baseline;
        BasicSDocumentSnapshot candidate;
        bool changed = false;
    };
    struct HistoryEntry
    {
        std::string label;
        DocumentMutationDomain domain = DocumentMutationDomain::CrossDomain;
        std::uint64_t mainBefore = 0;
        std::uint64_t mainAfter = 0;
        std::uint64_t workflowBefore = 0;
        std::uint64_t workflowAfter = 0;
        std::uint64_t documentBefore = 0;
        std::uint64_t documentAfter = 0;
    };
    void RecordCommittedMutation(bool markDirty) noexcept;
    void ObserveMainHistory(const EditorStateSession::HistoryEvent& event);
    void ObserveWorkflowHistory(
        const Workflow::WorkflowPresentationHistory::HistoryEvent& event);
    void AppendHistoryEntry(HistoryEntry entry);
    void UpdateDirtyFromSavepoint() noexcept;

    EditorStateSession* editor_ = nullptr;
    WorkflowDocumentController* workflow_ = nullptr;
    DocumentSession* lifecycle_ = nullptr;
    std::optional<PendingTransaction> transaction_;
    std::vector<HistoryEntry> history_;
    std::size_t historyCursor_ = 0;
    std::uint64_t nextDocumentState_ = 2;
    std::uint64_t currentDocumentState_ = 1;
    std::uint64_t savedDocumentState_ = 1;
    bool executingHistory_ = false;
    std::uint64_t revision_ = 0;
    std::uint64_t transientEpoch_ = 0;
    DocumentMutationDomain lastMutationDomain_ =
        DocumentMutationDomain::CrossDomain;
};

enum class ResolvedVisualOutputStatus
{
    Resolved,
    Missing,
    Ambiguous,
    Invalid,
    Unsupported
};

struct ResolvedChartOutput
{
    Workflow::NodeId owner;
    EditorState state;
    std::optional<DataModel::ResolvedChartPresentation> datasetPresentation;
};
struct ResolvedGeneratedOutput { Workflow::GeneratedVisualResult generated; };
struct ResolvedPresentationOutput
{
    Workflow::ResolvedVisualPresentation presentation;
};
struct ResolvedCompositeOutput { Workflow::CompositeNodeState composite; };
using ResolvedVisualPayload = std::variant<std::monostate, ResolvedChartOutput,
    ResolvedGeneratedOutput, ResolvedPresentationOutput,
    ResolvedCompositeOutput>;

struct ResolvedVisualOutput
{
    ResolvedVisualOutputStatus status = ResolvedVisualOutputStatus::Missing;
    Workflow::NodeId requestedNodeId;
    ResolvedVisualPayload payload;
    [[nodiscard]] bool IsResolved() const noexcept
    { return status == ResolvedVisualOutputStatus::Resolved && payload.index() != 0; }
};

// Application-owned output boundary. It resolves canonical Workflow state
// only; preview/export/Host adapters decide how to present the tagged result.
class WorkflowProjectionController
{
public:
    [[nodiscard]] ResolvedVisualOutput Resolve(
        const Workflow::WorkflowRuntime& runtime,
        const Workflow::WorkflowInstanceStore& store,
        const Workflow::NodeId& requested,
        Workflow::TemporalEvaluationContext temporal,
        Workflow::ResolvedVisualPresentationTiming* timing = nullptr) const;
};

// Projects an editor-local Workflow preview clock into the legacy chart
// animation percentage consumed by Animation::BuildRenderState.  Callers must
// apply this to a frame copy: playback time is presentation state and must not
// become canonical Workflow document state.
[[nodiscard]] bool ApplyWorkflowPreviewTime(EditorState& frame,
    Workflow::TemporalEvaluationContext temporal) noexcept;
}
