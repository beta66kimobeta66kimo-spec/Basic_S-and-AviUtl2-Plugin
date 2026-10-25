#pragma once

#include "EditorState.h"
#include "Workflow/WorkflowEditorBinding.h"

#include <optional>
#include <string>

namespace Application
{
// Shared projection primitives used by both hosted editors and the resolved
// output controller.  Keeping them here prevents WindowClient/Standalone from
// growing separate Workflow-to-EditorState mappings.
void ProjectWorkflowData(EditorState& state,
    const Workflow::DataResourceState& resource);
void ProjectWorkflowVisual(EditorState& state,
    const Workflow::VisualNodeState& visual);

class IWorkflowEditorFrontend
{
public:
    virtual ~IWorkflowEditorFrontend() = default;
    virtual bool PresentWorkflowCandidate(const EditorState& state) = 0;
    virtual void WorkflowEditorStatus(std::wstring_view message,
        bool error) = 0;
};

// One Host-neutral authority for Workflow node <-> EditorState mapping.
// Frontends own presentation and final output; this adapter owns neither HWND
// nor FILTER_ITEM/EDIT_SECTION/Formal transport.
class WorkflowEditorAdapter
{
public:
    explicit WorkflowEditorAdapter(Workflow::WorkflowEditorBinding& binding,
        IWorkflowEditorFrontend* frontend = nullptr) noexcept;

    void SetFrontend(IWorkflowEditorFrontend* frontend) noexcept;
    void Activate(const Workflow::WorkflowEditorContext& context,
        Workflow::WorkflowInstanceStore& store,
        Workflow::WorkflowRuntime& runtime) noexcept;
    void Clear() noexcept;

    [[nodiscard]] const Workflow::WorkflowEditorContext& Context() const noexcept;
    [[nodiscard]] Workflow::EditorTarget EditorPage() const noexcept;
    [[nodiscard]] bool Load(EditorState& state, std::wstring& error) const;
    [[nodiscard]] bool Preview(const EditorState& candidate,
        std::wstring& error);
    [[nodiscard]] bool Apply(const EditorState& candidate,
        std::wstring& error);

private:
    [[nodiscard]] bool ApplyData(const EditorState& candidate) const;
    [[nodiscard]] bool ApplyVisual(const EditorState& candidate) const;

    Workflow::WorkflowEditorBinding* binding_ = nullptr;
    Workflow::WorkflowRuntime* runtime_ = nullptr;
    IWorkflowEditorFrontend* frontend_ = nullptr;
};
}
