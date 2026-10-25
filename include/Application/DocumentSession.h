#pragma once

#include <filesystem>
#include <optional>

namespace Application
{
enum class UnsavedChangesChoice
{
    Save,
    DontSave,
    Cancel
};

// Application-owned lifecycle metadata only. Semantic document content stays
// in EditorStateSession and WorkflowDocumentController.
class DocumentSession
{
public:
    [[nodiscard]] bool IsUntitled() const noexcept { return !path_.has_value(); }
    [[nodiscard]] bool IsDirty() const noexcept { return dirty_; }
    [[nodiscard]] const std::optional<std::filesystem::path>& Path() const noexcept
    { return path_; }

    void MarkCanonicalMutation() noexcept { dirty_ = true; }
    // The document history coordinator is the authority for whether the
    // current branch is at its saved state.  This does not change the path.
    void SetHistoryDirty(bool dirty) noexcept { dirty_ = dirty; }
    void ResetUntitled() noexcept { path_.reset(); dirty_ = false; }
    void MarkOpened(std::filesystem::path path);
    void MarkSaved(std::filesystem::path path);

private:
    std::optional<std::filesystem::path> path_;
    bool dirty_ = false;
};

// Pure policy used by the Win32 shell after its Save command has completed.
[[nodiscard]] bool MayContinueDestructiveAction(
    UnsavedChangesChoice choice, bool saveSucceeded) noexcept;

// Schema-v1 external-resource policy: save a resource relative only when it
// is inside the project directory; otherwise retain the absolute fallback.
[[nodiscard]] std::filesystem::path MakeProjectRelativeResourcePath(
    const std::filesystem::path& resource,
    const std::filesystem::path& projectFile);
[[nodiscard]] std::filesystem::path ResolveProjectResourcePath(
    const std::filesystem::path& stored,
    const std::filesystem::path& projectFile);
}
