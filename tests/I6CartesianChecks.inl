// SPDX-License-Identifier: GPL-3.0-only
#include "Application/FieldHistory.h"
#include "Application/HeatCheckpoint.h"
#include <sstream>
#include <fstream>
#include <filesystem>
void checkCartesian(){
    using namespace Numerical::Cartesian;
    constexpr double pi=3.141592653589793;
    auto fails=[](auto op){try{op();}catch(const std::exception&){return true;}return false;};
    for(int method=0;method<4;++method){
        double previous=1;
        for(unsigned n:{8,16,32,64}){
            unsigned y=method==0||method==3?1:n;
            Grid g(n,y,Edge::FixedZero);
            Field u(g.size()),zero(g.size()),out;
            const double lambda=(y==1?1:2)*pi*pi;
            for(unsigned i=0;i<g.size();++i)u[i]=sin(pi*(i%n+.5)/n)*sin(pi*(i/n+.5)/y);
            double factor=exp(-lambda*.1);
            if(method==2){
                Field f=u;for(auto& v:f)v*=-lambda;
                auto result=g.poisson(f,100,1e-10);
                verify(result.residual<1e-7);out=result.values;factor=1;
            }else if(method==3){
                out=g.evolve(Equation::Wave,u,zero,1,.25/n,n);
                factor=cos(pi*.25);
            }else out=g.evolve(Equation::Heat,u,zero,1,.1/(n*n),n*n);
            double error=0;
            for(unsigned i=0;i<g.size();++i)error=std::max(error,std::abs(out[i]-factor*u[i]));
            std::cout<<"FDM,"<<method<<","<<n<<","<<std::setprecision(12)<<error<<std::endl;
            verify(error<previous*.31);previous=error;
        }
        verify(previous<.00025);
    }
    for(auto edge:{Edge::Insulated,Edge::Periodic}){
        Grid g(32,32,edge);
        Field a(g.size()),z=a;a[0]=1;
        auto out=g.evolve(Equation::Heat,a,z,1,.0001,100);
        verify(fabs(std::accumulate(out.begin(),out.end(),0.)-1)<1e-12);
        verify(fails([&]{g.poisson(z,100,1e-8);}));
        verify(fails([&]{g.evolve(Equation::Heat,a,z,1,.001,2);}));
        verify(fails([&]{g.evolve(Equation::Wave,a,z,1,.03,2);}));
        std::stop_source s;s.request_stop();
        verify(fails([&]{g.evolve(Equation::Heat,a,z,1,.0001,100,0,s.get_token());}));
        a[0]=NAN;verify(fails([&]{g.evolve(Equation::Heat,a,z,1,.0001,100);}));
    }
    Grid g(8,1,Edge::Insulated);
    double last=1;
    for(int n:{100,200,400}){
        auto r=g.evolve(Equation::Heat,Field(8,1),Field(8,0),.01,1./n,n,1);
        double err=std::abs(r[0]-exp(-1.));
        verify(err<.51*last);last=err;
    }
    verify(fails([]{Grid oversize(100000,100000,Edge::Periodic);}));
    verify(fails([]{Grid(8,1,Edge::FixedZero).poisson(Field(8,1),1,1e-8);}));
    for(auto method:{Scheme::BackwardEuler,Scheme::CrankNicolson}){
        double prior=1;
        for(unsigned steps:{10,20,40,80}){
            Grid grid(16,1,Edge::Insulated);
            FieldHistory frames(16,steps,3,1./steps);
            auto result=grid.evolve(Equation::Heat,Field(16,1),Field(16),1,1./steps,steps,1,{},method,
                [&](unsigned k,const Field& u,unsigned it,double r){frames.observe(k,u,it,r);});
            auto err=std::abs(result[0]-exp(-1.));
            std::cout<<"Theta,"<<int(method)<<","<<steps<<","<<std::setprecision(16)<<result[0]<<std::endl;
            verify(err<prior*(method==Scheme::BackwardEuler?.55:.27)&&frames.interior.size()==(steps-1)/3);
            prior=err;
        }
    }
    {
        Grid cube(12,12,Edge::FixedZero,12);
        Field s(cube.size());
        for(unsigned i=0;i<s.size();++i)s[i]=sin(pi*(i%12+.5)/12)*sin(pi*(i/12%12+.5)/12)*sin(pi*(i/144+.5)/12);
        for(auto method:{Scheme::Explicit,Scheme::BackwardEuler,Scheme::CrankNicolson}){
            auto u=cube.evolve(Equation::Heat,s,Field(s.size()),1,.0005,20,0,{},method);
            const unsigned i=5*144+5*12+5;
            std::cout<<"Cube,"<<int(method)<<","<<std::setprecision(16)<<u[i]<<std::endl;
            verify(std::abs(u[i]-s[i]*exp(-3*pi*pi*.01))<.004);
        }
    }
    {
        RunControl gate;
        verify(gate.toggle());
        std::stop_source stop;
        std::jthread resume([&]{while(gate.percent.load()!=25)std::this_thread::yield();gate.toggle();});
        auto out=g.evolve(Equation::Wave,Field(8,1),Field(8,.5),1,.01,4,0,stop.get_token(),Scheme::Explicit,
            [&](unsigned k,const Field&,unsigned,double){if(k==1)gate.tick(k,4,stop.get_token());});
        verify(out==g.evolve(Equation::Wave,Field(8,1),Field(8,.5),1,.01,4));
    }
    {
        // u = 2 + 3 x. Outward slope is -3 on the left and +3 on the right.
        Faces faces{};
        faces[0]={0,1,-3};faces[1]={2,1,13};
        for(int mode=0;mode<2;++mode){
            auto result=Grid(16,1,faces).poisson(Field(16),100,1e-10);
            for(unsigned i=0;i<16;++i)verify(std::abs(result.values[i]-(2+3*(i+.5)/16))<1e-10);
            faces[0]={1,0,2};faces[1]={1,0,5};
        }
        faces[0].periodic=true;
        verify(fails([&]{Grid bad(16,1,faces);}));
        auto pair=g.exchange({Field(8,1.),Field(8,0.)},{.01,.02},{2.,1.},.0001,10000);
        verify(std::abs(pair[0][0]-(1+2*exp(-3.))/3)<2e-5);
        verify(std::abs(pair[0][0]+pair[1][0]-1)<1e-12);
        verify(fails([&]{g.exchange(pair,{.01,.02},{2.,1.},1,1);}));
    }
    {
        RunControl gate;
        gate.toggle();
        std::stop_source stop;
        std::jthread request([&]{while(!gate.percent.load())std::this_thread::yield();stop.request_stop();});
        verify(fails([&]{gate.tick(1,4,stop.get_token());}));
        verify(fails([]{FieldHistory h(40000,100,1,.001);}));
        struct Key{std::string id;};
        for(auto bad:{"auto.6.10","fixed.3.10","fixed.6.9","fixed.6.10x","fixed.0.10","fixed.6.10"}){
            std::vector<Key> keys(6);
            keys.push_back({"fixed.3.10"});keys.push_back({bad});
            verify(fails([&]{selectTime(keys,.4);}));
        }
    }
    // Exercise the actual CSR budget and nonzero fixed-source balance.
    auto before=Clock::now();
    Grid large(500,500,Edge::Insulated);
    auto built=Clock::now();
    Field initial(large.size()),source(large.size(),1);
    initial[0]=1;
    auto final=large.evolve(Equation::Heat,initial,source,1,5e-7,12);
    auto done=Clock::now();
    {
        HeatCheckpoint run{"grid500",7,500,500,1,0,Edge::Insulated,1,5e-7,0,initial,source,initial};
        run.advance(5);
        std::stringstream store;
        const size_t budget=13*1024*1024;
        auto offset=run.append(store,budget);
        std::stop_source stop;
        verify(fails([&]{run.advance(12,stop.get_token(),[&](unsigned k,const Field&,unsigned,double){
            if(k==8)stop.request_stop();
        });}));
        verify(run.step==5);
        auto resumed=HeatCheckpoint::read(store,offset,"grid500",7,5);
        verify(run.state==resumed.state);
        resumed.advance(12);
        verify(resumed.state==final);
        auto end=resumed.append(store,budget);
        verify(HeatCheckpoint::read(store,end,"grid500",7,12).state==final);
        verify(fails([&]{run.append(store,budget);}));
        verify(fails([&]{HeatCheckpoint::read(store,offset,"grid500",8,5);}));
        verify(fails([&]{HeatCheckpoint::read(store,end,"grid500",7,5);}));
        verify(fails([&]{HeatCheckpoint::read(store,end,"grid500",7,12,stop.get_token());}));
        store.seekp(end-std::streamoff(1));store.put(char(store.str()[size_t(end)-1]^1));
        verify(fails([&]{HeatCheckpoint::read(store,offset,"grid500",7,5);}));
        // No filesystem output unless a dedicated acceptance directory is provided.
        if(const auto* root=_wgetenv(L"BASICS_HEAT_EVIDENCE")){
            auto path=std::filesystem::path(root)/"run.heat";
            verify(path.is_absolute()&&!std::filesystem::exists(path));
            std::ofstream disk(path,std::ios::binary);
            auto pos=run.append(disk,budget);disk.close();
            std::ifstream input(path,std::ios::binary);
            auto copy=HeatCheckpoint::read(input,pos,"grid500",7,5);
            copy.advance(12);verify(copy.state==final);
            std::cout<<"disk heat 5+7 max_abs=0 cells="<<copy.state.size()<<std::endl;
        }
        std::cout<<"heat resume 5+7 max_abs=0 cancelled at 8, budget, revision and damage rejection verified"<<std::endl;
    }
    double mass=std::accumulate(final.begin(),final.end(),0.);
    verify(std::abs(mass-2.5)<1e-9);
    PROCESS_MEMORY_COUNTERS p{};
    verify(GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p))!=0);
    std::cout<<"grid500,build_ms,"<<std::chrono::duration<double,std::milli>(built-before).count()
             <<",12_steps_ms,"<<std::chrono::duration<double,std::milli>(done-built).count()
             <<",sum,"<<mass<<",process_peak_bytes,"<<p.PeakWorkingSetSize<<std::endl;
}
