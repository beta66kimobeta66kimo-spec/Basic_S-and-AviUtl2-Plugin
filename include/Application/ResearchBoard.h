#pragma once
#include "Application/DashboardPairs.h"
#include "CoordinateQuery.h"

namespace Research {
struct Candidate {
    DataModel::DatasetId source;
    uint64_t revision;
    std::string x,y;
    std::string reason;
};
// Confirmed roles are keyed by stable column ID. Suggestions alone cannot admit an identifier.
inline std::vector<Candidate> Candidates(const Statistics::Input& input,
    const std::map<std::string,Probability::Variable>& roles,size_t offset,size_t limit,
    std::optional<std::string> fixedX={}){
    Application::PairPlan plan;
    auto& cols=input.Dataset().columns;
    for(size_t i=0;i<cols.size();++i){
        auto it=roles.find(cols[i].id);
        if(it==roles.end()||it->second.role!=Probability::Role::Quantitative||
           it->second.nature==Probability::Nature::NotApplicable||
           it->second.nature==Probability::Nature::Mixed||
           !DataModel::IsMeasureCandidate(cols[i]))continue;
        if(fixedX==cols[i].id)plan.locked=i;
        plan.eligible.push_back(i);
    }
    size_t n=plan.eligible.size();
    if(n<2||(fixedX&&!plan.locked))return {};
    plan.count=plan.locked?n-1:n*(n-1)/2;
    std::vector<Candidate> result;
    for(auto [a,b]:plan.Page(offset,(std::min)(limit,size_t(50))))
        result.push_back({input.Id(),input.Revision(),cols[a].id,cols[b].id,"confirmed.quantitative.pair"});
    return result;
}
struct Selection {
    Candidate origin;
    std::set<uint64_t> members; // all contributors, never a representative row
};
inline std::vector<size_t> ResolveSelection(const Selection& pick,const Statistics::Input& input){
    if(input.Id()!=pick.origin.source||input.Revision()!=pick.origin.revision)
        throw std::invalid_argument("Stale or unrelated selection");
    const auto& d=input.Dataset();
    for(auto& id:{pick.origin.x,pick.origin.y})
        if(std::none_of(d.columns.begin(),d.columns.end(),[&](auto& col){return col.id==id;}))
            throw std::invalid_argument("Missing selection column");
    std::vector<size_t> matches;
    for(size_t i=0;i<d.rows.size();++i)
        if(pick.members.contains(d.rows[i].stableId))matches.push_back(i);
    if(matches.size()!=pick.members.size())throw std::invalid_argument("Missing selection member");
    return matches;
}
// A screen-space brush is converted once into stable row identities.
// Only raw, exactly representable XY pairs may contribute.
inline std::pair<size_t,size_t> PairIndices(const Candidate& origin,const Statistics::Input& input){
    if(origin.source!=input.Id()||origin.revision!=input.Revision())
        throw std::invalid_argument("Stale or unrelated brush");
    const auto& cols=input.Dataset().columns;
    auto index=[&](const auto& id){
        for(size_t i=0;i<cols.size();++i)if(cols[i].id==id)return i;
        throw std::invalid_argument("Unresolved brush column");
    };
    return {index(origin.x),index(origin.y)};
}
template<class Contains>
Selection Brush(const Candidate& origin,const Statistics::Input& input,Contains contains){
    const auto [x,y]=PairIndices(origin,input);
    Selection pick{origin,{}};
    for(const auto& row:input.Dataset().rows){
        auto u=DataModel::ExactNumericProjection(row.cells.at(x));
        auto v=DataModel::ExactNumericProjection(row.cells.at(y));
        if(u&&v&&contains(*u,*v))pick.members.insert(row.stableId);
    }
    return pick;
}
struct Tile {
    std::string id;
    int x,y,width,height;
};
inline std::vector<std::string> Visible(const std::vector<Tile>& tiles,Tile view,size_t budget){
    auto valid=[](const Tile& t){return t.width>0&&t.height>0;};
    if(!valid(view))throw std::invalid_argument("Invalid viewport");
    std::vector<std::string> result;
    std::set<std::string> ids;
    for(auto& t:tiles){
        if(!valid(t)||t.id.empty()||!ids.insert(t.id).second)throw std::invalid_argument("Invalid tile");
        if(result.size()<budget&&t.x<int64_t(view.x)+view.width&&view.x<int64_t(t.x)+t.width&&
           t.y<int64_t(view.y)+view.height&&view.y<int64_t(t.y)+t.height)result.push_back(t.id);
    }
    return result;
}
struct RatioMarker {
    std::string id,tick;
    double fraction;
    Roots resolve(const std::function<double(double)>& f,double reference,Search range) const {
        if(id.empty()||!(fraction>0&&fraction<=1)||!std::isfinite(reference)||reference==0)
            throw std::invalid_argument("Invalid marker");
        range.target=reference*fraction;
        return Intersections(f,range);
    }
};
}
