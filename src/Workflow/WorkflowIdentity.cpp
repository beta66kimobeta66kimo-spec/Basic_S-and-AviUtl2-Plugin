#include "Workflow/WorkflowIdentity.h"

#include <cctype>

namespace Workflow
{
bool IsValidStableIdText(std::string_view value) noexcept
{
    if (value.empty() || value.size() > 128) return false;
    for (const unsigned char character : value)
    {
        if (!(std::isalnum(character) || character == '_' || character == '-' ||
            character == '.' || character == ':')) return false;
    }
    return true;
}
}
