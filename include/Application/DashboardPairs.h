#pragma once
#include "DatasetInspection.h"
#include <set>

namespace Application {
struct PairPlan {
    std::vector<size_t> eligible;
    size_t count=0;
    std::optional<size_t> locked;
    // Generate only the requested page, no cell reads or projection allocations.
    std::vector<std::pair<size_t,size_t>> Page(size_t offset,size_t limit) const{
        std::vector<std::pair<size_t,size_t>> out;
        if(offset>=count)return out;
        for(size_t i=0;i<eligible.size() && out.size()<limit;++i){
            if(locked){
                if(eligible[i]==*locked)continue;
                if(offset){--offset;continue;}
                out.emplace_back(*locked,eligible[i]);continue;
            }
            auto n=eligible.size()-1-i;
            if(offset>=n){offset-=n;continue;}
            for(size_t j=i+1+offset;j<eligible.size() && out.size()<limit;++j)
                out.emplace_back(eligible[i],eligible[j]);
            offset=0;
        }
        return out;
    }
};
inline PairPlan PlanPairs(const DataModel::TypedDataset& d,std::optional<size_t> locked={},
    const std::set<std::string>& excluded={})
{
    PairPlan p;p.locked=locked;
    for(size_t i=0;i<d.columns.size();++i){
        const auto& col=d.columns[i];
        auto role=DataModel::SuggestRole(col);
        if(role==DataModel::SuggestedRole::Quantitative && !excluded.contains(col.id))
            p.eligible.push_back(i);
    }
    auto n=p.eligible.size();
    if(locked && std::find(p.eligible.begin(),p.eligible.end(),*locked)==p.eligible.end())return {};
    if(n>1)p.count=locked?n-1:n*(n-1)/2;
    return p;
}
}
