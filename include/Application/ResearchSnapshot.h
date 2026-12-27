// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/DatasetRegistry.h"
#include <charconv>
#include <set>

namespace Application::SnapshotHistory {
// Lightweight index over persisted records. Never re-interpret an unknown recipe.
enum class State { Unknown, Current, Changed, Missing, Edited, Cycle, Upstream };
struct Reference {
    DatasetId source;
    std::string method;
    uint64_t revision{};
    bool live{},analysis{};
    std::vector<std::string> columns;
    int replay{};
};
inline uint64_t natural(std::string_view text){
    if(text.empty())return 0;
    uint64_t v=0;auto last=text.data()+text.size();
    auto n=std::from_chars(text.data(),last,v);
    return n.ec==std::errc{}&&n.ptr==last?v:0;
}
inline Reference describe(const DatasetRecord& r){
    Reference ref;
    auto& fields=r.analysis.Fields();
    if(!fields.empty()){
        if(fields.size()<10||fields[0]!="H1"||(fields[9]!="0"&&fields[9]!="1"))return {};
        ref.analysis=true;ref.source.value=fields[5];ref.method=fields[2];
        ref.revision=natural(fields[6]);ref.live=fields[9]=="0";return ref;
    }
    if(r.dataset.lineage.size()!=1)return {};
    auto& line=r.dataset.lineage.front();ref.source.value=line.sourceDatasetId;
    std::string_view s=line.transformationId;
    auto at=s.find(".v1@");if(at==s.npos)return ref;
    ref.method=s.substr(0,at);s.remove_prefix(at+4);
    auto end=s.find_first_of("/;");
    ref.revision=natural(s.substr(0,end));
    if(!ref.revision||end==s.npos)return ref;
    s.remove_prefix(end);
    const std::pair<const char*,int> recipes[]={{"Frames.Grid",566},{"Frames.Wave",567},{"Frames.Static",568},
        {"Time.RevealPair",580},{"Time.CursorPair",581},{"Time.WindowPair",582},{"Time.Reveal",573},{"Time.Cursor",574},{"Time.Window",575},{"Fit.ExponentialLogOLS",565},{"Fit.ExponentialNLS",583},{"Fit.ExponentialWNLS",584},{"Fit.CompareResponse",585},{"Fit.ErrorGrid",586}};
    for(auto [name,cmd]:recipes)if(ref.method==name){
        size_t expected=cmd==566?4:cmd==567||cmd==568||((cmd>=580&&cmd<=582)||cmd==584)?3:2;
        for(size_t i=0;i<expected;i++){
            if(!s.starts_with('/'))return ref;
            s.remove_prefix(1);auto colon=s.find(':');if(colon==s.npos)return ref;
            auto n=natural(s.substr(0,colon));s.remove_prefix(colon+1);
            if(!n||n>s.size())return ref;
            ref.columns.emplace_back(s.substr(0,size_t(n)));s.remove_prefix(size_t(n));
        }
        if(s.empty())ref.replay=cmd;
    }
    return ref;
}
inline State status(const DatasetRegistry& db,const DatasetRecord& r,const Reference& ref){
    if(!ref.analysis&&r.revision!=1)return State::Edited;
    // Only audited single-parent recipes carry a revision. Unknown lineage
    // is not evidence of freshness. Walk IDs, never clone datasets or recurse.
    std::set<std::string> visited{r.id.value};
    auto edge=ref;
    State result=State::Current;
    for(;;){
        if(!edge.revision||edge.source.value.empty())return State::Unknown;
        if(!visited.insert(edge.source.value).second)return State::Cycle;
        auto parent=db.Resolve(edge.source);
        if(!parent)return State::Missing;
        if(parent->revision!=edge.revision)
            result=visited.size()==2?State::Changed:State::Upstream;
        if(parent->analysis.Fields().empty()&&parent->dataset.lineage.empty())return result;
        edge=describe(*parent);
        if(!edge.analysis&&parent->revision!=1)result=State::Upstream;
    }
}
}
