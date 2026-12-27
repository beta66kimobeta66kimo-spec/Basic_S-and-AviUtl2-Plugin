// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cmath>
#include <compare>
#include <string>
#include <cstdint>

namespace Scientific3D {
struct Axis {
    bool log=false,custom=false;
    double lo=0,hi=1;
    std::wstring label;
    bool valid()const{
        return std::isfinite(lo)&&std::isfinite(hi)&&label.size()<=72&&
            label.find_first_of(L"\r\n\0",0,3)==std::wstring::npos&&
            (!custom||(lo<hi&&(!log||lo>0)));
    }
    auto operator<=>(const Axis&)const=default;
};
struct Camera {
    float yaw=.7f,pitch=.52f,x=0,y=0,zoom=1;
    bool ortho=false,axes=true,grid=true;
    bool valid()const{
        return std::isfinite(yaw)&&std::abs(pitch)<=1.57f&&std::abs(x)<=10000&&
            std::abs(y)<=10000&&zoom>=.08f&&zoom<=30;
    }
    void fit(){x=y=0;zoom=1;}
    auto operator<=>(const Camera&)const=default;
};
// One project scene. Only source references and reproducible inputs survive.
struct SurfaceModel {
    unsigned kind=0,space=0; // summary, plane, quadratic. Feature, physical, state, time
    bool residuals=true;
    std::array<double,6> beta{},se{};
    double sse{},condition{};
    uint64_t count{};
    auto operator<=>(const SurfaceModel&)const=default;
    bool valid()const{
        if(!kind)return *this==SurfaceModel{};
        if(kind>2||space>3||count<=(kind==1?3:6)||count>1000000||
            !std::isfinite(sse)||sse<0||!(condition>0&&condition<1e8))return false;
        for(unsigned i=0;i<6;++i)if(!std::isfinite(beta[i])||!std::isfinite(se[i])||se[i]<0||
            (kind==1&&i>=3&&(beta[i]||se[i])))return false;
        return true;
    }
};
struct Study {
    SurfaceModel model;
    unsigned type=0; // demo, scatter, PCA, surface, curve
    std::wstring name;
    std::string source,result,cluster,second;
    uint64_t revision{},resultRevision{},clusterRevision{},secondRevision{},row{};
    std::array<std::string,3> columns;
    unsigned size{},visible=3,series{};
    std::array<std::wstring,3> formula;
    double a=-3,b=3,c=-3,d=3;
    unsigned samples=65;
    auto operator<=>(const Study&)const=default;
    bool valid()const{
        auto safe=[](const auto& s){
            if(s.size()>512)return false;
            for(auto c:s)if(!c)return false;
            return true;
        };
        if(!model.valid()||(model.kind&&(type!=1||!second.empty())))return false;
        if(type>4||!safe(name)||size>3||visible<1||visible>3||series>1||
           !safe(source)||!safe(second)||!safe(result)||!safe(cluster))return false;
        for(auto& s:columns)if(!safe(s))return false;
        for(auto& f:formula)if(!safe(f)||f.size()>120)return false;
        if(!std::isfinite(a)||!std::isfinite(b)||!std::isfinite(c)||!std::isfinite(d)||
           !(a<b&&c<d)||samples<2||samples>(type==4?100000u:512u))return false;
        if(source.empty()!=(revision==0)||result.empty()!=(resultRevision==0)||
           cluster.empty()!=(clusterRevision==0)||second.empty()!=(secondRevision==0))return false;
        if(type==0)return *this==Study{};
        if(type>=3)return source.empty()&&result.empty()&&second.empty()&&cluster.empty()&&!row&&!series&&
            !formula[0].empty()&&(type!=4||(!formula[1].empty()&&!formula[2].empty()));
        if(source.empty()||((type==2)!=!result.empty()))return false;
        if(type==1)for(auto& id:columns)if(id.empty())return false;
        return second.empty()?(!series&&visible==3):
            (second!=source&&type==1&&cluster.empty()&&(!row||(visible&(1u<<series))));
    }
};
// Last explicitly applied simulation. The table is stored once by the registry.
struct Simulation {
    std::string id;
    uint64_t revision{};
    bool adaptive=false;
    bool oscillator=true,rk4=true,space=false;
    double start=0,end=10,step=.01,x=1,v=0,rate=1,time=0,speed=1;
    Camera camera;
    auto operator<=>(const Simulation&)const=default;
    bool valid()const{
        if(id.empty())return *this==Simulation{};
        return id.starts_with("simulation.v1.")&&id.size()<100&&revision&&camera.valid()&&
            std::isfinite(start)&&std::isfinite(end)&&std::isfinite(step)&&step>0&&
            std::isfinite(x)&&std::isfinite(v)&&std::isfinite(rate)&&rate>0&&
            time>=start&&time<=end&&(speed==.25||speed==1||speed==2||speed==4)&&
            (!space||oscillator);
    }
};
struct Settings {
    Study study;
    Camera camera;
    std::array<Axis,3> axes;
    bool equal=false;
    bool valid()const{
        if(!camera.valid()||!study.valid())return false;
        for(auto& a:axes)if(!a.valid()||(equal&&a.log))return false;
        return true;
    }
    auto operator<=>(const Settings&)const=default;
};
}
