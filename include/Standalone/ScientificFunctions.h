// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificScene.h"
#include "FunctionExpression.h"

namespace Scientific3D {
struct FunctionSpec {
    bool curve=false;
    std::array<std::wstring,3> formula{L"sin(x)*cos(y)",L"",L""};
    double a=-3,b=3,c=-3,d=3;
    size_t samples=65;
};
inline Scene Sample(const FunctionSpec& f,std::stop_token token={},std::atomic<unsigned>* progress=nullptr,
                    std::vector<Point>* exact=nullptr){
    namespace E=FunctionExpression;
    using V=E::VariableIdentifier;
    auto interval=[](double a,double b){return std::isfinite(a)&&std::isfinite(b)&&a<b;};
    if(!interval(f.a,f.b)||(!f.curve&&!interval(f.c,f.d)))throw std::invalid_argument("interval");
    auto n=f.samples;
    if(n<2||n>(f.curve?100000u:512u))throw std::length_error("samples");
    std::array<E::ExpressionAst,3> ast;
    for(int k=0;k<(f.curve?3:1);k++){
        if(f.formula[k].size()>120)throw std::invalid_argument("length");
        auto parsed=E::ParseBoundExpression(f.formula[k],!f.curve);
        if(!parsed.valid)throw std::invalid_argument("formula");
        for(auto v:E::CollectVariables(parsed.ast))
            if(f.curve?v!=V::T:(v!=V::X&&v!=V::Y))throw std::invalid_argument("variable");
        ast[k]=std::move(parsed.ast);
    }
    auto eval=[&](double x,double y){
        E::VariableBindings vars;
        if(f.curve)vars.Set(V::T,x);
        else{vars.Set(V::X,x);vars.Set(V::Y,y);}
        Point p{x,y,0};
        for(int k=0;k<(f.curve?3:1);k++){
            auto v=E::EvaluateExpression(ast[k],vars);
            if(!v.valid||!std::isfinite(v.value))throw std::domain_error((f.curve?"t=":"x=")+std::to_string(x)+(f.curve?"":" y="+std::to_string(y)));
            p[f.curve?k:2]=v.value;
        }
        return p;
    };
    // Probe interval midpoints as well as vertices. Refuse invalid samples rather
    // than substituting zero or connecting across a known gap.
    const size_t w=2*n-1,h=f.curve?1:w;
    Scene s;s.curve=f.curve;
    if(f.curve)s.names={"x(t)","y(t)","z(t)"};
    else s.names[2]="f(x,y)";
    std::vector<Point> points;points.reserve(f.curve?n:n*n);
    for(size_t j=0;j<h;j++){
        double y=f.curve?0:std::lerp(f.c,f.d,double(j)/(w-1));
        if(j&&y<=std::lerp(f.c,f.d,double(j-1)/(w-1)))throw std::invalid_argument("resolution");
        for(size_t i=0;i<w;i++){
            if(i%256==0){
                if(token.stop_requested())throw std::runtime_error("cancel");
                if(progress)*progress=unsigned(90*(j*w+i)/(w*h));
            }
            double x=std::lerp(f.a,f.b,double(i)/(w-1));
            if(i&&x<=std::lerp(f.a,f.b,double(i-1)/(w-1)))throw std::invalid_argument("resolution");
            auto p=eval(x,y);
            if((i|j)&1)continue;
            if(points.empty())s.low=s.high=p;
            for(int k=0;k<3;k++){s.low[k]=std::min(s.low[k],p[k]);s.high[k]=std::max(s.high[k],p[k]);}
            points.push_back(p);
        }
    }
    s.vertices.reserve(points.size());
    if(!f.curve)s.indices.reserve(6*(n-1)*(n-1));
    for(unsigned a=0;a<points.size();a++){
        if(!(a%512)&&token.stop_requested())throw std::runtime_error("cancel");
        auto coord=[&](int k){return Position(points[a][k],s.low[k],s.high[k],false);};
        s.vertices.push_back({coord(0),coord(1),coord(2),0});
        unsigned stride=unsigned(n);
        if(!f.curve&&a%stride+1<stride&&a/stride+1<stride)
            s.indices.insert(s.indices.end(),{a,a+1,a+stride,a+1,a+stride+1,a+stride});
    }
    if(exact)*exact=std::move(points);
    if(progress)*progress=100;
    return s;
}
}
