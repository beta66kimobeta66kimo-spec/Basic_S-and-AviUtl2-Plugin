// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ScientificGeometry.h"
#include "Standalone/ScientificFit.h"
#include "Standalone/ScientificResults.h"
#include "Standalone/ScientificFunctions.h"
#include <sstream>
#include <iomanip>
namespace Scientific3D::Geometry {
inline void Identify(Model& m,std::string recipe,Job job){
    uint64_t hash=14695981039346656037ull;
    for(unsigned char c:recipe)hash=(hash^c)*1099511628211ull;
    for(auto byte:std::as_bytes(std::span(m.points)))hash=(hash^uint64_t(byte))*1099511628211ull;
    for(auto id:m.sourceRows)hash=(hash^id)*1099511628211ull;
    m.id="study-"+std::to_string(hash);
    m.recipe=std::move(recipe);
    Validate(m,job);
}
inline Model FitGrid(const SpatialFit& fit,const Study& study,P lo,P hi,Job job={}){
    const unsigned n=study.samples;
    if(!fit.model.kind||n<2||n>512||!(lo[0]<hi[0]&&lo[1]<hi[1]))throw std::domain_error("grid domain");
    Model m;m.file=study.source;m.version=study.revision;
    m.format=fit.model.kind==1?"Fitted OLS":"Fitted quadratic";
    std::ostringstream os;os.imbue(std::locale::classic());
    os<<std::setprecision(17)<<"fit/v1 "<<std::quoted(m.file)<<" "<<m.version<<" "<<fit.model.kind<<" grid "<<n
      <<" "<<lo[0]<<" "<<hi[0]<<" "<<lo[1]<<" "<<hi[1]<<" basis=1,x,y,x2,xy,y2 beta";
    for(auto v:fit.model.beta)os<<" "<<v;
    os<<" SSE "<<fit.model.sse<<" n "<<fit.stats.n<<" excluded "<<fit.stats.excluded<<" RMSE "<<fit.rmse<<" R2 "<<fit.r2;
    bool outside=false;
    for(int i=0;i<2;i++)outside|=lo[i]<fit.stats.minimum[i]||hi[i]>fit.stats.maximum[i];
    os<<" extrapolation="<<(outside?"outside-axis-bounds":"within-axis-bounds")<<" hull=unchecked";
    for(unsigned j=0;j<n;j++){
        job.poll();
        double y=std::lerp(lo[1],hi[1],double(j)/(n-1));
        for(unsigned i=0;i<n;i++){
            double x=std::lerp(lo[0],hi[0],double(i)/(n-1));
            unsigned a=j*n+i;
            if((i&&x<=m.points.back()[0])||(j&&y<=m.points[a-n][1]))throw std::domain_error("grid resolution");
            m.points.push_back({x,y,fit.predict(x,y)});
            if(i+1<n&&j+1<n){
                m.triangles.push_back({a,a+1,a+n});
                m.triangles.push_back({a+1,a+n+1,a+n});
            }
        }
    }
    m.recipe=os.str();return m;
}
inline Model StudyModel(const Study& study,const DataModel::TypedDataset& d,Job job={}){
    if(study.type!=1||!study.second.empty()||!study.valid())throw std::invalid_argument("Apply one XYZ study first");
    Model m;
    if(study.model.kind){
        auto fit=AnalyzeXYZ(d,study.columns,study.model,true,job.token);
        m=FitGrid(fit,study,fit.stats.minimum,fit.stats.maximum,job);
        size_t j=0;
        for(auto& row:d.rows){
            if(j<fit.rows.size()&&fit.rows[j]==row.stableId)++j;
            else m.excludedRows.push_back(row.stableId);
        }
    }else{
        // Default mapping has no log/viewport exclusions. Only exact Float64
        // values and the original 64-bit IDs are passed to the geometry model.
        auto cloud=Scatter(d,study.columns,job.token);
        m.points=std::move(cloud.values);m.sourceRows=std::move(cloud.rowIds);
        m.file=study.source;m.version=study.revision;m.format="Observed XYZ";
        size_t j=0;
        for(auto& row:d.rows){
            if(j<m.sourceRows.size()&&m.sourceRows[j]==row.stableId)++j;
            else m.excludedRows.push_back(row.stableId);
        }
        m.recipe="xyz/v1 source="+m.file+" revision="+std::to_string(m.version)+" complete-rows-only excluded="+std::to_string(m.excludedRows.size());
    }
    m.coordinates=std::array{"Feature","Physical","State","Time-embedded"}.at(study.model.space);
    for(size_t k=0;k<3;k++){
        auto col=std::find_if(d.columns.begin(),d.columns.end(),[&](auto& c){return c.id==study.columns[k];});
        if(col==d.columns.end())throw std::domain_error("column removed");
        m.axisUnits[k]=col->unit;
        m.recipe+=" "+std::to_string(col->id.size())+":"+col->id;
    }
    if(m.axisUnits[0]&&m.axisUnits[0]==m.axisUnits[1]&&m.axisUnits[1]==m.axisUnits[2])m.unit=*m.axisUnits[0];
    if(m.coordinates=="Physical"&&m.unit=="unknown")throw std::invalid_argument("Physical geometry requires matching XYZ units");
    Identify(m,m.recipe+" "+m.coordinates,job);return m;
}
// Orthogonal projections remain paired with the original observations, even for vertical planes.
inline Model OrthogonalStudy(Study study,const DataModel::TypedDataset& d,Job job={}){
    if(study.type!=1||!study.second.empty()||!study.cluster.empty()||!study.result.empty())
        throw std::invalid_argument("Apply one physical XYZ dataset");
    study.model={};
    auto m=StudyModel(study,d,job);
    if(m.unit.empty()||m.unit=="unknown")throw std::domain_error("Matching physical XYZ units required");
    auto fit=AnalyzeXYZ(d,study.columns,{},false,job.token);
    if(fit.rows!=m.sourceRows)throw std::invalid_argument("Inconsistent sample");
    auto n=fit.stats.normal();
    size_t pivot=0;
    for(size_t j=1;j<3;j++)if(std::abs(n[j])>std::abs(n[pivot]))pivot=j;
    if(n[pivot]<0)for(auto& v:n)v=-v;
    m.fields={{"SignedDistance","Float64"},{"AbsoluteDistance","Float64"}};
    double rms=0;
    for(size_t i=0;i<m.points.size();i++){
        if(i%1024==0)job.poll();
        auto& p=m.points[i];MV::Sum sum;
        for(size_t j=0;j<3;j++)sum.add((p[j]-fit.stats.mean[j])*n[j]);
        double a=MV::Finite(sum.get());
        rms=std::hypot(rms,a);
        for(size_t j=0;j<3;j++)p[j]=MV::Finite(std::fma(-a,n[j],p[j]));
        m.fields[0].values.push_back(a);m.fields[1].values.push_back(std::abs(a));
    }
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<std::setprecision(17)<<"orthogonal/v1 center";
    for(auto v:fit.stats.mean)out<<" "<<v;
    out<<" normal";for(auto v:n)out<<" "<<v;
    out<<" RMS "<<MV::Finite(rms/std::sqrt(double(m.points.size())))<<" n "<<m.points.size()<<" "<<m.recipe;
    m.coordinates="Physical";m.format="Fitted orthogonal plane projections";
    Identify(m,out.str(),job);return m;
}
inline Model Trajectory(const ScientificData::SolverResult& result,Job job={}){
    auto& series=result.series();
    auto& input=series.snapshot();
    auto path=TimeCloud(result,"v",job.token);
    if(path.excluded||path.values.size()!=series.size())throw std::invalid_argument("trajectory gap");
    Model m;m.format="Simulated trajectory";m.coordinates="Time-embedded";
    m.file=input.Id().value;m.version=input.Revision();
    m.points=std::move(path.values);m.sourceRows=std::move(path.rowIds);
    m.axisUnits={series.clockColumn().unit,series.measure().unit,input.Dataset().columns.at(2).unit};
    m.trajectory=true;m.lines.emplace_back(m.points.size());
    std::iota(m.lines.front().begin(),m.lines.front().end(),0u);
    Identify(m,"trajectory/v1 "+m.file+" "+std::to_string(m.version)+" t,x,v "+input.Dataset().lineage.at(0).transformationId,job);
    return m;
}
inline Model Generated(const Study& study,Job job={}){
    if((study.type!=3&&study.type!=4)||!study.valid())throw std::invalid_argument("invalid function study");
    FunctionSpec f{study.type==4,study.formula,study.a,study.b,study.c,study.d,study.samples};
    Model m;m.format=f.curve?"Parametric curve":"Generated surface";m.coordinates="Mathematical";
    auto scene=Scientific3D::Sample(f,job.token,nullptr,&m.points);
    for(size_t k=0;k<scene.indices.size();k+=3)m.triangles.push_back({scene.indices[k],scene.indices[k+1],scene.indices[k+2]});
    if(f.curve){
        m.lines.emplace_back(m.points.size());std::iota(m.lines.front().begin(),m.lines.front().end(),0u);m.trajectory=true;
        Field parameter{"t","Float64"};
        for(unsigned i=0;i<f.samples;i++)parameter.values.push_back(std::lerp(f.a,f.b,double(i)/(f.samples-1)));
        m.fields.push_back(std::move(parameter));
    }
    std::ostringstream os;os.imbue(std::locale::classic());
    os<<std::setprecision(17)<<"function/v1 "<<m.format<<" "<<f.a<<" "<<f.b<<" "<<f.c<<" "<<f.d<<" "<<f.samples;
    for(auto& formula:f.formula){
        os<<" [";
        for(auto ch:formula)if(ch==L'\u03c0')os<<"pi";else if(ch<=127)os<<char(ch);else throw std::invalid_argument("formula encoding");
        os<<"]";
    }
    Identify(m,os.str(),job);return m;
}
}
