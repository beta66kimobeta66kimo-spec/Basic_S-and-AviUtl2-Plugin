// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificScene.h"
#include "Application/DatasetRegistry.h"
#include <set>
#include <unordered_map>
#include <sstream>
#include <iomanip>

namespace Scientific3D {
struct ScientificRegion {
    enum Shape { Box,Sphere,Ellipsoid } shape=Box;
    std::wstring name=L"Region";
    std::string category="Observation";
    Point center{},size{1,1,1},angles{},scale{1,1,1};
    unsigned color=0xE99938;
    bool visible=true;
    Study source;
    std::string parent;
    std::string sceneState; // optional validated, versioned layer view on a geometry sample
    std::set<size_t> selection; // scoped to one immutable scene generation
    void check()const{
        if(shape<Box||shape>Ellipsoid||name.empty()||name.size()>80||category.size()>80||color<6||color>0xffffff)
            throw std::invalid_argument("region");
        for(int i=0;i<3;++i){
            auto d=size[i]*scale[i];
            if(!(size[i]>0&&scale[i]>0&&d>0&&std::isfinite(d)&&std::isfinite(center[i])&&
                 std::isfinite(angles[i])&&std::abs(angles[i])<=360000)||
                (shape==Sphere&&d!=size[0]*scale[0]))throw std::invalid_argument("dimensions");
        }
    }
    Point rotate(Point v,bool inverse=false)const{
        for(int n=0;n<3;++n){
            int k=inverse?2-n:n,i=(k+1)%3,j=(k+2)%3;
            double t=angles[k]*std::numbers::pi/180*(inverse?-1:1),x=v[i],y=v[j];
            v[i]=x*cos(t)-y*sin(t);v[j]=x*sin(t)+y*cos(t);
        }
        return v;
    }
    Point world(Point v)const{
        check();
        for(int i=0;i<3;++i)v[i]*=size[i]*scale[i]/2;
        v=rotate(v);
        for(int i=0;i<3;++i)if(!std::isfinite(v[i]+=center[i]))throw std::overflow_error("world");
        return v;
    }
    Point local(Point p)const{
        check();
        for(int i=0;i<3;++i)p[i]-=center[i];
        p=rotate(p,true);
        for(int i=0;i<3;++i)if(!std::isfinite(p[i]=p[i]/(size[i]*scale[i])*2))throw std::overflow_error("inverse");
        return p;
    }
    bool contains(Point p)const{
        auto v=local(p);
        return (shape==Box?std::max({std::abs(v[0]),std::abs(v[1]),std::abs(v[2])}):
            std::hypot(v[0],v[1],v[2]))<=1+1e-13;
    }
    Point extent()const{
        Point out{};
        for(int j=0;j<3;++j){
            Point axis{};axis[j]=size[j]*scale[j]/2;
            auto v=rotate(axis);
            for(int i=0;i<3;++i)out[i]=shape==Box?out[i]+std::abs(v[i]):std::hypot(out[i],v[i]);
        }
        return out;
    }
    template<class Line> void wire(Line line)const{
        if(!visible)return;
        for(int k=0;k<3;++k){
            int i=(k+1)%3,j=(k+2)%3;
            if(shape==Box){
                for(double a:{-1.,1.})for(double b:{-1.,1.}){
                    Point p{};p[i]=a;p[j]=b;p[k]=-1;auto q=p;q[k]=1;line(world(p),world(q),color);
                }
            }else{
                Point p{};p[i]=1;
                for(int n=1;n<=64;++n){
                    auto q=p;double a=n*std::numbers::pi/32;
                    q[i]=cos(a);q[j]=sin(a);line(world(p),world(q),color);p=q;
                }
            }
        }
    }
};
struct RegionOutput {
    std::wstring name;
    Study source;
    DataModel::TypedDataset summary,members,transformed;
    bool commit(Application::DatasetRegistry& candidate)const{
        if(source.type){
            auto rec=candidate.Resolve({source.source});if(!rec||rec->revision!=source.revision)return false;
        }
        if(!transformed.rows.empty()&&!candidate.Create({{transformed.sourceId},name+L" · Affine XYZ",1,transformed,{}}).Succeeded())return false;
        if(!members.rows.empty()&&!candidate.Create({{members.sourceId},name+L" · XYZ",1,members,{}}).Succeeded())return false;
        return candidate.Create({{summary.sourceId},name,1,summary,{}}).Succeeded();
    }
};
inline RegionOutput AggregateRegion(const ScientificRegion& r,const Scene& s,const std::string& id,bool bake=false){
    using namespace DataModel;
    r.check();
    RegionOutput out{r.name,r.source};
    auto& d=out.summary;auto& m=out.members;
    d.sourceId=id;m.sourceId=id+".members";d.origin=m.origin=DatasetOrigin::Derived;
    std::ostringstream text;text.imbue(std::locale::classic());
    text<<"region.v1 "<<r.source.revision<<" "<<r.shape<<" "<<r.color<<" "<<r.visible<<" "<<std::quoted(r.category);
    for(auto& col:r.source.columns)text<<" "<<std::quoted(col);
    text<<" explicit-members mean-XYZ "<<std::quoted(r.parent);
    if(!r.sceneState.empty())text<<" "<<std::quoted(r.sceneState);
    if(text.str().size()>4096)throw std::invalid_argument("Region metadata too large");
    d.lineage.push_back({r.source.type?r.source.source:"independent",text.str()});
    m.lineage=d.lineage;
    m.columns={{"X","X"},{"Y","Y"},{"Z","Z"},{"row","Source Row ID"}};
    m.columns.back().valueType=DatasetValueType::Textual;
    Point mean{},low{},high{};
    for(auto i:r.selection){
        auto& p=s.values.at(i);auto key=s.rowIds.at(i);
        if(!key||r.source.type!=1||!r.source.second.empty())throw std::invalid_argument("identity");
        for(int k=0;k<3;++k){
            mean[k]=std::lerp(mean[k],p[k],1./(1+m.rows.size()));
            low[k]=m.rows.empty()?p[k]:std::min(low[k],p[k]);
            high[k]=m.rows.empty()?p[k]:std::max(high[k],p[k]);
        }
        m.rows.push_back({m.rows.size()+1,{DatasetCell::Finite(p[0]),DatasetCell::Finite(p[1]),DatasetCell::Finite(p[2]),DatasetCell::Text(std::to_string(key))}});
    }
    if(bake){
        if(m.rows.empty())throw std::invalid_argument("Select XYZ members first");
        auto& result=out.transformed;
        result.sourceId=id+".affine";result.origin=DatasetOrigin::Derived;result.columns=m.columns;
        auto desc=text.str()+" affine.v1 center + Rz Ry Rx S (p - member AABB midpoint)";
        text.str("");text.clear();text<<std::setprecision(17)<<desc;
        for(auto v:{r.center,r.angles,r.scale,low,high})for(double x:v)text<<" "<<x;
        result.lineage.push_back({r.source.source,text.str()});
        for(auto i:r.selection){
            Point q=s.values[i];
            for(int k=0;k<3;++k)q[k]=(q[k]-std::midpoint(low[k],high[k]))*r.scale[k];
            q=r.rotate(q);
            for(int k=0;k<3;++k)if(!std::isfinite(q[k]+=r.center[k]))throw std::overflow_error("affine");
            result.rows.push_back({result.rows.size()+1,{DatasetCell::Finite(q[0]),DatasetCell::Finite(q[1]),DatasetCell::Finite(q[2]),DatasetCell::Text(std::to_string(s.rowIds[i]))}});
        }
    }
    DatasetRow row;row.stableId=1;
    auto add=[&](std::string key,double x){
        if(!std::isfinite(x))throw std::overflow_error("bounds");
        d.columns.push_back({key,key});row.cells.push_back(DatasetCell::Finite(x));
    };
    add("Count",double(m.rows.size()));auto e=r.extent();
    for(int k=0;k<3;++k){
        std::string a(1,"XYZ"[k]);
        add("Center"+a,r.center[k]);add("Dimension"+a,r.size[k]);add("Scale"+a,r.scale[k]);
        add("Degrees"+a,r.angles[k]);add("Min"+a,r.center[k]-e[k]);add("Max"+a,r.center[k]+e[k]);
        if(!m.rows.empty()){
            add("Mean"+a,mean[k]);add("MemberMin"+a,low[k]);add("MemberMax"+a,high[k]);
        }
    }
    d.rows.push_back(std::move(row));return out;
}

// Restore only an unchanged, exact snapshot, matching rows by stable ID.
// A filtered-out member invalidates this preview instead of silently shrinking it.
inline ScientificRegion RestoreRegion(const Application::DatasetRecord& record,
        const Application::DatasetRegistry& registry,const Study& source,const Scene& scene){
    const auto& d=record.dataset;
    auto verify=[](bool ok){if(!ok)throw std::invalid_argument("Region or XYZ source has changed");};
    verify(record.revision==1&&record.id.value==d.sourceId&&d.sourceId.starts_with("region.v1.")&&
        d.lineage.size()==1&&d.lineage[0].sourceDatasetId==(source.type?source.source:"independent")&&
        d.rows.size()==1&&d.lineage[0].transformationId.size()<=4096);
    ScientificRegion r;r.source=source;r.name=record.displayName;
    std::istringstream in(d.lineage[0].transformationId);in.imbue(std::locale::classic());
    int shape;std::string version;uint64_t revision;
    verify(bool(in>>version>>revision>>shape>>r.color>>r.visible>>std::quoted(r.category)));
    verify(shape>=0&&shape<=2&&revision==source.revision&&version=="region.v1");
    r.shape=ScientificRegion::Shape(shape);
    for(auto& col:source.columns){std::string key;verify(bool(in>>std::quoted(key))&&key==col);}
    std::string a,b;verify(bool(in>>a>>b>>std::quoted(r.parent)));
    in>>std::ws;
    if(!in.eof())verify(bool(in>>std::quoted(r.sceneState))&&r.sceneState.starts_with("layers1 "));
    auto& cells=d.rows[0].cells;
    verify(!cells.empty()&&cells[0].HasFiniteValue());
    auto member=registry.Resolve({d.sourceId+".members"});
    if(cells[0].value!=0){
        verify(member&&member->revision==1&&member->dataset.rows.size()==cells[0].value&&
               scene.values.size()==scene.rowIds.size());
        std::unordered_map<std::string,size_t> index;
        for(size_t i=0;i<scene.rowIds.size();++i)index.emplace(std::to_string(scene.rowIds[i]),i);
        for(auto& row:member->dataset.rows){
            verify(row.cells.size()==4);
            auto it=index.find(row.cells[3].textValue);verify(it!=index.end()&&r.selection.insert(it->second).second);
        }
    }else verify(!member);
    size_t j=1;
    for(int k=0;k<3;k++){
        for(auto v:{&r.center,&r.size,&r.scale,&r.angles})(*v)[k]=cells.at(j++).value;
        j+=r.selection.empty()?2:5;
    }
    auto expected=AggregateRegion(r,scene,d.sourceId);
    verify(expected.summary==d&&(!member||expected.members==member->dataset));
    r.parent=d.sourceId;
    return r;
}
}
