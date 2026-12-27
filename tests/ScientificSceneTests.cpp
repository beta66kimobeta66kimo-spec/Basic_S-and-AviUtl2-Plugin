// SPDX-License-Identifier: GPL-3.0-only
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Standalone/ScientificRenderer.h"
#include "Standalone/ScientificLayers.h"
#include "Application/MathematicalModel.h"
#include "Standalone/ScientificFit.h"
#include "Standalone/ScientificFunctions.h"
#include "Standalone/ScientificResults.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataTransformationPipeline.h"
#include <windows.h>
#include <psapi.h>
#include <chrono>
#include <future>
#include <thread>
#include <dxgi.h>
#include <iostream>
#include <iomanip>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
using namespace Scientific3D;
using namespace DataModel;
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
void spatial(){
    TypedDataset d;d.columns={{"x","X"},{"y","Y"},{"z","Z"}};
    std::array<std::string,3> ids{"x","y","z"};
    auto add=[&](double x,double y,double z){
        DatasetRow r;r.stableId=(1ULL<<55)+d.rows.size();
        r.cells={DatasetCell::Finite(x),DatasetCell::Finite(y),DatasetCell::Finite(z)};
        d.rows.push_back(std::move(r));
    };
    auto closeXYZ=[](double a,double b){assert(std::abs(a-b)<1e-10);};
    for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int noise:{-1,1})add(x,y,2+3*x-4*y+noise);
    add(10,20,30);d.rows[18].cells[0]=DatasetCell::Missing();
    auto f=AnalyzeXYZ(d,ids,{1});
    assert(f.stats.n==18&&f.stats.excluded==1&&f.rows[17]==(1ULL<<55)+17);
    closeXYZ(f.stats.mean[2],2);closeXYZ(f.stats.covariance.values[2],36./17);
    closeXYZ(f.stats.correlation.values[1],0);closeXYZ(f.stats.covariance.values[8],318./17);
    closeXYZ(f.stats.distance({0,0,0},{3,4,0},false),5);
    closeXYZ(f.stats.distance({0,0,0},{1,0,0},true),std::sqrt(17./12));
    closeXYZ(f.stats.mahalanobis({0,0,3}),std::sqrt(17./18));
    closeXYZ(f.model.sse,18);closeXYZ(f.rmse,1);closeXYZ(f.model.beta[2],-4);
    closeXYZ(f.model.se[1],std::sqrt(.1));closeXYZ(f.r2,300./318);
    closeXYZ(f.residual[0],-1);closeXYZ(f.adjusted,1-18./318*17/15);
    auto s=Scatter(d,ids);s.analysis=std::make_shared<SpatialFit>(AnalyzeXYZ(d,ids,f.model,true));
    Overlay(s,25,true);assert(!s.overlay.empty()&&s.overlay.size()%2==0);
    auto bad=f.model;bad.beta[0]+=2;
    try{AnalyzeXYZ(d,ids,bad,true);assert(false);}catch(std::invalid_argument&){}
    d.rows.clear();
    for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++)add(x,y,1+2*x-3*y+.5*x*x+1.5*x*y-.75*y*y);
    auto q=AnalyzeXYZ(d,ids,{2});
    double expected[]={1,2,-3,.5,1.5,-.75};
    for(int j=0;j<6;j++)closeXYZ(q.model.beta[j],expected[j]);
    closeXYZ(q.rmse,0);closeXYZ(q.r2,1);closeXYZ(q.adjusted,1);
    d.rows.clear();
    for(auto& col:d.columns)col.unit="m";
    for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)add(x,y,2+3*x-4*y);
    auto exact=AnalyzeXYZ(d,ids,{1});
    closeXYZ(exact.rmse,0);closeXYZ(exact.model.beta[1],3);
    closeXYZ(std::abs(exact.stats.orthogonal({0,0,3})),1/std::sqrt(26.));
    assert(!exact.stats.distanceOK);
    d.rows.clear();
    for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)add(2+3*x-4*y,y,-x);
    closeXYZ(std::abs(AnalyzeXYZ(d,ids,{}).stats.orthogonal({3,0,0})),1/std::sqrt(26.));
    d.rows.clear();
    for(int i=0;i<10;++i)add(i,i,2-i);
    try{AnalyzeXYZ(d,ids,{}).stats.normal();assert(false);}catch(std::invalid_argument&){} 
    assert(!AnalyzeXYZ(d,ids,{}).stats.distanceOK);
    try{AnalyzeXYZ(d,ids,{1});assert(false);}catch(std::invalid_argument&){}
    std::stop_source stop;stop.request_stop();
    try{AnalyzeXYZ(d,ids,{1},false,stop.get_token());assert(false);}catch(std::runtime_error&){}
    d.rows.clear();
    for(int i=0;i<160;++i){
        if(i==3){add(0,0,0);d.rows[i].cells[2]=DatasetCell::Missing();continue;}
        double t=i*.21;add(std::cos(t)+(i%2)*4,std::sin(t),t/12);
    }
    std::cout.precision(17);
    for(unsigned int kind=1;kind<=2;++kind){
        auto a=AnalyzeXYZ(d,ids,{kind});
        std::cout<<"reference,"<<kind;
        for(double b:a.model.beta)std::cout<<","<<b;
        for(double b:a.model.se)std::cout<<","<<b;
        for(double v:a.stats.covariance.values)std::cout<<","<<v;
        std::cout<<","<<a.stats.mahalanobis({1,0,0})<<","<<a.rmse<<","<<a.r2<<","<<a.adjusted<<","<<a.model.sse<<std::endl;
        assert(a.rows.at(3)==(1ULL<<55)+4);
    }
    d.rows.clear();
    for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++)add(x*1e65,y*1e-65,1+2*x-3*y+.5*x*x+1.5*x*y-.75*y*y);
    auto scaled=AnalyzeXYZ(d,ids,{2});
    closeXYZ(scaled.rmse,0);closeXYZ(scaled.predict(1e65,1e-65),1.25);
    d.rows.clear();
    if(std::getenv("BASICS_XYZ_BENCH")){
        d.rows.clear();
        for(size_t count:{1000,10000,100000,1000000}){
            while(d.rows.size()<count){
                size_t j=d.rows.size();double x=double(j%97)/97,y=double(j%71)/71;
                add(x,y,2+3*x-4*y+double(j%11)/100);
            }
            for(unsigned int kind=1;kind<=2;++kind){
                auto t=Clock::now();
                auto fit=AnalyzeXYZ(d,ids,{kind});
                auto time=ms(t);
                PROCESS_MEMORY_COUNTERS pm{};GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm));
                std::cout<<"xyz,"<<count<<","<<kind<<","<<time<<","<<pm.PeakWorkingSetSize<<","<<fit.rmse<<std::endl;
            }
        }
    }
}
void test(){
    spatial();
    for(HRESULT error:std::array<HRESULT,4>{DXGI_ERROR_DEVICE_RESET,DXGI_ERROR_DEVICE_REMOVED,E_FAIL,E_OUTOFMEMORY}){
        RenderSession session;
        int calls=0;
        assert(session.Run([&](bool fallback){++calls;if(!fallback)throw error;}));
        assert(calls==2 && session.failure==error);
        auto fail=[&](bool){++calls;throw error;};
        assert(!session.Run(fail)&&session.blocked&&calls==4);
        assert(!session.Run(fail)&&calls==4);
    }
    Camera camera{};
    for(float bad:{0.f,-1.f,float(NAN),float(INFINITY)}){
        camera.zoom=bad;
        try{Transform(camera,1);assert(false);}catch(std::invalid_argument&){}
        camera.fit();
        try{Transform(camera,bad);assert(false);}catch(std::invalid_argument&){}
    }
    for(bool ortho:{true,false})for(float aspect:{.1f,1.f,10.f})for(float yaw:{0.f,.7f,2.f}){
        camera.ortho=ortho;camera.yaw=yaw;camera.fit();
        auto m=Transform(camera,aspect);
        for(int i=0;i<8;i++){
            auto clip=[&](int j){return m[j]*(i&1?1:-1)+m[j+4]*(i&2?1:-1)+m[j+8]*(i&4?1:-1)+m[j+12];};
            assert(clip(2)>0&&clip(2)<clip(3)&&std::abs(clip(0))<clip(3)&&std::abs(clip(1))<clip(3));
        }
    }
    assert(std::abs(Position(10,1,100,true))<1e-6);
    assert(Position(DBL_MAX,std::nextafter(DBL_MAX,0.),DBL_MAX,true)==1);
    assert(Position(1,1e-300,1e300,true)==0);
    assert(Position(0,-DBL_MAX,DBL_MAX,false)==0);
    assert(Position(1e-310,0,2e-310,false)==0);
    assert(Position(1e16+2,1e16,1e16+4,false)==0);
    assert(std::abs(MidTick(.001,.1,true)-.01)<1e-12);
    for(double bad:{-1.,0.,double(NAN)})try{Position(bad,bad,2,true);assert(false);}catch(std::domain_error&){}
    camera.yaw=camera.pitch=0;
    camera.x=.25f;
    for(bool ortho:{true,false}){
        camera.ortho=ortho;
        auto m=Transform(camera,2);
        assert(std::abs(m[12]/m[15]-.25f)<1e-6f);
        assert(std::abs(m[0]/m[15]-1/3.9f)<1e-6f);
        assert(m[9]>0 && m[14]>0 && m[14]<m[15]);
        assert(ortho?m[7]==0:m[7]>.99f);
    }
    auto s=Surface();
    assert(s.vertices.size()==4225 && s.indices.size()==24576);
    for(auto i:s.indices)assert(i<s.vertices.size());
    assert(s.vertices[32*65+48].z==1 && s.vertices[32*65+16].z==-1);
    assert(s.vertices.front().x==-1 && s.vertices.back().y==1 && s.vertices[1].x==-.96875f);
    assert(Normalize(0,-DBL_MAX,DBL_MAX)==0 && Normalize(1,1,1)==0);
    assert(Normalize(1e-300,0,1e-300)==1);
    TypedDataset d;
    d.columns={{"a","a"},{"b","b"},{"c","c"}};
    auto load=[&](std::stop_token t={}){return Scatter(d,{"c","b","a"},t);};
    try{load();assert(false);}catch(std::invalid_argument&){}
    DatasetRow r;r.stableId=123;
    r.cells={DatasetCell::Finite(2),DatasetCell::Finite(-5),DatasetCell::Finite(12)};
    d.rows.push_back(r);
    for(double x:{double(NAN),double(INFINITY)}){r.cells[1].value=x;d.rows.push_back(r);}
    r.cells[1]=DatasetCell::Missing();d.rows.push_back(r);
    auto a=load();
    assert(a.vertices.size()==1 && a.vertices[0].x==0 && a.rowIds[0]==123 && a.excluded==3);
    assert(a.low[0]==12 && a.high[2]==2);
    {
        auto data=d;
        auto row=data.rows[0];
        row.stableId=456;row.cells[0]=DatasetCell::Finite(0);data.rows.push_back(row);
        row.stableId=789;row.cells[0]=DatasetCell::Finite(20);data.rows.push_back(row);
        Settings cfg;
        cfg.axes[0]={true,true,1,10};
        auto projected=Scatter(data,{"a","b","c"},{},nullptr,cfg);
        assert(projected.rowIds==std::vector<uint64_t>{123}&&projected.domain==1&&projected.outside==1&&projected.excluded==3);
        cfg.equal=true;assert(!cfg.valid());
        cfg.axes[0]={false,true,10,1};assert(!cfg.valid());
        cfg.axes[0]={};
        projected=Scatter(data,{"a","b","c"},{},nullptr,cfg);
        assert(projected.low[1]==-15&&projected.high[1]==5&&projected.vertices[1].x==-1&&data.rows.size()==6);
    }
    std::stop_source stop;stop.request_stop();
    try{load(stop.get_token());assert(false);}catch(std::runtime_error&){}
    d.columns[0].valueType=DatasetValueType::Int64;
    d.rows[0].cells[0]=DatasetCell::Integer(9007199254740993LL);
    try{load();assert(false);}catch(std::range_error&){}
    try{Surface(1);assert(false);}catch(std::invalid_argument&){}
    d.rows.clear();
    r.cells[1]=DatasetCell::Finite(-2);
    for(int i=0;i<100000;i++){
        r.stableId=500000-i;
        r.cells[0]=DatasetCell::Integer(i);
        d.rows.push_back(r);
    }
    auto snapshot=d;
    d.rows[0].cells[0]=DatasetCell::Integer(-999);
    auto cloud=Scatter(snapshot,{"a","b","c"});
    assert(cloud.rowIds.front()==500000 && cloud.rowIds.back()==400001);
    assert(cloud.vertices.size()==100000 && cloud.vertices.front().x==-1);
    assert(cloud.vertices.back().x==1 && cloud.low[0]==0 && cloud.high[0]==99999);
    assert(cloud.vertices.back().y==0 && d.rows[0].cells[0].IntegerValue()==-999);
    std::stop_source source;
    Ticket task{"xyz",5,1,source.get_token()};
    assert(task.accepts("xyz",5,1) && !task.accepts("xyz",6,1) && !task.accepts("other",5,1));
    assert(!task.accepts("xyz",5,2));
    std::atomic<unsigned> progress{};
    auto pending=std::async(std::launch::async,[&]{
        try{Scatter(snapshot,{"a","b","c"},task.token,&progress);}
        catch(std::runtime_error&){return task.token.stop_requested();}
        return false;
    });
    while(!progress.load() && pending.wait_for(std::chrono::seconds(0))!=std::future_status::ready)
        std::this_thread::yield();
    source.request_stop();
    pending.get(); // completion can race cancellation, but even a completed result must be rejected
    assert(!task.accepts("xyz",5,1));
    assert(Scatter(snapshot,{"c","a","b"}).vertices.size()==100000);
}
// Benchmark a project produced by the native CSV workflow. No benchmark
// statistics or renderer inputs are persisted into the source project.
void checkImport(const TypedDataset& d){
    std::array<std::string,3> ids{"column.2","column.3","column.4"};
    assert(d.columns.size()==10);
    std::cout.precision(17);
    for(auto& c:d.columns)std::cout<<"type,"<<c.displayName<<","<<int(c.valueType)<<"\n";
    auto begin=Clock::now();
    for(size_t i=0;i<d.rows.size();++i){
        auto& row=d.rows[i];
        assert(row.stableId==i+1);
        assert(row.cells[0].IntegerValue()==18014398509481985LL+3LL*i);
    }
    std::cout<<"lookup,"<<d.rows.size()<<","<<ms(begin)<<"\n";
    for(unsigned kind=1;kind<=2;++kind){
        begin=Clock::now();
        auto f=AnalyzeXYZ(d,ids,{kind});
        std::cout<<"duration,"<<kind<<","<<ms(begin)<<"\n";
        auto& a=f.stats;
        auto& c=d.rows[f.rows.front()-1].cells;
        Point x{c[1].value,c[2].value,c[3].value};
        size_t valid=0;
        for(auto& row:d.rows)if(row.cells[3].status==DatasetCellStatus::Finite){
            assert(valid<f.rows.size()&&f.rows[valid]==row.stableId&&f.observed[valid]==row.cells[3].value);
            ++valid;
        }
        assert(valid==f.rows.size());
        std::cout<<"result,"<<kind<<","<<a.n<<","<<a.excluded;
        for(auto v:a.mean)std::cout<<","<<v;
        for(auto v:a.covariance.values)std::cout<<","<<v;
        for(auto v:a.correlation.values)std::cout<<","<<v;
        auto eigen=a.axes.values;std::sort(eigen.begin(),eigen.end());
        for(auto v:eigen)std::cout<<","<<v;
        std::cout<<","<<a.distance(x,a.mean,false)<<","<<a.mahalanobis(x);
        for(int j=0;j<(kind==1?3:6);++j)std::cout<<","<<f.model.beta[j]<<","<<f.model.se[j];
        std::cout<<","<<f.model.sse<<","<<f.rmse<<","<<f.r2<<","<<f.adjusted<<","<<f.residual.front()<<","<<f.residual.back()<<std::endl;
    }
}
void profile(HWND win,const TypedDataset* imported){
    std::wcout<<L"warp,round,n,frame,geometry,device,swapchain,shader,buffers,resize,submit,present,gpu,total,private,working,gdi,user,handles,snapshot,extract,normalize,drawn,pick,cpu_ms\n";
    auto process=GetCurrentProcess();
    for(int round=0;round<3;++round)for(int k=0;k<2;k++){
        bool warp=(round+k)%2!=0;
        auto renderer=CreateRenderer(win,warp,true);
        std::wcerr<<renderer->Device()<<std::endl;
        for(unsigned i=0;i<(imported?1u:5u);i++){
            unsigned n=std::array<unsigned,5>{0,1000,10000,100000,1000000}[(i+round)%5];
            auto t=Clock::now();
            double snapshot=0,extract=0,normalize=0;
            Scene s;
            if(imported){
                const std::array<std::string,3> ids{"column.2","column.3","column.4"};
                n=unsigned(imported->rows.size());
                const auto frozen=*imported;snapshot=ms(t);
                auto start=Clock::now(),mapped=start;
                s=Scatter(frozen,ids,{},nullptr,{},&mapped);
                extract=std::chrono::duration<double,std::milli>(mapped-start).count();
                normalize=ms(mapped);
                s.analysis=std::make_shared<SpatialFit>(AnalyzeXYZ(frozen,ids,{2}));
                assert(s.rowIds==s.analysis->rows);
                Overlay(s,33);
            }
            else if(!n)s=Surface();
            else{
                TypedDataset data;
                data.columns={{"a","a"},{"b","b"},{"c","c"}};
                for(unsigned j=0;j<n;++j){
                    double x=j*.01;
                    data.rows.push_back({j+1,{DatasetCell::Finite(std::sin(x)),DatasetCell::Finite(std::cos(x)),DatasetCell::Finite(2.*j/n-1)}});
                }
                t=Clock::now();
                const auto frozen=data;
                snapshot=ms(t);
                auto start=Clock::now(),mapped=start;
                s=Scatter(frozen,{"a","b","c"},{},nullptr,{},&mapped);
                extract=std::chrono::duration<double,std::milli>(mapped-start).count();
                normalize=ms(mapped);
                if(std::getenv("BASICS_XYZ_OVERLAY")){
                    s.analysis=std::make_shared<SpatialFit>(AnalyzeXYZ(frozen,{"a","b","c"},{1}));
                    Overlay(s,33);
                    assert(s.analysis->stats.n==n&&!s.overlay.empty());
                }
            }
            double prep=n?extract+normalize:ms(t);
            auto cpu=[&]{
                FILETIME created{},ended{},kernel{},user{};
                GetProcessTimes(process,&created,&ended,&kernel,&user);
                auto ticks=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
                return (ticks(kernel)+ticks(user))/10000.;
            };
            for(int f=-5;f<45;f++){
                MSG msg;
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
                if(!IsWindow(win))throw E_ABORT;
                Camera c;
                if(f>=20){c.yaw+=.017f*f;c.zoom=1+.15f*std::sin(.1f*f);}
                t=Clock::now();
                auto before=cpu();
                renderer->Draw(s,n,c,900+(f>=40?f:0),640,true);
                auto total=ms(t);
                auto startPick=Clock::now();
                s.picked=Pick(s,c,900+(f>=40?f:0),640,450,320,warp);
                auto picking=ms(startPick),cpuCost=cpu()-before;
                if(imported&&s.picked!=SIZE_MAX){
                    auto id=s.rowIds.at(s.picked);
                    assert(imported->rows[id-1].cells[0].IntegerValue()==18014398509481985LL+3LL*(id-1));
                }
                auto p=renderer->Profile();
                PROCESS_MEMORY_COUNTERS_EX pm{};DWORD handles{};
                GetProcessMemoryInfo(process,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm));
                GetProcessHandleCount(process,&handles);
                std::wcout<<warp<<L","<<round<<L","<<n<<L","<<f<<L","<<prep<<L","<<p.device<<L","<<p.chain
                    <<L","<<p.compile<<L","<<p.buffers<<L","<<p.resize<<L","<<p.submit<<L","<<p.present
                    <<L","<<p.gpu<<L","<<total<<L","<<pm.PrivateUsage<<L","<<pm.WorkingSetSize<<L","
                    <<GetGuiResources(process,0)<<L","<<GetGuiResources(process,1)<<L","<<handles
                    <<L","<<snapshot<<L","<<extract<<L","<<normalize<<L","<<DisplayCount(s,warp)<<L","<<picking<<L","<<cpuCost<<L"\n";
            }
        }
    }
}
template<class F> void rejects(F f){
    try{f();}catch(const std::exception&){return;}
    assert(false);
}
void analytical(){
    FunctionSpec f;f.samples=9;f.a=f.c=-1;f.b=f.d=1;
    for(int k=0;k<3;k++){
        f.formula[0]=std::array{L"x^2+y^2",L"sin(x)*cos(y)",L"exp(-(x^2+y^2))"}[k];
        auto s=Sample(f);
        assert(s.vertices.size()==81&&s.indices.size()==384);
        for(auto i:s.indices)assert(i<81);
        for(int i=0;i<81;i++){
            double x=(i%9)*.25-1,y=(i/9)*.25-1;
            double z=k==0?x*x+y*y:k==1?std::sin(x)*std::cos(y):std::exp(-x*x-y*y);
            assert(std::abs(std::lerp(s.low[2],s.high[2],(1.+s.vertices[i].z)/2)-z)<2e-7);
        }
    }
    {
        std::vector<Point> exact;
        f.formula[0]=L"gain*sin(x+t)+cbrt(y)+log2(8)+expm1(0)+log1p(0);gain=2;t=pi/2";
        Sample(f,{},nullptr,&exact);
        assert(exact.size()==81);
        for(auto p:exact)assert(std::abs(p[2]-(2*std::cos(p[0])+std::cbrt(p[1])+3))<1e-13);
        f.formula[0]=L"sinh(x)+cosh(y)+tanh(x)+arcsin(x)+arccos(y)+arctan(x)+asinh(y)+acosh(1+x*x)+atanh(y/2)";
        Sample(f,{},nullptr,&exact);
        for(auto p:exact){
            auto [x,y,z]=p;
            double a=std::exp(x),b=std::exp(y),q=1+x*x;
            auto ref=(a-1/a+b+1/b)/2+(a*a-1)/(a*a+1)+std::asin(x)+std::acos(y)+std::atan(x)
                +std::log(y+std::sqrt(1+y*y))+std::log(q+std::sqrt(q*q-1))+.5*std::log((2+y)/(2-y));
            assert(std::abs(z-ref)<1e-12);
        }
        for(auto bad:{L"asin(x*2)",L"acos(x*2)",L"atanh(x)",L"acosh(x)",L"sinh(1000)",L"atan2(y,x)"}){
            f.formula[0]=bad;rejects([&]{Sample(f);});
        }
        f.formula[0]=L"gain*x;gain=-3";
        Sample(f,{},nullptr,&exact);assert(exact.back()[2]==-3);
        for(auto bad:{L"x;x=2",L"x;gain=2;gain=3",L"z",L"log1p(x)",L"t;t=1/0",L"a;a=inf"}){
            f.formula[0]=bad;rejects([&]{Sample(f);});
        }
    }
    f.samples=512;f.formula[0]=L"x+y";assert(Sample(f).vertices.size()==512*512);
    f.samples++;rejects([&]{Sample(f);});
    f.samples=2;
    for(auto bad:{L"1/x",L"sqrt(-1)",L"exp(9000)",L"t",L"NaN",L"Infinity"}){
        f.formula[0]=bad;rejects([&]{Sample(f);});
    }
    f.curve=true;f.formula={L"cos(t)",L"sin(t)",L"t"};f.samples=101;
    f.a=0;f.b=2*std::numbers::pi;
    auto h=Sample(f);assert(h.curve&&h.indices.empty()&&h.vertices.size()==101);
    for(int i=0;i<=100;i++){
        auto p=h.vertices[i];double t=i*f.b/100;
        assert(std::abs(p.x-std::cos(t))<1e-6&&std::abs(p.y-std::sin(t))<1e-6&&std::abs(p.z-(i*.02-1))<1e-6);
    }
    f.a=f.b;rejects([&]{Sample(f);});
}
void analysisScene(const char* file){
    using namespace Application;
    using namespace Statistics;
    TypedDataset d;d.sourceId="test.source";
    for(auto name:{"x","y","z"})d.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Numeric});
    const uint64_t first=(1ULL<<54)+37;
    for(unsigned i=0;i<160;i++){
        double t=i*.21;
        d.rows.push_back({first+i,{DatasetCell::Finite(std::cos(t)+(i%2)*4),
            DatasetCell::Finite(std::sin(t)),i==3?DatasetCell::Missing():DatasetCell::Finite(t/12)}});
    }
    DatasetRegistry reg;
    DataModel::DatasetId id{d.sourceId};
    assert(reg.Create({id,L"Study",1,d,{}}).Succeeded());
    auto input=*reg.Capture(id);
    Specification spec{"pc","pca.cov",id,1,12,Descriptive{{"x","y","z"}},Missing::Exclude};
    auto fit=Run(spec,input);assert(fit.Ok()&&Publish(reg,fit,12).Succeeded());
    spec.id="km";spec.method="cluster.lloyd";spec.seed=42;
    std::get<Descriptive>(spec.parameters).clusters.k=2;
    auto km=Run(spec,input);assert(km.Ok()&&Publish(reg,km,12).Succeeded());
    spec.id="tree";spec.method="cluster.tree";spec.seed.reset();
    auto tree=Run(spec,input);assert(tree.Ok()&&Publish(reg,tree,12).Succeeded());
    auto extra=d;extra.sourceId="second";
    for(size_t i=0;i<extra.rows.size();++i)
        extra.rows[i].cells[1]=DatasetCell::Finite(3+std::cos(double(i)*.11));
    assert(reg.Create({{"second"},L"Replica",1,extra,{}}).Succeeded());
    if(file){
        EditorStateSession history;assert(history.CommitDatasetRegistry(reg,{}).Applied());
        WorkflowDocumentController workflow{Workflow::WorkflowId{"study"}};
        assert(ProjectSerializer::Save(CaptureBasicSDocument(history,workflow),file).IsSuccess());
        BasicSDocumentSnapshot opened;assert(ProjectSerializer::Load(file,opened).IsSuccess());
        reg=opened.datasets;input=*reg.Capture(id);
    }
    auto pc=Restore(*reg.Resolve({"pc"}));auto groups=Restore(*reg.Resolve({"km"}));
    auto scene=Scores(pc,input,{});ApplyGroups(scene,groups,input);
    auto all=Scatter(input.Dataset(),{"x","y","x"});
    ApplyGroups(all,Restore(*reg.Resolve({"tree"})),input);
    assert(all.groups[0]==1&&all.groups[1]+all.groups[2]==159);
    assert(scene.rowIds.size()==159&&scene.excluded==1&&scene.groups[1]+scene.groups[2]==159);
    auto& scores=std::get<Statistics::Matrix>(fit.outputs.at("scores"));
    auto& labels=std::get<Statistics::Matrix>(km.outputs.at("row.hi.lo.cluster"));
    for(size_t i=0;i<159;++i){
        auto v=scene.vertices[i];assert(scene.rowIds[i]==first+i+(i>=3));
        assert(v.kind==float(palette[size_t(labels.values[3*i+2])]));
        for(int j=0;j<3;j++){
            double x=std::array{v.x,v.y,v.z}[j];
            assert(std::abs(std::lerp(scene.low[j],scene.high[j],(1+x)/2)-scores.values[3*i+j])<1e-6);
            assert(scene.names[j].find(Percent(fit.table.rows[j].cells[3].value))!=std::string::npos);
        }
    }
    std::stop_source stop;stop.request_stop();
    rejects([&]{Scores(pc,input,{},stop.get_token());});
    groups.provenance.revision++;rejects([&]{ApplyGroups(scene,groups,input);});
    pc.provenance.revision++;rejects([&]{Scores(pc,input,{});});
    pc.provenance.revision--;std::get<Statistics::Matrix>(pc.outputs.at("scores")).columns=2;
    rejects([&]{Scores(pc,input,{});});
}
void research(){
    using namespace ScientificData;
    using C=DatasetCell;
    TypedDataset d;d.sourceId="time";
    d.columns={{"t","Time"},{"v","Value"},{"z","Index"}};
    d.columns[0].unit="s";d.columns[1].unit="mm";
    auto make=[&](uint64_t rev=1,std::stop_token token={}){
        return TimeSeries(Application::DatasetReadSnapshot({{"time"},L"Trace",rev,d,{}}),"t","v",token);
    };
    rejects([&]{make();});
    for(unsigned i=0;i<100000;i++){
        d.rows.push_back({100000-i,{C::Finite(double(i)*i*.00001+double(i)),i==1?C::Missing():C::Finite(i+.125),C::Finite(i%7)}});
    }
    SolverResult simulation{"synthetic","irregular",{}, {},0,SolverResult::Status::Complete,"","fixture",make()};
    const auto& trace=simulation.series();
    auto xy=trace.points();
    auto layout=DataModel::BuildXPlotLayout(xy,XLayoutMode::Numeric,0,1000);
    auto cloud=TimeCloud(simulation,"z");
    assert(layout.valid&&layout.positions.size()==99999&&trace.size()==100000&&trace.seek(1.5)==2);
    assert(cloud.names[0]=="Time [s]"&&cloud.names[1]=="Value [mm]"&&cloud.excluded==1);
    for(size_t i=0;i<xy.points.size();++i){
        assert(xy.points[i].x==cloud.values[i][0]&&xy.points[i].y==cloud.values[i][1]);
        assert(cloud.rowIds[i]==100000-i-(i>0));
    }
    assert(make(2).snapshot().Revision()==2&&trace.snapshot().Revision()==1);
    std::stop_source stop;stop.request_stop();rejects([&]{make(1,stop.get_token());});
    for(double x:{0.,-1.,std::numeric_limits<double>::infinity()}){
        d.rows[1].cells[0]=C::Finite(x);rejects([&]{make();});
    }
    assert(trace.at(1)>1);
    d.rows[1].cells[0]=C::Finite(.75);
    d.rows[2].cells[1]=C::Finite(std::numeric_limits<double>::quiet_NaN());
    rejects([&]{make();});
    assert(trace.sample(2).value==2.125&&trace.measure().unit=="mm");
    simulation.status=SolverResult::Status::Cancelled;rejects([&]{TimeCloud(simulation,"z");});
    TypedDataset a,b;a.columns=b.columns=d.columns;
    for(auto n:{10u,10000u,100000u}){
        for(unsigned i=unsigned(a.rows.size());i<n;i++)
            a.rows.push_back({i+10,{C::Finite(i+1),C::Finite(2),C::Finite(3)}});
        Settings cfg;cfg.axes[0].log=true;
        auto s=Scatter(a,{"t","v","z"},{},nullptr,cfg);
        for(bool ortho:{false,true}){
            Camera camera;camera.ortho=ortho;camera.yaw=1.3f;
            auto m=Transform(camera,2);auto x=s.vertices[0].x;
            auto w=m[3]*x+m[15];
            auto hit=Pick(s,camera,800,400,400*(1+(x*m[0]+m[12])/w),200*(1-(x*m[1]+m[13])/w),false);
            assert(hit==0&&s.rowIds[hit]==10&&Pick(s,camera,800,400,0,0,false)==SIZE_MAX);
        }
        auto count=DisplayCount(s,true);assert(count==(std::min)(n,10000u));
        for(size_t i=1;i<count;++i)assert(DisplayIndex(i-1,count,n)<DisplayIndex(i,count,n)&&DisplayIndex(i,count,n)<n);
    }
    b.rows.push_back({10,{C::Finite(-2),C::Finite(9),C::Finite(3)}});
    auto both=Scatter(a,{"t","v","z"},{},nullptr,{},nullptr,&b);
    assert(both.low[0]==-2&&both.high[0]==100000&&both.series.back()==1&&both.series.front()==0);
    assert(both.rowIds.front()==both.rowIds.back()&&both.groups[1]==100000&&both.groups[2]==1);
    ProtectGroups(both);
    assert(both.softwareRows.size()==10000&&DisplaySlot(both,100000,10000)==9999);
    assert(DisplayRow(both,9999,10000)==100000&&DisplayRow(both,9999,100001)==9999);
    assert(Scatter(a,{"t","v","z"},{},nullptr,{},nullptr,&b,2).rowIds.size()==1);
    b.columns[0].unit="days";rejects([&]{Scatter(a,{"t","v","z"},{},nullptr,{},nullptr,&b);});
    Scene overlap;assert(Pick(overlap,{},100,100,50,50,false)==SIZE_MAX);
    overlap.rowIds={2,1};overlap.vertices={{0,0,0,1},{0,0,0,1}};
    assert(Pick(overlap,{},100,100,50,50,false)==0);
    Camera straight;straight.ortho=true;straight.yaw=straight.pitch=0;
    overlap.vertices[1].y=-1;
    assert(Pick(overlap,straight,100,100,50,50,false)==1);
    overlap.sampleLayer={{0,0,0,1}};
    assert(Pick(overlap,straight,100,100,50,50,true,true)==0);
    overlap.showSamples=false;
    assert(Pick(overlap,straight,100,100,50,50,true,true)==SIZE_MAX);
    assert(Pick(overlap,straight,100,100,50,50,false)==1);
    overlap.showModel=false;
    assert(Pick(overlap,straight,100,100,50,50,false)==SIZE_MAX);
    Scene sampled;sampled.rowIds.resize(limit);sampled.vertices.resize(limit,{3,3,3,1});
    size_t visible=DisplayIndex(789,10000,limit);
    sampled.vertices[visible]={0,0,0,1};
    assert(Pick(sampled,straight,100,100,50,50,true)==visible);
    sampled.vertices[visible]={3,3,3,1};sampled.vertices[visible+1]={0,0,0,1};
    assert(Pick(sampled,straight,100,100,50,50,true)==SIZE_MAX);
}
static void modelRegionChecks(){
    using namespace ScientificData;
    ModelSpec m;auto& c=m.run;c.id="simulation.v1.17";c.revision=1;c.oscillator=false;c.end=2;c.step=.01;
    m.initial="1";m.parameters="r=0.5:1/s";m.equations="r*x";
    for(int j=0;j<3;++j){
        c.rk4=j==1;c.adaptive=j==2;
        auto r=RunModel(m);auto& ts=r.series();
        assert(ts.size()==201&&std::abs(ts.sample(200).value-std::exp(1.))<(j?1e-9:.008));
    }
    m.parameters="r=0.5;K=10";m.equations="r*x*(1-x/K)";
    auto logistic=RunModel(m);
    assert(std::abs(logistic.series().sample(200).value-10/(1+9/std::exp(1.)))<1e-9);
    {
        // Compare the two independent fractions to a three-state reference.
        auto sir=m;
        sir.initial="0.99;0.01";
        sir.parameters="b=0.4:1/s;g=0.1:1/s";
        sir.equations="-b*x*y;b*x*y-g*y";
        auto result=RunModel(sir);
        auto& rows=result.series().snapshot().Dataset().rows;
        double susceptible=.99,infected=.01,removed=0;
        for(size_t i=0;i<rows.size();++i){
            double x=rows[i].cells[1].value,y=rows[i].cells[2].value;
            assert(x>=0&&y>=0&&1-x-y>=-1e-14);
            assert(std::abs(x-susceptible)<1e-7&&std::abs(y-infected)<1e-7&&std::abs(1-x-y-removed)<1e-7);
            assert(std::abs(susceptible+infected+removed-1)<1e-12);
            for(int j=0;j<1000;++j){
                double infections=.4*susceptible*infected*1e-5,recovery=.1*infected*1e-5;
                susceptible-=infections;infected+=infections-recovery;removed+=recovery;
            }
        }
    }
    for(auto expr:{"z","q","unknown(t)","1/0","sqrt(-1)","exp(1000)","x;y","x=1","x|t"}){
        m.equations=expr;rejects([&]{RunModel(m);});
    }
    m.initial="10;5";m.equations="a*x-b*x*y;d*x*y-c*y";
    m.parameters="a=1;b=0.1;c=1.5;d=0.075";
    auto lv=RunModel(m);auto& data=lv.series().snapshot().Dataset();
    assert(std::abs(data.rows[200].cells[1].value-35.31436742210434)<1e-8);
    assert(std::abs(data.rows[200].cells[2].value-5.0609403729666935)<1e-8);
    Application::DatasetRecord rec{{c.id},L"LV",1,data,{}};
    auto restored=ModelSpec::read(rec);
    assert(RunModel(restored,lv.series().snapshot()).series().size()==201);
    rec.dataset.rows[4].cells[2].value+=1;
    rejects([&]{RunModel(restored,Application::DatasetReadSnapshot(rec));});
    std::stop_source stop;stop.request_stop();
    rejects([&]{RunModel(m,{},stop.get_token());});
    m.parameters+=";a=2";rejects([&]{RunModel(m);});
    ScientificRegion r;r.center={2,-3,5};r.angles={0,0,90};r.size={4,6,8};r.scale={2,1,.5};
    auto point=r.world({1,0,1});
    assert(std::abs(point[0]-2)<1e-12&&point[1]==1&&point[2]==7);
    assert(r.contains(point)&&!r.contains({2,2,5}));
    r.shape=ScientificRegion::Ellipsoid;
    assert(!r.contains(point)&&r.contains({2,1,5}));
    auto ext=r.extent();assert(std::abs(ext[0]-3)<1e-12&&ext[1]==4&&ext[2]==2);
    r.angles={27,37,59};
    Point u{.3,-.5,.71};auto v=r.local(r.world(u));
    for(int k=0;k<3;k++)assert(std::abs(u[k]-v[k])<1e-12);
    for(double invalid:{0.,-1.,std::numeric_limits<double>::infinity()}){
        r.scale[0]=invalid;rejects([&]{r.check();});
    }
    r.shape=ScientificRegion::Sphere;r.scale={1,1,1};
    rejects([&]{r.check();});r.size={2,2,2};
    assert(r.contains({3,-3,5})&&!r.contains({3,-2,5}));
    Scene s;s.values={{2,1,0},{4,7,2}};s.rowIds={9007199254740993ULL,8};
    r.selection={0,1};r.source.type=1;r.source.source=c.id;r.source.revision=1;
    LayerDraft layers;
    LayerState state;
    auto box=EncloseSamples(s,r.source,{0,1},ScientificRegion::Box,10);
    state.region=std::make_shared<ScientificRegion>(box);layers.change(state);
    auto moved=TransformRegion(box,RegionTool::Move,0,2);
    state.region=std::make_shared<ScientificRegion>(moved);layers.change(state);
    auto stretched=TransformRegion(moved,RegionTool::Stretch,2,3);
    state.region=std::make_shared<ScientificRegion>(stretched);layers.change(state);
    assert(layers.step(false)&&layers.get().region->scale[2]==1);
    assert(layers.step(false)&&layers.get().region->center==box.center);
    assert(layers.step(true)&&layers.step(true)&&layers.get().region->scale[2]==3);
    assert(layers.get().region->center[0]==5&&layers.get().region->selection==r.selection);
    rejects([&]{TransformRegion(r,RegionTool::Stretch,1,2);});
    rejects([&]{TransformRegion(box,RegionTool::Scale,0,0);});
    rejects([&]{EncloseSamples(s,r.source,{2},ScientificRegion::Box,10);});
    layers.bind();assert(!layers.step(false)&&!layers.get().region);
    auto affine=r;affine.angles={0,0,90};affine.scale={2,2,2};
    auto baked=AggregateRegion(affine,s,"test.region",true);
    auto& q=baked.transformed.rows[0].cells;
    assert(std::abs(q[0].value-8)<1e-12&&std::abs(q[1].value+5)<1e-12&&q[2].value==3);
    assert(s.values[0][0]==2&&baked.members.rows[0].cells[0].value==2);
    LayerView view;
    view.row=s.rowIds[0];view.camera.yaw=.82f;view.axis=2;view.position={1.,2.,3.};
    view.bounds={{1,2,3},{2,3,4},true};
    view.names[1]=L"Sample xyz";
    view.bounds.validate({0,0,0},10);
    auto normalized=view.bounds.map({3,2,-1},4);
    assert(normalized.x==1&&normalized.y==0&&normalized.z==-1);
    auto invalid=view.bounds;invalid.half[2]=0;rejects([&]{invalid.validate({0,0,0},10);});
    assert(!LayerView::decode(LayerView{}.encode()).animated);
    LayerView focus;focus.selected=10;focus.task=5;
    assert(LayerView::decode(focus.encode()).selected==10&&LayerView::decode(focus.encode()).task==5);
    rejects([&]{LayerView::decode(focus.encode()+" focus 0 0");});
    rejects([&]{LayerView::decode(LayerView{}.encode()+" focus 32 6");});
    r.sceneState=view.encode();
    auto decoded=LayerView::decode(r.sceneState);
    assert(decoded.names==view.names&&decoded.bounds.half==view.bounds.half&&decoded.row==s.rowIds[0]&&decoded.camera.yaw==view.camera.yaw&&decoded.position==view.position);
    rejects([&]{LayerView::decode(r.sceneState+" xx");});
    rejects([&]{LayerView::decode("layers1 1 1");});
    auto out=AggregateRegion(r,s,"region.v1.1");
    assert(out.members.rows[0].cells[3].textValue=="9007199254740993");
    assert(out.summary.rows[0].cells[0].value==2&&out.summary.rows[0].cells[7].value==3);
    Application::DatasetRegistry reg;
    assert(!out.commit(reg));
    assert(reg.Create(rec).Succeeded());
    auto candidate=reg;assert(out.commit(candidate)&&candidate.Size()==3&&reg.Size()==1);
    auto record=candidate.Resolve({"region.v1.1"});
    assert(record&&RestoreRegion(*record,candidate,r.source,s).selection==r.selection);
    r.source.revision++;
    rejects([&]{RestoreRegion(*record,candidate,r.source,s);});
    Application::EditorStateSession history;
    assert(history.CommitDatasetRegistry(reg,{}).Applied());
    assert(history.CommitDatasetRegistry(candidate,{}).Applied());
    assert(history.Undo()&&history.Redo());
}
int main(int argc,char** argv){
    modelRegionChecks();
    if(argc==3&&std::string_view(argv[1])=="mapping-check"){
        Application::BasicSDocumentSnapshot doc;
        assert(Application::ProjectSerializer::Load(argv[2],doc).IsSuccess());
        int simple=0,comp=0,groups=0,multi=0,extended=0;
        std::cout<<std::setprecision(17);
        for(auto& [id,rec]:doc.datasets.Records()){
            auto& d=rec.dataset;if(d.lineage.empty())continue;
            auto& origin=d.lineage.front();auto& m=origin.transformationId;
            if(!m.starts_with("MM."))continue;
            auto src=doc.datasets.Resolve({origin.sourceDatasetId});
            assert(src&&src->revision==1&&src->dataset.rows.size()==45);
            auto cell=[&](size_t i,size_t j){return d.rows[i].cells[j].value;};
            if(m.starts_with("MM.Groups.")){
                assert(d.rows.size()==3);++groups;
                for(int i=0;i<3;++i){
                    assert(cell(i,1)==15);
                    std::cout<<"group "<<cell(i,0)<<" "<<cell(i,2)<<" "<<cell(i,3)<<" "<<cell(i,4)<<std::endl;
                }
                continue;
            }
            bool predict=m.starts_with("MM.Mechanism."),competitive=m.starts_with("MM.Competitive.");
            bool extra=src->dataset.columns.size()==6;
            if(extra)++extended;else if(predict)++multi;else if(competitive)++comp;else ++simple;
            assert(d.rows.size()==(predict||competitive?45:15));
            for(size_t j=0;j<d.rows.size();++j){
                auto& row=src->dataset.rows[j];
                assert(row.stableId==d.rows[j].stableId);
                auto x=row.cells[1].value,y=row.cells[3].value;
                auto i=row.cells[2].IntegerValue().value();
                assert(cell(j,predict?0:2)==y);
                if(predict){
                    auto a=60*x/(4*(1+i/2.)+x),b=20*x/(1+i/2.+x);
                    if(extra)a=0.5*(30*x+24)/(4+x/4+i/2.);
                    assert(std::abs(cell(j,3)-a)<1e-10&&std::abs(cell(j,4)-b)<1e-10&&std::abs(cell(j,1)-a-b)<1e-10);
                }else{
                    assert(cell(j,0)==x&&(competitive?cell(j,10)==i:i==0));
                    auto fitted=cell(j,4)*x/(cell(j,5)*(1+(competitive?i/cell(j,11):0))+x);
                    assert(std::abs(cell(j,1)-fitted)<1e-10&&std::abs(cell(j,3)-y+fitted)<1e-10);
                }
            }
            if(!predict)std::cout<<(competitive?"competitive":"simple")<<" "<<cell(0,4)<<" "<<cell(0,5)<<" "<<(competitive?cell(0,11):0.)<<" "<<cell(0,6)<<" "<<cell(0,7)<<std::endl;
        }
        assert(simple==1&&comp==2&&groups==1&&multi==1&&extended==1);
        return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="science-check"){
        Application::BasicSDocumentSnapshot doc;
        assert(Application::ProjectSerializer::Load(argv[2],doc).IsSuccess());
        int seen=0;
        for(auto& [id,rec]:doc.datasets.Records()){
            auto& d=rec.dataset;if(d.lineage.empty())continue;
            auto& origin=d.lineage.front();
            auto src=doc.datasets.Resolve({origin.sourceDatasetId});
            assert(src&&src->revision==1&&origin.transformationId.find("@1/")!=std::string::npos);
            auto cell=[&](int i,int j){return d.rows[i].cells[j].value;};
            if(origin.transformationId.starts_with("MM.Competitive.")){
                assert(d.rows.size()==7&&std::abs(cell(0,4)-12)<1e-7&&std::abs(cell(0,11)-3)<1e-7);
                seen|=1;
            }else if(origin.transformationId.starts_with("PK.Oral.")){
                assert(d.rows.size()==101&&std::abs(cell(50,1)-8/std::exp(1.))<1e-10&&d.columns[1].unit=="mg/L");
                seen|=2;
            }else if(origin.transformationId.starts_with("Ternary.Normalize.")){
                assert(d.rows.size()==4&&cell(0,5)==10&&std::abs(cell(0,2)-.2)<1e-12);
                assert(src->dataset.rows[0].stableId==d.rows[0].stableId);
                seen|=4;
            }
            std::cout<<origin.transformationId<<" n="<<d.rows.size()<<std::endl;
        }
        assert(seen==7);return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="layers-check"){
        Application::BasicSDocumentSnapshot doc;
        assert(Application::ProjectSerializer::Load(argv[2],doc).IsSuccess());
        auto rec=doc.datasets.Resolve({"geometry-1"}),summary=doc.datasets.Resolve({"region.v1.1"});
        assert(rec&&summary&&rec->revision==1&&rec->dataset.rows.size()==10000);
        Scene scene;
        for(auto& row:rec->dataset.rows){
            scene.rowIds.push_back(row.stableId);
            scene.values.push_back({row.cells[0].value,row.cells[1].value,row.cells[2].value});
        }
        auto region=RestoreRegion(*summary,doc.datasets,SampleStudy(*rec),scene);
        auto view=LayerView::decode(region.sceneState);
        assert(view.model.kind==1&&region.selection.size()==4&&view.model.count==scene.rowIds.size());
        std::cout<<std::setprecision(17);
        for(int k=0;k<3;k++)std::cout<<view.model.beta[k]<<",";
        std::cout<<view.model.sse<<"\n";
        for(size_t i=0;i<scene.rowIds.size();i++){
            auto p=scene.values[i];
            std::cout<<scene.rowIds[i]<<","<<p[0]<<","<<p[1]<<","<<p[2]<<","<<region.selection.contains(i)<<"\n";
        }
        return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="model-check"){
        Application::BasicSDocumentSnapshot doc;
        assert(Application::ProjectSerializer::Load(argv[2],doc).IsSuccess());
        assert(doc.datasets.Size()==3);
        std::cout<<std::setprecision(17);
        for(auto& key:doc.datasets.OrderedIds()){
            auto rec=doc.datasets.Resolve(key);assert(rec);
            auto def=ScientificData::ModelSpec::read(*rec);
            auto result=ScientificData::RunModel(def,doc.datasets.Capture(key));
            auto& series=result.series();
            for(size_t i=0;i<series.size();++i){
                auto& row=series.snapshot().Dataset().rows[i];
                std::cout<<key.value<<","<<row.stableId;
                for(auto& cell:row.cells)std::cout<<","<<cell.value;
                std::cout<<"\n";
            }
        }
        return 0;
    }
    test();
    if(argc==3&&std::string_view(argv[1])=="csvsort"){
        Application::BasicSDocumentSnapshot state;
        assert(Application::ProjectSerializer::Load(argv[2],state).IsSuccess());
        assert(state.datasets.Size()==1);
        const auto& record=*state.datasets.Records().begin();
        const auto& input=record.second.dataset;
        TransformationStep filter,sort;
        filter.kind=TransformationStepKind::FilterRows;filter.stableId="fixture.cluster";
        filter.filters={{"column.5",DatasetFilterComparison::Equal,DatasetCell::Text("G3")}};
        sort.kind=TransformationStepKind::SortRows;sort.stableId="fixture.order";
        sort.sortKeys={{"column.1",SortDirection::Descending,MissingSortOrder::Last}};
        const TransformationPipeline plan{"fixture.view",record.first,DatasetId{"fixture.output"},L"G3",{filter,sort}};
        auto start=Clock::now();
        const auto view=EvaluateTransformationPipeline(input,plan);
        assert(view.IsReady()&&input.rows.size()==1000000);
        size_t j=0;
        for(size_t i=input.rows.size();i>0;--i){
            const auto& row=input.rows[i-1];
            assert(row.stableId==i);
            if(row.cells[4].textValue!="G3")continue;
            assert(j<view.dataset.rows.size());
            const auto& projected=view.dataset.rows[j++];
            assert(projected.stableId==i&&projected.cells[0].IntegerValue()==18014398509481985LL+3LL*(i-1));
        }
        assert(j>0&&view.dataset.rows.size()==j);
        std::cout<<"filter_sort_verified,"<<j<<","<<ms(start)<<std::endl;
        return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="csvcheck"){
        Application::BasicSDocumentSnapshot state;
        assert(Application::ProjectSerializer::Load(argv[2],state).IsSuccess());
        assert(state.datasets.Size()==1);
        checkImport(state.datasets.Records().begin()->second.dataset);
        return 0;
    }
    if(argc==4&&std::string_view(argv[1])=="io"){
        Application::BasicSDocumentSnapshot snapshot;
        using Codec=Application::ProjectSerializer;
        assert(Codec::Load(argv[2],snapshot).IsSuccess());
        std::cout<<"round,save_ms,open_ms,private,handles\n";
        for(int i=0;i<=30;i++){
            auto file=std::string(argv[3])+std::to_string(i)+".bspj";
            assert(!std::filesystem::exists(file));
            auto t=Clock::now();
            assert(Codec::Save(snapshot,file).IsSuccess());
            double save=ms(t);t=Clock::now();
            Application::BasicSDocumentSnapshot loaded;
            assert(Codec::Load(file,loaded).IsSuccess());
            double open=ms(t);
            assert(loaded.datasetBindings.scientific==snapshot.datasetBindings.scientific);
            PROCESS_MEMORY_COUNTERS_EX pm{};DWORD handles{};
            GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm));
            GetProcessHandleCount(GetCurrentProcess(),&handles);
            std::cout<<i<<","<<save<<","<<open<<","<<pm.PrivateUsage<<","<<handles<<"\n";
        }
        return 0;
    }
    if(argc==1||std::string_view(argv[1])=="fixture"){
        research();analytical();analysisScene(argc==3?argv[2]:nullptr);return 0;
    }
    HWND win=CreateWindowW(L"STATIC",L"Basic_S I.1 benchmark",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        30,30,940,700,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    if(!win)return 2;
    if(argc==3&&std::string_view(argv[1])=="csvgroups"){
        Application::BasicSDocumentSnapshot state;
        assert(Application::ProjectSerializer::Load(argv[2],state).IsSuccess());
        assert(state.datasets.Size()==1);
        auto source=*state.datasets.Capture(state.datasets.Records().begin()->first);
        const auto& d=source.Dataset();
        auto start=Clock::now();
        Statistics::Specification spec{"csv.pc","pca.cov",source.Id(),source.Revision(),12,
            Statistics::Descriptive{{"column.2","column.3","column.4"}},Statistics::Missing::Exclude};
        auto result=Statistics::Run(spec,source);
        assert(result.Ok());
        auto elapsed=ms(start);
        auto pc=Scores(result,source,{});
        auto scene=Scatter(d,{"column.2","column.3","column.4"});
        assert(pc.rowIds==scene.rowIds&&d.rows.size()==1000000&&scene.rowIds.size()==998036);
        std::cout<<"pc,"<<elapsed<<","<<pc.rowIds.size();
        for(int k=0;k<3;++k)std::cout<<","<<result.table.rows[k].cells[3].value;
        std::cout<<std::endl;
        // Known fixture labels only. Do not run Lloyd above its 500k guard
        // or persist these labels as fitted memberships.
        scene.grouped=true;
        for(size_t i=0;i<scene.rowIds.size();++i){
            auto& label=d.rows[scene.rowIds[i]-1].cells[4].textValue;
            assert(label=="G1"||label=="G2"||label=="G3");
            auto group=label[1]-'0';
            ++scene.groups[group];
            scene.vertices[i].kind=float(palette[group]);
        }
        ProtectGroups(scene);
        for(bool warp:{false,true}){
            auto renderer=CreateRenderer(win,warp,true);
            Camera c;
            renderer->Draw(scene,1,c,900,640,true);
            auto count=DisplayCount(scene,warp);
            auto m=Transform(c,900.f/640);
            auto v=scene.vertices.at(DisplayRow(scene,count/2,count));
            auto dot=[&](int k){return v.x*m[k]+v.y*m[k+4]+v.z*m[k+8]+m[k+12];};
            auto hit=Pick(scene,c,900,640,450*(1+dot(0)/dot(3)),320*(1-dot(1)/dot(3)),warp);
            assert(hit!=SIZE_MAX);
            auto id=scene.rowIds.at(hit);
            auto key=d.rows[id-1].cells[0].IntegerValue();
            assert(key==18014398509481985LL+3LL*(id-1));
            std::cout<<"groups,"<<warp<<","<<count<<","<<scene.groups[1]<<","<<scene.groups[2]
                <<","<<scene.groups[3]<<","<<id<<","<<*key<<std::endl;
        }
        DestroyWindow(win);return 0;
    }
    const bool drain=std::string_view(argv[1])=="dialogs-drain";
    const bool isolate=std::string_view(argv[1])=="dialogs-isolate";
    if(drain||isolate||std::string_view(argv[1])=="dialogs"){
        struct alignas(4) Template {DLGTEMPLATE header;WORD menu,cls,title;} dlg{};
        dlg.header.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_THICKFRAME|WS_MAXIMIZEBOX|WS_CLIPCHILDREN|DS_CENTER;
        dlg.header.cx=450;dlg.header.cy=320;
        auto scene=Surface();
        for(int mode=0;mode<=(isolate?14:2);mode++)for(int j=0;j<25;j++){
            auto proc=[](HWND h,UINT msg,WPARAM,LPARAM arg)->INT_PTR{
                if(msg==WM_INITDIALOG){
                    auto canvas=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE,0,0,600,400,h,nullptr,GetModuleHandle(nullptr),nullptr);
                    ShowWindow(h,SW_SHOW);
                    if(arg && arg!=10){
                        auto renderer=CreateRenderer(canvas,arg%2==0,false,true);
                        auto input=Surface();
                        if(arg!=11&&arg!=12)renderer->Draw(input,1,Camera{},600,400,true);
                        if(arg==3||arg==4)renderer->Draw(input,1,Camera{},600,400,true);
                        if(arg==5||arg==6)renderer->Draw(input,1,Camera{},580,380,true);
                        if(arg==7||arg==8)ShowWindow(h,SW_HIDE);
                        if(arg==13||arg==14){renderer.reset();DestroyWindow(canvas);}
                    }
                    PostMessageW(h,WM_CLOSE,0,0);return TRUE;
                }
                if(msg==WM_CLOSE){EndDialog(h,1);return TRUE;}
                return FALSE;
            };
            if(DialogBoxIndirectParamW(GetModuleHandle(nullptr),&dlg.header,win,proc,mode)!=1)return 8;
            DWORD count{};GetProcessHandleCount(GetCurrentProcess(),&count);
            std::wcout<<mode<<L","<<j<<L","<<count<<std::endl;
            if(drain&&j==24&&mode){
                for(int second=1;second<=30;second++){
                    auto until=GetTickCount64()+1000;
                    while(GetTickCount64()<until){
                        MSG m{};
                        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                            if(m.message==WM_QUIT)return 9;
                            TranslateMessage(&m);DispatchMessageW(&m);
                        }
                        Sleep(10);
                    }
                    GetProcessHandleCount(GetCurrentProcess(),&count);
                    std::wcout<<L"idle,"<<mode<<L","<<second<<L","<<count<<std::endl;
                }
            }
        }
        ReleaseDevice();DestroyWindow(win);return 0;
    }
    bool recreate=std::string_view(argv[1])=="windows";
    if(recreate||std::string_view(argv[1])=="lifetime"){
        auto scene=Surface();
        for(bool warp:{false,true})for(int j=0;j<25;j++){
            auto target=recreate?CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE,0,0,900,640,win,nullptr,GetModuleHandle(nullptr),nullptr):win;
            if(!target)return 7;
            try{
                auto renderer=CreateRenderer(target,warp,false,recreate);
                renderer->Draw(scene,1,Camera{},900,640,true);
                renderer->Draw(scene,1,Camera{},750,560,false);
            }catch(HRESULT hr){std::wcerr<<std::hex<<hr;return 6;}
            if(recreate)DestroyWindow(target);
            DWORD count{};
            GetProcessHandleCount(GetCurrentProcess(),&count);
            std::wcout<<warp<<L","<<j<<L","<<count<<std::endl;
        }
        ReleaseDevice();
        DestroyWindow(win);return 0;
    }
    if(std::string_view(argv[1])=="series"){
        Application::BasicSDocumentSnapshot state;
        const TypedDataset* source=nullptr;
        if(argc==3){
            assert(Application::ProjectSerializer::Load(argv[2],state).IsSuccess());
            source=&state.datasets.Records().begin()->second.dataset;
        }
        try{profile(win,source);}catch(HRESULT hr){std::wcerr<<std::hex<<hr;return 5;}
        DestroyWindow(win);return 0;
    }
    MEMORYSTATUSEX mem{sizeof(mem)};GlobalMemoryStatusEx(&mem);
    std::wcout<<L"RAM bytes "<<mem.ullTotalPhys<<std::endl;
    auto process=GetCurrentProcess();
    for(bool warp:{false,true})try{
        auto start=Clock::now();
        auto renderer=CreateRenderer(win,warp);
        std::wcout<<renderer->Device()<<L" create_ms "<<ms(start)<<std::endl;
        Camera c;
        auto layers=Surface(4);
        layers.geometry=true;layers.connectivityGeneration=1;
        layers.sampleGeneration=1;layers.sampleLayer={{0,0,0,1}};
        layers.pickedSample=0;
        renderer->Draw(layers,100001,c,900,640,true);
        layers.showModel=false;
        renderer->Draw(layers,100001,c,900,640,true);
        layers.showModel=true;layers.showSamples=false;
        layers.vertices[0].kind=4;
        renderer->Draw(layers,100002,c,900,640,false);
        auto broken=Surface(2);
        broken.indices[0]=4;
        try{renderer->Draw(broken,1,c,900,640,true);assert(false);}
        catch(HRESULT hr){assert(hr==E_INVALIDARG);}
        if(std::string_view(argv[1])=="triangles"){
            for(unsigned n:{10000u,100000u,1000000u}){
                Scene s;s.geometry=true;
                unsigned w=n==10000?100:n==100000?250:1000,h=n/2/w;
                for(unsigned y=0;y<=h;++y)for(unsigned x=0;x<=w;++x){
                    float u=2.f*x/w-1,v=2.f*y/h-1;
                    s.vertices.push_back({u,v,.15f*std::sin(6*u)*std::cos(6*v),float(0x73b1c9)});
                    unsigned a=y*(w+1)+x;
                    if(x<w&&y<h)s.indices.insert(s.indices.end(),{a,a+1,a+w+1,a+1,a+w+2,a+w+1});
                }
                assert(s.indices.size()==3*n);
                for(int frame=0;frame<=32;frame++){
                    c.yaw+=.015f;
                    auto t=Clock::now();
                    renderer->Draw(s,n,c,900,640,true);
                    std::wcout<<"tri,"<<warp<<","<<n<<","<<frame<<","<<ms(t)<<std::endl;
                }
            }
            continue;
        }
        for(unsigned n:{0,1000,10000,100000,1000000}){
            Scene s;
            if(!n)s=Surface();
            else for(unsigned i=0;i<n;i++){
                float t=float(i)*.01f;
                s.vertices.push_back({std::sin(t),std::cos(t),2.f*i/n-1,1});
            }
            for(int frame=0;frame<111;frame++){
                MSG msg;
                while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
                if(!IsWindow(win))return 3;
                c.yaw+=.017f;c.zoom=1+.15f*std::sin(.1f*frame);
                c.ortho=frame>55;
                auto t=Clock::now();
                renderer->Draw(s,n,c,frame>=101?800+frame:900,640,true);
                double elapsed=ms(t);
                PROCESS_MEMORY_COUNTERS pm{sizeof(pm)};
                GetProcessMemoryInfo(process,&pm,sizeof(pm));
                DWORD handles{};GetProcessHandleCount(process,&handles);
                std::wcout<<warp<<L","<<n<<L","<<frame<<L","<<elapsed<<L","<<pm.WorkingSetSize
                          <<L","<<handles<<L","<<GetGuiResources(process,GR_GDIOBJECTS)<<L"\n";
            }
        }
    }catch(HRESULT hr){std::wcerr<<std::hex<<hr;return 4;}
    DestroyWindow(win);
}
