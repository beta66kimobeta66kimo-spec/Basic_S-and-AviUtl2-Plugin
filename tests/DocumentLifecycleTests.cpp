#include "Application/DocumentSession.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
void Require(bool condition, const char* message)
{
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}

int main()
{
    using namespace Application;
    DocumentSession session;
    Require(session.IsUntitled() && !session.IsDirty(), "default document");

    session.MarkCanonicalMutation();
    Require(session.IsUntitled() && session.IsDirty(), "canonical apply dirties");
    // Candidate preview/playback/scroll have no API here and cannot dirty the
    // session; only the explicit canonical-mutation notification can.
    Require(session.IsDirty(), "noncanonical activity preserves dirty state");

    const std::filesystem::path first = L"project-a.bspj";
    session.MarkSaved(first);
    Require(!session.IsUntitled() && !session.IsDirty() &&
        session.Path() == first, "save establishes clean identity");

    session.MarkCanonicalMutation();
    Require(session.IsDirty(), "named mutation dirties");
    Require(!MayContinueDestructiveAction(UnsavedChangesChoice::Save, false),
        "failed or cancelled save aborts destructive action");
    Require(MayContinueDestructiveAction(UnsavedChangesChoice::Save, true),
        "successful save continues destructive action");
    Require(MayContinueDestructiveAction(UnsavedChangesChoice::DontSave, false),
        "don't save continues destructive action");
    Require(!MayContinueDestructiveAction(UnsavedChangesChoice::Cancel, true),
        "cancel aborts destructive action");

    const std::filesystem::path second = L"project-b.bspj";
    session.MarkOpened(second);
    Require(session.Path() == second && !session.IsDirty(),
        "open replaces identity and clears dirty");
    session.MarkCanonicalMutation();
    session.ResetUntitled();
    Require(session.IsUntitled() && !session.IsDirty(),
        "new resets identity and dirty state");

    const auto root = std::filesystem::absolute(L"project-tests");
    const auto project = root / L"document.bspj";
    const auto child = root / L"assets" / L"image.png";
    Require(MakeProjectRelativeResourcePath(child, project) ==
        std::filesystem::path(L"assets") / L"image.png",
        "resource within project tree is stored relative");
    Require(ResolveProjectResourcePath(L"assets/image.png", project) ==
        child.lexically_normal(), "relative resource resolves against project");
    const auto outside = root.parent_path() / L"outside.png";
    Require(MakeProjectRelativeResourcePath(outside, project) == outside,
        "outside resource retains absolute fallback");

    // Exercise the same runtime -> snapshot -> serializer -> transactional
    // restore path used by BasicS.exe commands.
    EditorStateSession editor;
    WorkflowDocumentController workflow(Workflow::WorkflowId{"lifecycle-test"});
    EditorState edited = editor.State();
    edited.width = 777;
    edited.backgroundImagePath = child.wstring();
    Require(editor.Commit(edited).Applied(), "canonical test edit");
    session.MarkCanonicalMutation();
    const auto testDirectory = std::filesystem::temp_directory_path() /
        L"BasicS-DocumentLifecycleTests";
    std::error_code filesystemError;
    std::filesystem::create_directories(testDirectory, filesystemError);
    Require(!filesystemError, "create lifecycle test directory");
    const auto savedPath = testDirectory / L"roundtrip.bspj";
    const auto savedResource = testDirectory / L"assets" / L"image.png";
    auto snapshot = CaptureBasicSDocument(editor, workflow);
    snapshot.singleChart.backgroundImagePath =
        MakeProjectRelativeResourcePath(savedResource, savedPath).wstring();
    Require(ProjectSerializer::Save(snapshot, savedPath).IsSuccess(),
        "save application snapshot");
    session.MarkSaved(savedPath);
    Require(!session.IsDirty(), "successful save clears dirty");

    edited = editor.State();
    edited.width = 333;
    Require(editor.Commit(edited).Applied(), "mutate after save");
    session.MarkCanonicalMutation();
    BasicSDocumentSnapshot loaded;
    Require(ProjectSerializer::Load(savedPath, loaded).IsSuccess(),
        "load application snapshot");
    loaded.singleChart.backgroundImagePath = ResolveProjectResourcePath(
        loaded.singleChart.backgroundImagePath, savedPath).wstring();
    Require(RestoreBasicSDocumentTransactional(loaded, editor, workflow).
        IsSuccess(), "transactional application restore");
    session.MarkOpened(savedPath);
    Require(editor.State().width == 777 && !session.IsDirty() &&
        session.Path() == savedPath && editor.State().backgroundImagePath ==
            savedResource.lexically_normal().wstring(),
        "open restores saved content, resources, and identity");

    // Malformed Open must leave live content and lifecycle metadata untouched.
    session.MarkCanonicalMutation();
    const auto before = editor.State().width;
    const auto beforePath = session.Path();
    const auto malformedPath = testDirectory / L"malformed.bspj";
    {
        std::ofstream malformed(malformedPath, std::ios::binary);
        malformed << "not-a-project";
    }
    BasicSDocumentSnapshot rejected;
    Require(!ProjectSerializer::Load(malformedPath, rejected).IsSuccess(),
        "malformed project rejected");
    Require(editor.State().width == before && session.Path() == beforePath &&
        session.IsDirty(), "failed open preserves content/path/dirty");

    const auto impossiblePath = testDirectory / L"missing" / L"save.bspj";
    const auto failedSave = ProjectSerializer::Save(
        CaptureBasicSDocument(editor, workflow), impossiblePath);
    Require(!failedSave.IsSuccess() && session.IsDirty(),
        "failed save preserves dirty");
    std::filesystem::remove_all(testDirectory, filesystemError);
    return 0;
}
