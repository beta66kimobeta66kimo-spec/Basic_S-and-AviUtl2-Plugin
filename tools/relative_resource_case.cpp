// Local fixture for relocation testing. Run in a fresh scratch directory.
#include "Application/DocumentSession.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include <filesystem>
int main(int argc, char** argv) {
    using namespace Application;
    const auto path = std::filesystem::current_path() / L"relative.bspj";
    if (std::filesystem::exists(path)) return 2;
    EditorStateSession editor;
    WorkflowDocumentController workflow(Workflow::WorkflowId{"relative-resource"});
    auto snapshot = CaptureBasicSDocument(editor, workflow);
    auto& chart = snapshot.singleChart;
    chart.backgroundImageEnabled = 1;
    chart.backgroundImagePath = MakeProjectRelativeResourcePath(
        path.parent_path() / L"assets" / L"reference.png", path).wstring();
    if (std::filesystem::path(chart.backgroundImagePath).is_absolute()) return 3;
    if (argc==2) {
        const std::string mode(argv[1]);
        if (mode=="absolute") chart.backgroundImagePath=(path.parent_path()/L"assets"/L"reference.png").wstring();
        else if (mode=="multi") {
            snapshot.dashboard.emplace();
            auto other=chart;
            other.backgroundImagePath=L"assets/second.png";
            // A visible chart would also require a valid data binding.
            // This stored, hidden card must still survive relocation.
            snapshot.dashboard->cards.push_back({"aux",0,false,L"Second",other,{}});
        } else return 5;
    }
    return ProjectSerializer::Save(snapshot,path).IsSuccess() ? 0 : 4;
}
