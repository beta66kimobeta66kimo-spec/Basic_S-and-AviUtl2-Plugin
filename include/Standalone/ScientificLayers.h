// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Standalone/ScientificRegion.h"
#include "Standalone/ScientificFit.h"
#include <deque>
#include "ScientificGeometry.h"

namespace Scientific3D {
// Lightweight edit state bound to one scene generation. Geometry and GPU
// handles stay in Scene. Only immutable membership and model summaries travel.
struct SliceSnapshot {
    std::optional<Geometry::Scan> scan;
    Point pos,normal;
    int axis;double phase,speed;bool loop,solo,hidden;
};
struct LayerState {
    std::shared_ptr<const SliceSnapshot> sliceEdit;
    bool surface=true, samples=true, slices=true, plane=true;
    std::shared_ptr<const ScientificRegion> region;
    std::shared_ptr<const SpatialFit> fit;
    std::array<std::wstring,5> names{};
};
struct DisplayBounds {
    Point mid{},half{};
    bool custom=false;
    void validate(const Point& center,double extent)const{
        if(!custom)return;
        for(int k=0;k<3;++k)
            if(!(std::isfinite(mid[k])&&std::isfinite(half[k])&&half[k]>0&&
                 half[k]/extent>=1e-5&&half[k]/extent<=1e5&&std::abs(mid[k]-center[k])/extent<1e5))
                throw std::invalid_argument("Unsupported axis range");
    }
    Vertex map(const Point& p,float color)const{
        return {float((p[0]-mid[0])/half[0]),float((p[1]-mid[1])/half[1]),float((p[2]-mid[2])/half[2]),color};
    }
};
struct LayerView {
    DisplayBounds bounds;
    std::array<std::wstring,5> names{};
    Camera camera;
    Point position{},normal{0,0,1};
    int axis{};
    bool inspecting{},surface=true,samples=true,slices=true,plane=true;
    unsigned selected=1,task=0;
    uint64_t row{};
    SurfaceModel model;
    Point delta{};
    double time{},rate=1;
    bool animated{},repeat{};
    void check()const{
        if(!camera.valid()||axis<0||axis>2||(!surface&&!samples)||!model.valid()||model.kind>1||
           !(std::abs(std::hypot(normal[0],normal[1],normal[2])-1)<1e-10))
            throw std::invalid_argument("Invalid layer view");
        if(!(time>=0&&time<=1&&(rate==.5||rate==1||rate==2)))throw std::invalid_argument("Invalid preview time");
        for(double x:delta)if(!std::isfinite(x))throw std::invalid_argument("Invalid translation");
        for(double x:position)if(!std::isfinite(x))throw std::invalid_argument("Slice position");
    }
    std::string encode()const{
        check();
        std::ostringstream out;out.imbue(std::locale::classic());
        out<<std::setprecision(17)<<"layers1 "<<camera.yaw<<" "<<camera.pitch<<" "<<camera.zoom
           <<" "<<camera.x<<" "<<camera.y<<" "<<camera.ortho<<" "<<axis<<" "<<inspecting
           <<" "<<surface<<" "<<samples<<" "<<slices<<" "<<plane<<" "<<row;
        for(auto p:{position,normal})for(double x:p)out<<" "<<x;
        out<<" "<<model.kind;
        if(model.kind){
            out<<" "<<model.count<<" "<<model.condition<<" "<<model.sse;
            for(int i=0;i<3;i++)out<<" "<<model.beta[i]<<" "<<model.se[i];
        }
        if(selected!=1||task)out<<" focus "<<selected<<" "<<task;
        if(animated)out<<" translation "<<time<<" "<<rate<<" "<<repeat<<" "<<delta[0]<<" "<<delta[1]<<" "<<delta[2];
        if(bounds.custom){
            out<<" bounds";
            for(auto p:{bounds.mid,bounds.half})for(double x:p)out<<" "<<x;
        }
        for(size_t i=0;i<names.size();++i)if(!names[i].empty()){
            out<<" name "<<i<<" "<<names[i].size();
            for(auto ch:names[i])out<<" "<<unsigned(ch);
        }
        return out.str();
    }
    static LayerView decode(const std::string& data){
        LayerView v;
        std::istringstream in(data);in.imbue(std::locale::classic());
        std::string magic;
        auto& c=v.camera;c.axes=c.grid=false;
        in>>magic>>c.yaw>>c.pitch>>c.zoom>>c.x>>c.y>>c.ortho>>v.axis>>v.inspecting
          >>v.surface>>v.samples>>v.slices>>v.plane>>v.row;
        for(double& x:v.position)in>>x;
        for(double& x:v.normal)in>>x;
        auto& m=v.model;in>>m.kind;
        if(m.kind){
            m.space=1;
            in>>m.count>>m.condition>>m.sse;
            for(int i=0;i<3;i++)in>>m.beta[i]>>m.se[i];
        }
        bool focus=false;
        while(in&&!in.eof()&&!(in>>std::ws).eof()){
            std::string type;in>>type;
            if(type=="focus"){
                if(focus||!(in>>v.selected>>v.task)||v.selected>31||v.task>=6)
                    throw std::invalid_argument("Invalid scene selection");
                focus=true;continue;
            }
            if(type=="bounds"&&!v.bounds.custom){
                v.bounds.custom=true;
                for(double& x:v.bounds.mid)in>>x;
                for(double& x:v.bounds.half)in>>x;
                continue;
            }
            if(type=="name"){
                size_t i,n;
                if(!(in>>i>>n)||i>=5||n==0||n>80||!v.names[i].empty())throw std::invalid_argument("Invalid layer name");
                for(size_t j=0;j<n;j++){
                    unsigned ch;
                    if(!(in>>ch)||ch<32||ch>65535)throw std::invalid_argument("Invalid label");
                    v.names[i].push_back(wchar_t(ch));
                }
                continue;
            }
            if(v.animated)throw std::invalid_argument("Duplicate time source");
            in>>v.time>>v.rate>>v.repeat>>v.delta[0]>>v.delta[1]>>v.delta[2];
            if(type!="translation")throw std::invalid_argument("Invalid time source");
            v.animated=true;
        }
        if(in.fail()||magic!="layers1"||(!in.eof()&&!(in>>std::ws).eof()))throw std::invalid_argument("Invalid layer record");
        v.check();return v;
    }
};
class LayerDraft {
    std::deque<LayerState> past, future;
    LayerState value;
public:
    const LayerState& get()const noexcept{return value;}
    void bind(LayerState state={}){
        value=std::move(state);
        past.clear();future.clear();
    }
    void beforeSlice(SliceSnapshot s){value.sliceEdit=std::make_shared<SliceSnapshot>(std::move(s));}
    void change(LayerState state){
        if(state.region)state.region->check();
        past.push_back(value);
        if(past.size()>64)past.pop_front();
        future.clear();value=std::move(state);
    }
    bool canStep(bool redo)const{return !(redo?future:past).empty();}
    bool step(bool redo){
        auto& from=redo?future:past;
        auto& to=redo?past:future;
        if(from.empty())return false;
        to.push_back(value);
        value=std::move(from.back());from.pop_back();
        return true;
    }
};
inline Study SampleStudy(const Application::DatasetRecord& rec){
    Study s;s.type=1;s.columns={"X","Y","Z"};s.source=rec.id.value;s.revision=rec.revision;
    return s;
}
inline ScientificRegion EncloseSamples(const Scene& scene,const Study& source,
        const std::set<size_t>& indices,ScientificRegion::Shape shape,double extent){
    if(indices.empty()||scene.rowIds.size()!=scene.values.size()||!std::isfinite(extent)||extent<=0)
        throw std::invalid_argument("Select sample points first");
    ScientificRegion r;r.source=source;r.shape=shape;r.selection=indices;
    auto lo=scene.values.at(*indices.begin()),hi=lo;
    for(auto i:indices)for(int k=0;k<3;k++){
        auto x=scene.values.at(i)[k];
        if(!std::isfinite(x))throw std::invalid_argument("Nonfinite sample");
        lo[k]=std::min(lo[k],x);hi[k]=std::max(hi[k],x);
    }
    for(int k=0;k<3;k++){
        r.center[k]=std::midpoint(lo[k],hi[k]);
        r.size[k]=std::max(extent*.08,hi[k]-lo[k]);
        if(shape!=ScientificRegion::Box)r.size[k]*=std::sqrt(3.);
    }
    if(shape==ScientificRegion::Sphere)r.size.fill(*std::max_element(r.size.begin(),r.size.end()));
    r.check();return r;
}
enum class RegionTool {Move,Rotate,Scale,Stretch};
inline ScientificRegion TransformRegion(ScientificRegion r,RegionTool tool,size_t axis,double value){
    if(axis>2||!std::isfinite(value))throw std::invalid_argument("Invalid transform");
    switch(tool){
        case RegionTool::Move:r.center[axis]+=value;break;
        case RegionTool::Rotate:r.angles[axis]+=value;break;
        case RegionTool::Scale:for(auto& v:r.scale)v*=value;break;
        case RegionTool::Stretch:r.scale[axis]*=value;break;
    }
    r.check();return r;
}
// Wire grid in data space. Never feed its samples back to the solver.
template<class Line> void PlaneGrid(const SpatialFit& fit,Line line){
    if(fit.model.kind!=1)throw std::invalid_argument("Expected OLS plane");
    auto point=[&](int i,int j){
        double x=std::lerp(fit.stats.minimum[0],fit.stats.maximum[0],i/12.);
        double y=std::lerp(fit.stats.minimum[1],fit.stats.maximum[1],j/12.);
        return Point{x,y,fit.predict(x,y)};
    };
    for(int i=0;i<=12;i++){
        line(point(i,0),point(i,12));
        line(point(0,i),point(12,i));
    }
}
}
