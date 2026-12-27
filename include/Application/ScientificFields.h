// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificCalculus.h"
#include "NumericalOde.h"
#include "ScientificGeometry.h"

namespace ScientificData::Calculus {
// Use the geometry model's existing point-array and regular-grid contracts.
// Source expressions and sampling time belong in recipe, not display labels.
template<class F> Scientific3D::Geometry::Model sampleGrid(Scientific3D::Geometry::ImageGrid grid,
    std::string id,std::string recipe,std::string axisUnit,std::string valueUnit,unsigned components,F field,std::stop_token stop={}){
    check(!id.empty()&&!recipe.empty()&&!axisUnit.empty()&&!valueUnit.empty()&&(components==1||components==3),"Grid metadata");
    size_t count=1;
    for(int i=0;i<3;++i){
        check(grid.size[i]&&grid.size[i]<=1000000/count&&finiteValue(grid.spacing[i])>0&&
            int64_t(grid.extent[2*i+1])-grid.extent[2*i]+1==int64_t(grid.size[i]),"Grid extent or budget");
        count*=grid.size[i];
    }
    check(!grid.packed,"Use original volume reader for packed input");
    Scientific3D::Geometry::Model m;m.id=id;m.recipe=recipe;m.unit=axisUnit;m.coordinates="Cartesian";
    m.image=grid;m.low=grid.position(0);m.high=grid.position(count-1);
    for(int k=0;k<3;k++){finiteValue(m.low[k]);finiteValue(m.high[k]);m.axisUnits[k]=axisUnit;}
    m.fields.push_back({"field","Float64",false,components,{},valueUnit});
    auto& values=m.fields.front().values;values.reserve(count*components);m.points.reserve(count);
    for(size_t i=0;i<count;i++){
        poll(stop);auto p=grid.position(i);Vec value=field(p);
        m.points.push_back(p);
        for(unsigned j=0;j<components;j++)values.push_back(finiteValue(value[j]));
    }
    return m;
}
// Frozen vector field. Fixed parameter step, not arc length or physical time.
template<class F> std::vector<Vec> streamline(F f,Vec p,double h,size_t steps,std::stop_token stop={}){
    check(finiteValue(h)!=0&&steps&&steps<=100000,"Streamline budget");
    std::vector<Vec> line;
    Numerical::Integrate({0,double(steps),1,Numerical::Method::RK4,steps},p,
        [&](double,Numerical::State x,Numerical::Output y){
            Vec value=f(Vec{x[0],x[1],x[2]});
            for(int i=0;i<3;++i)y[i]=value[i]*h;
        },[&](double,Numerical::State x){line.push_back({x[0],x[1],x[2]});},stop);
    return line;
}
}
