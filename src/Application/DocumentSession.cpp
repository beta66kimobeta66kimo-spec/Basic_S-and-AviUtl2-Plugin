#include "Application/DocumentSession.h"

namespace Application
{
void DocumentSession::MarkOpened(std::filesystem::path path)
{
    path_ = std::move(path);
    dirty_ = false;
}

void DocumentSession::MarkSaved(std::filesystem::path path)
{
    path_ = std::move(path);
    dirty_ = false;
}

bool MayContinueDestructiveAction(
    UnsavedChangesChoice choice, bool saveSucceeded) noexcept
{
    switch (choice)
    {
    case UnsavedChangesChoice::Save: return saveSucceeded;
    case UnsavedChangesChoice::DontSave: return true;
    case UnsavedChangesChoice::Cancel: return false;
    }
    return false;
}

std::filesystem::path MakeProjectRelativeResourcePath(
    const std::filesystem::path& resource,
    const std::filesystem::path& projectFile)
{
    if (resource.empty()) return resource;
    std::error_code error;
    const auto absoluteResource = resource.is_absolute() ? resource :
        std::filesystem::absolute(resource, error);
    if (error) return resource;
    const auto absoluteProject = std::filesystem::absolute(projectFile, error);
    if (error) return absoluteResource;
    const auto directory = absoluteProject.parent_path().lexically_normal();
    const auto relative = std::filesystem::relative(
        absoluteResource, directory, error);
    if (error || relative.empty() || *relative.begin() == L"..")
        return absoluteResource;
    return relative.lexically_normal();
}

std::filesystem::path ResolveProjectResourcePath(
    const std::filesystem::path& stored,
    const std::filesystem::path& projectFile)
{
    if (stored.empty() || stored.is_absolute()) return stored;
    std::error_code error;
    const auto absoluteProject = std::filesystem::absolute(projectFile, error);
    if (error) return stored;
    return (absoluteProject.parent_path() / stored).lexically_normal();
}
}
