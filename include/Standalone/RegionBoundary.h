// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificRegion.h"
#include "ScientificGeometry.h"
#include <numbers>

namespace Scientific3D {
// A derived boundary in world coordinates. The selection stays an observation.
inline Geometry::Model RegionBoundary(const ScientificRegion& r,const Geometry::Model& source,
                                      unsigned segments=48,double innerRadius=0){
    r.check();
    double outer=r.size[0]*r.scale[0]/2;
    if(segments<8||segments>128||segments%4||!(innerRadius>=0&&innerRadius<outer)||
       (innerRadius>0&&r.shape!=ScientificRegion::Sphere))
        throw std::invalid_argument("Use 8..128 segments (multiple of 4), sphere inner radius in [0,R)");
    Geometry::Model m;
    m.format="RegionBoundary";m.unit=source.unit;m.coordinates=source.coordinates;
    std::ostringstream stamp;stamp.imbue(std::locale::classic());
    stamp<<std::setprecision(17)<<"boundary/v1 "<<source.id<<"@"<<source.version<<" "<<r.shape<<" "<<segments<<" "<<innerRadius;
    for(auto v:{r.center,r.angles,r.size,r.scale})for(double x:v)stamp<<" "<<x;
    m.id=m.recipe=stamp.str();
    auto quad=[&](unsigned a,unsigned b,unsigned c,unsigned d){
        m.triangles.push_back({a,b,c});m.triangles.push_back({a,c,d});
    };
    if(r.shape==ScientificRegion::Box){
        for(int i=0;i<8;i++)m.points.push_back(r.world({i&1?1.:-1.,i&2?1.:-1.,i&4?1.:-1.}));
        quad(0,2,3,1);quad(4,5,7,6);quad(0,1,5,4);
        quad(2,6,7,3);quad(0,4,6,2);quad(1,3,7,5);
    }else{
        auto sphere=[&](double scale,bool reverse){
            unsigned top=unsigned(m.points.size());
            auto begin=m.triangles.size();
            m.points.push_back(r.world({0,0,scale}));
            auto index=[&](unsigned i,unsigned j){return top+1+(i-1)*segments+j%segments;};
            for(unsigned i=1;i<segments/2;i++){
                double theta=2*std::numbers::pi*i/segments;
                for(unsigned j=0;j<segments;j++){
                    double phi=2*std::numbers::pi*j/segments;
                    m.points.push_back(r.world({scale*sin(theta)*cos(phi),scale*sin(theta)*sin(phi),scale*cos(theta)}));
                    if(i==1)m.triangles.push_back({top,index(i,j),index(i,j+1)});
                    else quad(index(i-1,j),index(i,j),index(i,j+1),index(i-1,j+1));
                }
            }
            unsigned bottom=unsigned(m.points.size());
            m.points.push_back(r.world({0,0,-scale}));
            for(unsigned j=0;j<segments;j++)
                m.triangles.push_back({bottom,index(segments/2-1,j+1),index(segments/2-1,j)});
            if(reverse)for(auto k=begin;k<m.triangles.size();k++)std::swap(m.triangles[k][1],m.triangles[k][2]);
        };
        sphere(1,false);
        if(innerRadius>0)sphere(innerRadius/outer,true);
    }
    Geometry::Validate(m);
    if(m.boundary||m.nonmanifold||m.duplicate||m.degenerate||m.components!=(innerRadius>0?2:1))
        throw std::domain_error("Collapsed or invalid boundary");
    return m;
}
inline void WriteBoundary(std::ostream& out,const Geometry::Model& m){
    out.imbue(std::locale::classic());
    out<<std::setprecision(17)<<"# "<<m.recipe<<" unit="<<m.unit<<'\n';
    for(auto p:m.points)out<<"v "<<p[0]<<" "<<p[1]<<" "<<p[2]<<'\n';
    for(auto f:m.triangles)out<<"f "<<f[0]+1<<" "<<f[1]+1<<" "<<f[2]+1<<'\n';
    if(!out)throw std::runtime_error("Boundary write failed");
}
}
