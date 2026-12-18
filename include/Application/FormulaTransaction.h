#pragma once
#include "ResearchFormula.h"

namespace Application { class EditorStateSession; }
namespace Research {
inline constexpr char FormulaMethod[]="basic.formula.v1";
struct Definition {
    std::string id;
    Formula formula;
    DataModel::DatasetId output;
    std::string column, name;
    std::optional<std::string> unit;
    Statistics::Update update=Statistics::Update::Fixed;
    Probability::Nature nature=Probability::Nature::Unknown;
    std::string modelId; // reject unresolved model references
    std::array<int,4> types{-1,-1,-1,-1};
};
enum class Code { Ready, Applied, Invalid, Stale, Cancelled, Denied, Budget, Conflict };
enum class Effect { AppendColumn, CreateDataset };
struct Report {
    Code code=Code::Invalid;
    std::string detail;
    bool unitsUnchecked=false;
    size_t rows=0,missing=0;
    double queueMs=0,parseMs=0,evaluateMs=0,stageMs=0,commitMs=0;
};
class Preview {
    Definition definition;
    Application::DatasetRegistry before,after;
    Report report;
    std::stop_token cancellation;
    Preview()=default;
public:
    static std::future<Preview> Prepare(Application::DatasetRegistry,Definition,std::stop_token={});
    const Report& status() const {return report;}
    const Definition& specification() const {return definition;}
    Effect effect() const {return definition.output==definition.formula.dataset?
        Effect::AppendColumn:Effect::CreateDataset;}
    const Application::DatasetRecord* output() const {
        return report.code==Code::Ready?after.Resolve(definition.output):nullptr;
    }
    Report apply(Application::EditorStateSession&,bool allowWrite);
    // Consume once inside the owner's isolated LiveDocument transaction.
    bool stage(Application::DatasetRegistry& candidate) && {
        if(report.code!=Code::Ready||cancellation.stop_requested()||candidate!=before)return false;
        candidate=std::move(after);
        report.code=Code::Conflict; // consumed, outer transaction still owns the decision
        return true;
    }
};
std::vector<Definition> Definitions(const DataModel::TypedDataset&);
bool HasFormula(const DataModel::TypedDataset&);
using Records=std::map<DataModel::DatasetId,Application::DatasetRecord>;
bool ValidateGraph(const Records&,std::string* error);
Application::DatasetRegistryResult Refresh(Records&,const Records& previous,const DataModel::DatasetId&);
}
