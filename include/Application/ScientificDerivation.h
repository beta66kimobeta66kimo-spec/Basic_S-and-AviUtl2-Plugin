// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Application/ScientificModels.h"
#include "Application/DatasetRegistry.h"
#include <bit>
#include <sstream>
#include <charconv>
#include <set>
#include <map>
#include <tuple>

namespace ScientificData::Models {
enum class Operation { MM,Competitive,IV,Oral,Simplex,Normalize };
struct DrugReference {
    // Schema hints only. Identifiers are never interpreted as model parameters.
    std::string kind;
    std::vector<std::string> warnings;
    std::string mappingVersion="tw-columns/v1";
    std::map<std::string,std::string> roles;
};
inline DrugReference classify(const DataModel::TypedDataset& data){
    DrugReference out;
    std::map<std::string,std::string> labels{{"\xe8\x97\xa5\xe5\x93\x81\xe4\xbb\xa3\xe8\x99\x9f","code"},{"\xe8\xa8\xb1\xe5\x8f\xaf\xe8\xad\x89\xe5\xad\x97\xe8\x99\x9f","permit"},
        {"ATC\xe4\xbb\xa3\xe7\xa2\xbc","atc"},{"\xe8\x97\xa5\xe5\x93\x81\xe4\xb8\xad\xe6\x96\x87\xe5\x90\x8d\xe7\xa8\xb1","name"},{"\xe4\xb8\xad\xe6\x96\x87\xe5\x93\x81\xe5\x90\x8d","name"},{"\xe6\x88\x90\xe5\x88\x86","ingredient"},
        {"\xe8\xa6\x8f\xe6\xa0\xbc\xe9\x87\x8f","strength"},{"\xe8\xa6\x8f\xe6\xa0\xbc\xe5\x96\xae\xe4\xbd\x8d","unit"},{"\xe5\x8a\x91\xe5\x9e\x8b","form"},{"\xe8\xa3\xbd\xe9\x80\xa0\xe5\xbb\xa0\xe5\x90\x8d\xe7\xa8\xb1","manufacturer"},
        {"\xe8\xa8\xbb\xe9\x8a\xb7\xe7\x8b\x80\xe6\x85\x8b","status"},{"\xe6\x94\xaf\xe4\xbb\x98\xe5\x83\xb9","payment"}};
    for(auto& c:data.columns)if(auto it=labels.find(c.displayName);it!=labels.end()){
        if(!out.roles.emplace(it->second,c.id).second)out.roles[it->second].clear();
    }
    if(out.roles.contains("permit"))out.kind="Permit-like";
    else if(out.roles.contains("code"))out.kind="Reimbursement-like";
    else if(out.roles.contains("atc"))out.kind="ATC-like";
    else if(out.roles.contains("ingredient"))out.kind="Ingredient-like";
    if(!out.kind.empty()){
        for(auto& [role,id]:out.roles){
            if(id.empty()){out.warnings.push_back("Ambiguous "+role);continue;}
            if(role=="code"||role=="permit"||role=="atc")
                for(auto& c:data.columns)if(c.id==id&&c.valueType!=DataModel::DatasetValueType::Textual)
                    out.warnings.push_back("Verify raw identifier as text: "+role);
        }
        if(!out.roles.contains("name"))out.warnings.push_back("Check name field / schema version");
        if(out.roles.contains("strength")&&!out.roles.contains("unit"))out.warnings.push_back("Strength unit not mapped");
        if(out.roles.contains("permit")&&out.roles.contains("code"))out.warnings.push_back("Mixed permit and payment identifiers");
    }
    return out;
}
struct Quality {
    size_t missing{},invalid{},duplicateRows{};
    bool scanned=false;
};
template<class Cancel> Quality audit(const DataModel::TypedDataset& data,Cancel cancelled){
    Quality q;
    if(data.columns.empty()||data.rows.size()>250000/data.columns.size())return q;
    auto less=[&](size_t x,size_t y){
        auto& a=data.rows[x].cells;auto& b=data.rows[y].cells;
        for(size_t i=0;i<a.size();++i){
            auto key=[](const auto& c){
                return std::tuple(c.status,c.payloadKind,std::bit_cast<uint64_t>(c.value),
                    c.temporalValue,std::string_view(c.textValue));
            };
            auto u=key(a[i]),v=key(b[i]);if(u!=v)return u<v;
        }
        return false;
    };
    std::set<size_t,decltype(less)> unique(less);
    for(size_t j=0;j<data.rows.size();++j){
        if(j%128==0&&cancelled())return {};
        if(data.rows[j].cells.size()!=data.columns.size())return {};
        for(auto& cell:data.rows[j].cells){
            if(cell.status==DataModel::DatasetCellStatus::Missing)++q.missing;
            else if(cell.status!=DataModel::DatasetCellStatus::Finite)++q.invalid;
        }
        if(!unique.insert(j).second)++q.duplicateRows;
    }
    q.scanned=true;return q;
}
struct SourceEvidence {
    std::string dataset,organization,name,url,retrieved,updated,license,licenseVersion,hash,
        schema,origin="Unknown",licenseReview="Unreviewed",validation="Not independently verified";
    uint64_t revision{};
    std::vector<DataModel::DatasetLineageEntry> history;
    std::vector<std::string> warnings;
    std::string result,model,limitations;
    DrugReference reference;
};
inline SourceEvidence evidence(const Application::DatasetRecord& r){
    SourceEvidence e;e.dataset=r.id.value;e.revision=r.revision;e.history=r.dataset.lineage;
    e.name=r.dataset.sourceId;e.reference=classify(r.dataset);
    for(auto& c:r.dataset.columns)e.schema+=std::to_string(c.id.size())+":"+c.id+"="+std::to_string(int(c.valueType))+";";
    e.warnings=e.reference.warnings;
    if(!e.history.empty())e.result=e.history.back().transformationId;
    if(e.result.starts_with("PK.")||e.result.starts_with("MM.")||e.result.starts_with("Ternary.")){
        e.model=e.result.substr(0,e.result.find('@'));
        e.limitations="Research and education only; verify inputs and units";
    }
    e.warnings.push_back("Source and license unconfirmed; do not redistribute");
    return e;
}
inline double scalar(const DataModel::DatasetCell& c){
    if(auto n=c.IntegerValue()){
        require(*n>=-9007199254740992LL&&*n<=9007199254740992LL,"Integer precision");
        return double(*n);
    }
    require(c.status==DataModel::DatasetCellStatus::Finite&&c.payloadKind==DataModel::DatasetCellPayloadKind::Numeric,
        "Finite numeric values required; check missing/invalid values");
    return finiteValue(c.value);
}
// Column IDs are scoped to one immutable source revision. Empty I is an
// explicit full-dataset choice for MM, never a fallback for failed lookup.
struct EnzymeBinding {
    Application::DatasetId dataset;
    uint64_t revision{};
    std::array<std::string,3> ids{};
    bool zh=false;
    bool groups=false;
    std::string spec;
};
inline bool modelNumeric(const DataModel::DatasetColumn& c){
    return c.valueType==DataModel::DatasetValueType::Numeric||c.valueType==DataModel::DatasetValueType::Int64;
}
inline std::string modelUnit(const DataModel::DatasetColumn& c){
    if(c.unit&&!c.unit->empty())return *c.unit;
    if(c.displayName.ends_with("_mM"))return "mM";
    if(c.displayName.ends_with("_mM_s"))return "mM/s";
    if(c.displayName.ends_with("_umol_min"))return "umol/min";
    return {};
}
inline EnzymeBinding suggestEnzyme(const Application::DatasetRecord& r){
    EnzymeBinding b{r.id,r.revision};
    std::array<unsigned,3> matches{};
    for(auto& c:r.dataset.columns)if(modelNumeric(c)){
        auto name=c.displayName;
        for(auto& ch:name)if(ch>='A'&&ch<='Z')ch+=32;
        int role=(name=="s"||name=="substrate_mm"||name=="substrate")?0:
                 (name=="v"||name=="rate_mm_s"||name=="velocity_umol_min"||name=="velocity")?1:
                 (name=="i"||name=="inhibitor_mm"||name=="inhibitor")?2:-1;
        if(role>=0){
            auto& id=b.ids[role];
            if(++matches[role]==1)id=c.id;
            else id.clear();
        }
    }
    return b;
}
inline std::string enzymePrefix(bool comp,uint64_t rev){
    return std::string(comp?"MM.Competitive.v1@":"MM.v1@")+std::to_string(rev);
}
inline std::optional<EnzymeBinding> savedEnzyme(const Application::DatasetRecord& result,
        const Application::DatasetRecord& source,bool comp){
    if(result.dataset.lineage.size()!=1||result.revision!=1)return {};
    auto& line=result.dataset.lineage.front();
    if(line.sourceDatasetId!=source.id.value)return {};
    std::string_view s=line.transformationId;
    auto prefix=enzymePrefix(comp,source.revision)+"/";
    auto alt=std::string(comp?"MM.Mechanism.v1@":"MM.Groups.v1@")+std::to_string(source.revision)+"/";
    bool advanced=s.starts_with(alt);
    if(advanced)prefix=alt;
    if(!s.starts_with(prefix))return {};
    s.remove_prefix(prefix.size()-1);
    EnzymeBinding b{source.id,source.revision};
    for(auto& id:b.ids){
        if(!s.starts_with("/"))break;
        s.remove_prefix(1);
        auto colon=s.find(':');
        if(!colon||colon>9)return {};
        size_t n=0;
        for(char c:s.substr(0,colon)){if(c<'0'||c>'9')return {};n=n*10+c-'0';}
        s.remove_prefix(colon+1);
        if(!n||n>s.size())return {};
        id=s.substr(0,n);s.remove_prefix(n);
    }
    if(b.ids[0].empty()||b.ids[1].empty()||(comp&&b.ids[2].empty()))return {};
    if(advanced){
        if(b.ids[2].empty())return {};
        if(comp){
            if(!s.starts_with(";spec=")||s.size()<=6||s.size()>2054)return {};
            b.spec=s.substr(6);
        }else{if(s!=";groups")return {};b.groups=true;}
        return b;
    }
    if(s!=(comp?";sample=all":b.ids[2].empty()?";sample=all":";sample=I0"))return {};
    return b;
}
struct Ligand { size_t col; double constant,capacity; };
struct Enzyme { double dose{};std::vector<Ligand> substrates,inhibitors; };
inline std::vector<Enzyme> parseMechanism(const Application::DatasetRecord& r,const EnzymeBinding& b,const std::string& unit){
    std::vector<Enzyme> enzymes;
    Application::DatasetReadSnapshot snap(r);
    std::map<std::string,bool> roles;
    auto check=[&](bool ok,std::string id=""){
        if(!ok)throw std::invalid_argument(std::string(b.zh?"\xe6\xaa\xa2\xe6\x9f\xa5\xe7\x9b\xb8\xe5\xb0\x8d\xe9\x87\x8f\xe3\x80\x81\xe6\xac\x84\xe4\xbd\x8d ID\xe3\x80\x81\xe6\xbf\x83\xe5\xba\xa6\xe5\x96\xae\xe4\xbd\x8d\xe8\x88\x87\xe6\xad\xa3\xe5\x80\xbc\xe5\x8f\x83\xe6\x95\xb8\xe3\x80\x82\xe9\x85\xb5\xe7\xb4\xa0\xe8\xa1\x8c ":"Check dose, column ID, units and positive constants. Enzyme ")+std::to_string(enzymes.size()+1)+" [MM.Mechanism / "+r.id.value+" / "+(id.empty()?b.ids[0]+" / "+b.ids[2]:id)+"]");
    };
    auto number=[&](std::string_view s,bool allowZero=false){
        double x=0;auto [end,ec]=std::from_chars(s.data(),s.data()+s.size(),x);
        check(ec==std::errc{}&&end==s.data()+s.size()&&std::isfinite(x)&&(x>0||(allowZero&&x==0)));return x;
    };
    check(b.spec.size()<=2048);
    std::istringstream lines(b.spec);bool active=false;
    for(std::string line;std::getline(lines,line);){
        std::istringstream fields(line);std::string t;if(!(fields>>t))continue;
        check(enzymes.size()<16);
        Enzyme e;e.dose=number(t,true);active|=e.dose>0;
        std::set<std::string> used;bool inhibition=false;
        while(fields>>t){
            if(t=="|"){check(!inhibition);inhibition=true;continue;}
            auto split=[&](){
                auto k=t.rfind(':');check(k!=std::string::npos&&k>0,t);
                auto x=number(std::string_view(t).substr(k+1));t.resize(k);return x;
            };
            double vmax=inhibition?0:split(),constant=split();
            auto id=t=="S"?b.ids[0]:t=="I"?b.ids[2]:t;
            auto col=snap.ColumnIndex(id);
            check(col&&id!=b.ids[1]&&used.insert(id).second&&used.size()<=32,id);
            auto& c=r.dataset.columns[*col];auto u=modelUnit(c);if(u=="mmol/L")u="mM";
            check(modelNumeric(c)&&u==unit&&roles.emplace(id,inhibition).first->second==inhibition,id);
            (inhibition?e.inhibitors:e.substrates).push_back({*col,constant,vmax});
        }
        check(!e.substrates.empty()&&(!inhibition||!e.inhibitors.empty()));enzymes.push_back(std::move(e));
    }
    check(active&&roles.contains(b.ids[0])&&!roles.at(b.ids[0])&&roles.contains(b.ids[2])&&roles.at(b.ids[2]));
    return enzymes;
}
inline double contribution(const Enzyme& e,const DataModel::DatasetRow& row,const Application::DatasetRecord& r,bool zh){
    double denominator=1,numerator=0;
    auto term=[&](const Ligand& l){
        try{
            auto x=scalar(row.cells.at(l.col));require(x>=0,"Concentration");
            auto fraction=finiteValue(x/l.constant);
            denominator=finiteValue(denominator+fraction);
            numerator=finiteValue(std::fma(l.capacity,fraction,numerator));
        }catch(const std::exception&){
            throw std::invalid_argument(std::string(zh?"\xe7\x84\xa1\xe6\x95\x88\xe6\xbf\x83\xe5\xba\xa6\xe6\x88\x96\xe6\x95\xb8\xe5\x80\xbc\xe8\xb6\x85\xe5\x87\xba\xe7\xaf\x84\xe5\x9c\x8d":"Invalid concentration or overflow")+
                " [MM.Mechanism / "+r.id.value+" / "+r.dataset.columns[l.col].id+" / row="+std::to_string(row.stableId)+"]");
        }
    };
    for(auto l:e.substrates)term(l);
    for(auto l:e.inhibitors)term(l);
    return finiteValue(e.dose*(numerator/denominator));
}
struct EnzymeInput {
    std::vector<Enzyme> enzymes;
    std::vector<KineticPoint> points;
    std::vector<uint64_t> rows;
    std::string concentration,rate,recipe;
};
inline EnzymeInput enzymeInput(const Application::DatasetRecord& r,bool comp,const EnzymeBinding& b,std::stop_token stop={}){
    EnzymeInput out;
    std::string prefix=comp?"MM.Competitive":"MM";
    auto fail=[&](int k,const char* en,const char* zh){
        auto role=k==0?"S":k==1?"v":"I";
        throw std::invalid_argument(std::string(b.zh?zh:en)+" ("+role+") ["+prefix+" / "+r.id.value+" / "+b.ids[k]+"]");
    };
    if(r.id!=b.dataset||r.revision!=b.revision)fail(0,"Dataset changed. Map again.","\xe8\xb3\x87\xe6\x96\x99\xe9\x9b\x86\xe7\x89\x88\xe6\x9c\xac\xe5\xb7\xb2\xe8\xae\x8a\xe6\x9b\xb4\xef\xbc\x8c\xe8\xab\x8b\xe9\x87\x8d\xe6\x96\xb0\xe5\xb0\x8d\xe6\x87\x89\xe6\xac\x84\xe4\xbd\x8d\xe3\x80\x82");
    if(r.dataset.rows.size()>10000)fail(0,"Maximum 10,000 input rows.","\xe8\xbc\xb8\xe5\x85\xa5\xe4\xb8\x8a\xe9\x99\x90\xe7\x82\xba\xe4\xb8\x80\xe8\x90\xac\xe5\x88\x97\xe3\x80\x82");
    Application::DatasetReadSnapshot snap(r);
    std::array<size_t,3> indexes{};
    int count=comp||!b.ids[2].empty()?3:2;
    for(int k=0;k<count;k++){
        auto& id=b.ids[k];
        if(id.empty())fail(k,"Select a numeric column.","\xe5\xb0\x9a\xe6\x9c\xaa\xe6\x8c\x87\xe5\xae\x9a\xe6\xac\x84\xe4\xbd\x8d\xef\xbc\x8c\xe8\xab\x8b\xe9\x81\xb8\xe6\x93\x87\xe6\x95\xb8\xe5\x80\xbc\xe6\xac\x84\xe4\xbd\x8d\xe3\x80\x82");
        auto i=snap.ColumnIndex(id);
        if(!i)fail(k,"Column no longer exists. Map again.","\xe5\x8e\x9f\xe6\x9c\xac\xe6\x8c\x87\xe5\xae\x9a\xe7\x9a\x84\xe6\xac\x84\xe4\xbd\x8d\xe5\xb7\xb2\xe4\xb8\x8d\xe5\xad\x98\xe5\x9c\xa8\xef\xbc\x8c\xe8\xab\x8b\xe9\x87\x8d\xe6\x96\xb0\xe9\x81\xb8\xe6\x93\x87\xe3\x80\x82");
        for(int j=0;j<k;j++)if(indexes[j]==*i)fail(k,"Choose distinct columns.","\xe8\xab\x8b\xe7\x82\xba\xe5\x90\x84\xe8\xae\x8a\xe6\x95\xb8\xe9\x81\xb8\xe6\x93\x87\xe4\xb8\x8d\xe5\x90\x8c\xe7\x9a\x84\xe6\xac\x84\xe4\xbd\x8d\xe3\x80\x82");
        auto& c=r.dataset.columns[*i];
        if(!modelNumeric(c))fail(k,"Select Float64 or Int64.","\xe5\x83\x85\xe6\x8e\xa5\xe5\x8f\x97\xe6\xb5\xae\xe9\xbb\x9e\xe6\x95\xb8\xe6\x88\x96\xe6\x95\xb4\xe6\x95\xb8\xe6\xac\x84\xe4\xbd\x8d\xe3\x80\x82");
        auto unit=modelUnit(c);
        if(k==1)out.rate=unit;
        else{
            if(unit=="mmol/L")unit="mM";
            if(!unit.empty()&&unit!="mM"&&unit!="uM"&&unit!="\xc2\xb5M"&&unit!="M"&&unit!="nM"&&unit!="mol/L")
                fail(k,"Check concentration units.","\xe8\xab\x8b\xe6\xaa\xa2\xe6\x9f\xa5\xe6\xbf\x83\xe5\xba\xa6\xe5\x96\xae\xe4\xbd\x8d\xe3\x80\x82");
            if(!k)out.concentration=unit;
            else if(unit!=out.concentration)fail(k,"Use matching S and I units.","S \xe8\x88\x87 I \xe5\xbf\x85\xe9\xa0\x88\xe4\xbd\xbf\xe7\x94\xa8\xe7\x9b\xb8\xe5\x90\x8c\xe6\xbf\x83\xe5\xba\xa6\xe5\x96\xae\xe4\xbd\x8d\xe3\x80\x82");
        }
        indexes[k]=*i;
        out.recipe+="/"+std::to_string(id.size())+":"+id;
    }
    if(b.groups){
        if(comp||count!=3||!b.spec.empty())fail(2,"Choose I for group comparison.","\xe5\x88\x86\xe7\xb5\x84\xe6\xaf\x94\xe8\xbc\x83\xe5\xbf\x85\xe9\xa0\x88\xe9\x81\xb8\xe6\x93\x87\xe6\x8a\x91\xe5\x88\xb6\xe5\x8a\x91\xe6\xac\x84\xe4\xbd\x8d\xe3\x80\x82");
        out.recipe+=";groups";
    }else if(!b.spec.empty()){
        require(comp,"Select competitive model");
        out.enzymes=parseMechanism(r,b,out.concentration);
        out.recipe+=";spec="+b.spec;
    }else out.recipe+=(!comp&&count==3)?";sample=I0":";sample=all";
    for(auto& row:r.dataset.rows){
        require(!stop.stop_requested(),"Cancelled");
        auto value=[&](int k){
            try{return scalar(row.cells.at(indexes[k]));}
            catch(const std::exception&){
                prefix+=" row="+std::to_string(row.stableId);
                fail(k,"Missing, invalid, nonfinite or inexact value.","\xe5\x90\xab\xe7\xbc\xba\xe5\xa4\xb1\xe3\x80\x81\xe7\x84\xa1\xe6\x95\x88\xe3\x80\x81\xe9\x9d\x9e\xe6\x9c\x89\xe9\x99\x90\xe6\x88\x96\xe7\x84\xa1\xe6\xb3\x95\xe7\xb2\xbe\xe7\xa2\xba\xe8\xa1\xa8\xe7\xa4\xba\xe7\x9a\x84\xe6\x95\xb8\xe5\x80\xbc\xe3\x80\x82");throw;
            }
        };
        double i=count==3?value(2):0;
        if(i<0)fail(2,"Negative inhibitor concentration.","\xe6\x8a\x91\xe5\x88\xb6\xe5\x8a\x91\xe6\xbf\x83\xe5\xba\xa6\xe4\xb8\x8d\xe5\x8f\xaf\xe7\x82\xba\xe8\xb2\xa0\xe3\x80\x82");
        if(!comp&&!b.groups&&i!=0)continue;
        double s=value(0);
        if(s<0)fail(0,"Negative substrate concentration.","\xe5\x8f\x97\xe8\xb3\xaa\xe6\xbf\x83\xe5\xba\xa6\xe4\xb8\x8d\xe5\x8f\xaf\xe7\x82\xba\xe8\xb2\xa0\xe3\x80\x82");
        out.points.push_back({s,value(1),i});out.rows.push_back(row.stableId);
    }
    if(!out.enzymes.empty())return out;
    if(out.points.size()<(comp?3u:2u))fail(0,"Too few eligible rows.","\xe7\xac\xa6\xe5\x90\x88\xe6\xa2\x9d\xe4\xbb\xb6\xe7\x9a\x84\xe6\x9c\x89\xe6\x95\x88\xe8\xb3\x87\xe6\x96\x99\xe7\xad\x86\xe6\x95\xb8\xe4\xb8\x8d\xe8\xb6\xb3\xe3\x80\x82");
    return out;
}
inline DataModel::TypedDataset derive(const Application::DatasetRecord& r,Operation op,std::string id,
                                      std::stop_token stop={},std::optional<EnzymeBinding> binding={}){
    using namespace DataModel;
    auto& d=r.dataset;require(r.revision&&!d.rows.empty(),"Empty or unversioned input");
    bool pk=op==Operation::IV||op==Operation::Oral;
    bool simplex=op==Operation::Simplex||op==Operation::Normalize;
    bool comp=op==Operation::Competitive;
    require(pk?d.rows.size()==1:d.rows.size()<=10000,"One PK parameter row or <=10000 observations required");
    TypedDataset out;out.origin=DatasetOrigin::Derived;out.sourceId=id;
    std::string recipe=pk?(op==Operation::IV?"PK.IV":"PK.Oral"):simplex?
        (op==Operation::Normalize?"Ternary.Normalize":"Ternary.Strict"):(comp?"MM.Competitive":"MM");
    recipe+=".v1@"+std::to_string(r.revision);
    std::vector<size_t> mapping;
    auto bind=[&](std::string name,std::string unit=""){
        size_t found=d.columns.size();
        for(size_t i=0;i<d.columns.size();++i)if(d.columns[i].displayName==name){
            require(found==d.columns.size(),"Ambiguous column");
            found=i;
        }
        if(found==d.columns.size())throw std::invalid_argument("Missing column: "+name);
        auto& c=d.columns[found];
        require(!c.unit||*c.unit==unit,"Incompatible units; convert explicitly first");
        mapping.push_back(found);recipe+="/"+std::to_string(c.id.size())+":"+c.id;
    };
    auto get=[&](size_t row,size_t col){return scalar(d.rows[row].cells.at(mapping.at(col)));};
    auto add=[&](std::string name,std::string unit=""){
        out.columns.push_back({name,name});
        if(!unit.empty())out.columns.back().unit=unit;
    };
    auto append=[&](uint64_t rowId,std::initializer_list<double> values){
        DatasetRow row;row.stableId=rowId;row.provenance.sourceId=r.id.value;
        for(double v:values)row.cells.push_back(DatasetCell::Finite(finiteValue(v)));
        out.rows.push_back(std::move(row));
    };
    if(pk){
        bool hours=false,seconds=false;
        for(auto& col:d.columns){
            auto& key=col.displayName;
            hours|=key=="CL_L_h"||key=="End_h"||key=="Step_h"||key=="ka_h";
            seconds|=key=="CL_L_s"||key=="End_s"||key=="Step_s"||key=="ka_s";
        }
        require(!(hours&&seconds),"Mixed PK time units");
        double factor=hours?3600.:1.;
        bind("Dose_mg","mg");bind("V_L","L");
        if(hours){bind("CL_L_h","L/h");bind("End_h","h");bind("Step_h","h");}
        else{bind("CL_L_s","L/s");bind("End_s","s");bind("Step_s","s");}
        bool oral=op==Operation::Oral;
        if(oral){bind(hours?"ka_h":"ka_s",hours?"1/h":"1/s");bind("F","1");}
        PK p{{oral?Route::Oral:Route::IV,0,get(0,0)},get(0,1),get(0,2)/factor,oral?get(0,5)/factor:0,oral?get(0,6):1};
        p.validate();Numerical::Options options{0,finiteValue(get(0,3)*factor),finiteValue(get(0,4)*factor),Numerical::Method::RK45};
        options.maxSteps=10000;
        require(options.end>0&&Numerical::Steps(options)<=10000,"PK time budget exceeded");
        std::array<double,2> initial{};p.dose.apply(initial,p.bioavailability);
        std::vector<double> times,ode;
        Numerical::Integrate(options,initial,[&](double,Numerical::State y,Numerical::Output f){
            f[0]=-p.kaPerSecond*y[0];f[1]=-f[0]-p.ke()*y[1];
        },[&](double t,Numerical::State y){
            double c=y[1]/p.litres;
            require(c>=0&&y[0]>=0&&std::abs(c-p.concentration(t))<=1e-6*(p.dose.mg/p.litres),"ODE accuracy check failed");
            times.push_back(t);ode.push_back(c);
        },stop);
        auto s=metrics(p,times);
        add("Time","s");add("C","mg/L");add("RK45","mg/L");add("ke","1/s");
        add("AUC_grid","mg*s/L");add("Cmax_grid","mg/L");add("Tmax_grid","s");
        add("Cmax_model","mg/L");add("Tmax_model","s");add("HalfLife_elim","s");
        for(size_t j=0;j<times.size();++j)append(j+1,{times[j],p.concentration(times[j]),ode[j],p.ke(),s.auc,
            s.sampleMax,s.sampleTime,s.peak,s.peakTime,s.halfLife});
        if(hours)recipe+=";input=h;output=s";
        if(!p.bioavailability)recipe+=";F=0;nonunique Tmax: earliest grid time";
        recipe+=";Research/Educational Simulation Only;single dose t=0;AUC trapezoid grid only";
    }else if(simplex){
        bind("A","1");bind("B","1");bind("C","1");
        for(auto name:{"X","Y","A","B","C","InputSum"})add(name);
        for(size_t j=0;j<d.rows.size();++j){
            require(!stop.stop_requested(),"Cancelled");
            double a=get(j,0),b=get(j,1),c=get(j,2);
            auto p=ternary({a,b,c},op==Operation::Normalize?TotalPolicy::Normalize:TotalPolicy::Reject);
            append(d.rows[j].stableId,{p.x,p.y,p.fraction[0],p.fraction[1],p.fraction[2],a+b+c});
        }
    }else{
        require(binding.has_value(),"Confirm dataset column mapping first");
        auto input=enzymeInput(r,comp,*binding,stop);
        if(binding->groups||!binding->spec.empty())
            recipe=std::string(comp?"MM.Mechanism.v1@":"MM.Groups.v1@")+std::to_string(r.revision);
        recipe+=input.recipe;
        auto& points=input.points;
        if(!input.enzymes.empty()){
            add("Observed",input.rate);add("Predicted",input.rate);add("Residual",input.rate);
            for(size_t i=0;i<input.enzymes.size();++i)add("Rate_E"+std::to_string(i+1),input.rate);
            for(size_t j=0;j<points.size();++j){
                require(!stop.stop_requested(),"Cancelled");
                double total=0;
                DatasetRow row;row.stableId=input.rows[j];row.provenance.sourceId=r.id.value;
                row.cells.resize(3);
                for(auto& e:input.enzymes){
                    double v=contribution(e,d.rows[j],r,binding->zh);
                    total=finiteValue(total+v);row.cells.push_back(DatasetCell::Finite(v));
                }
                row.cells[0]=DatasetCell::Finite(points[j].rate);row.cells[1]=DatasetCell::Finite(total);
                row.cells[2]=DatasetCell::Finite(finiteValue(points[j].rate-total));
                out.rows.push_back(std::move(row));
            }
        }else if(binding->groups){
            std::map<double,std::vector<KineticPoint>> groups;
            for(auto p:points)groups[p.inhibitor].push_back(p);
            require(groups.size()<=64,binding->zh?"\xe6\x9c\x80\xe5\xa4\x9a\xe6\xaf\x94\xe8\xbc\x83 64 \xe7\xa8\xae\xe6\x8a\x91\xe5\x88\xb6\xe6\xbf\x83\xe5\xba\xa6":"Maximum 64 inhibitor levels");
            add("I",input.concentration);add("N");add("Apparent_Vmax",input.rate);add("Apparent_Km",input.concentration);
            add("SSE");add("RMSE",input.rate);
            for(auto& [level,g]:groups){
                require(!stop.stop_requested(),"Cancelled");
                try{
                    std::set<double> positive;
                    for(auto p:g)if(p.substrate>0)positive.insert(p.substrate);
                    require(positive.size()>=2,"Two distinct positive S values required");
                    auto f=fitKinetics(g,false,1,1,stop);
                    require(f.converged,"No convergence");
                    append(out.rows.size()+1,{level,double(g.size()),f.vmax,f.km,f.sse,f.rmse});
                }catch(const std::exception& ex){
                    require(!stop.stop_requested(),"Cancelled");
                    throw std::invalid_argument("MM.Groups I="+std::to_string(level)+(binding->zh?" \xe6\x93\xac\xe5\x90\x88\xe5\xa4\xb1\xe6\x95\x97\xef\xbc\x8c\xe8\xab\x8b\xe6\xaa\xa2\xe6\x9f\xa5\xe7\x9b\xb8\xe7\x95\xb0\xe6\xad\xa3\xe5\x8f\x97\xe8\xb3\xaa\xe6\xbf\x83\xe5\xba\xa6\xe8\x88\x87\xe9\x80\x9f\xe7\x8e\x87\xe3\x80\x82":std::string(" ")+ex.what()));
                }
            }
        }else{
        auto f=fitKinetics(points,comp,1,1,stop);
        require(f.converged,binding->zh?"\xe6\x93\xac\xe5\x90\x88\xe6\x9c\xaa\xe6\x94\xb6\xe6\x96\x82":"Fit did not converge");
        add("S",input.concentration);add("Fitted",input.rate);add("Observed",input.rate);add("Residual",input.rate);
        add("Vmax",input.rate);add("Km",input.concentration);add("SSE");add("RMSE",input.rate);add("Iterations");add("Converged");
        if(comp){add("I",input.concentration);add("Ki",input.concentration);}
        for(size_t j=0;j<points.size();++j){
            auto p=points[j];
            append(input.rows[j],{p.substrate,f.fitted[j],p.rate,f.residual[j],f.vmax,f.km,f.sse,f.rmse,double(f.iterations),1});
            if(comp){
                out.rows[j].cells.push_back(DatasetCell::Finite(p.inhibitor));
                out.rows[j].cells.push_back(DatasetCell::Finite(f.ki));
            }
        }
        }
    }
    require(!stop.stop_requested(),"Cancelled");
    out.lineage.push_back({r.id.value,recipe});
    require(out.IsValid(),"Invalid derived data");return out;
}
}
