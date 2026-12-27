// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "CartesianSolver.h"
#include <bit>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

namespace Numerical::Cartesian {
// One independent segment per completed explicit heat step. Deterministic,
// constant forcing, uniform boundary and unit domain. No display snapshots.
struct HeatCheckpoint {
    std::string source;
    uint64_t revision{};
    unsigned x{},y{},z{},step{};
    Edge boundary{};
    double rate{},dt{},decay{};
    Field initial,forcing,state;

    void validate()const{
        require(!source.empty()&&source.size()<=1024&&revision,"Missing checkpoint provenance");
        require(x>=3&&x<=100000&&y&&y!=2&&y<=100000&&z&&z!=2&&z<=100000&&
            (z==1||y>=3)&&uint64_t(x)*y*z<=250000,"Invalid checkpoint grid");
        const size_t n=size_t(x)*y*z;
        require(initial.size()==n&&forcing.size()==n&&state.size()==n&&step<=100000000/n,"Invalid heat step");
        (void)uniformFaces(boundary);
        const double scale=checked(rate*dt);
        double inv=double(x)*x+(y>1?double(y)*y:0)+(z>1?double(z)*z:0);
        require(rate>0&&dt>0&&scale>0&&decay>=0&&2*scale*inv+dt*decay<=1&&
            checked(dt*step)>=0,"Invalid heat parameters");
        for(auto field:{&initial,&forcing,&state})for(double v:*field)checked(v);
        require(step||state==initial,"Invalid step zero");
    }
    void advance(unsigned target,std::stop_token token={},Observer observe={}){
        cancel(token);validate();
        require(target>step&&target<=100000000/state.size()&&checked(dt*target)>0,"Step budget");
        Grid grid(x,y,boundary,z);
        auto next=grid.evolve(Equation::Heat,state,forcing,rate,dt,target-step,decay,token,
            Scheme::Explicit,[&](unsigned k,const Field& u,unsigned it,double residual){
                if(observe)observe(step+k,u,it,residual);
            });
        cancel(token);
        state.swap(next);step=target;
    }

    // Fixed little-endian format. Budget includes header and checksum.
    // Return the offset only after flush. A partial tail is never indexed.
    std::streampos append(std::ostream& out,size_t budget,std::stop_token token={})const{
        cancel(token);validate();
        const auto at=out.tellp();
        const size_t bytes=8*13+source.size()+24*state.size();
        require(at>=0&&uint64_t(at)<=budget&&bytes<=budget-uint64_t(at),"Heat cache budget");
        std::string data;data.reserve(bytes);
        auto put=[&](uint64_t v){for(int i=0;i<8;++i)data.push_back(char(v>>(8*i)));};
        data="HEAT-E01"; // scheme + equation + format version
        put(source.size());data+=source;put(revision);put(x);put(y);put(z);put(step);put(unsigned(boundary));
        for(double v:{rate,dt,decay,dt*step})put(std::bit_cast<uint64_t>(v));
        for(auto field:{&initial,&forcing,&state})for(size_t i=0;i<field->size();++i){
            if(!(i%4096))cancel(token);
            put(std::bit_cast<uint64_t>((*field)[i]));
        }
        put(checksum(data));
        require(bytes==data.size(),"Segment length");
        cancel(token);
        out.write(data.data(),std::streamsize(bytes)).flush();
        require(bool(out),"Heat cache write failed");
        cancel(token);return at;
    }
    static HeatCheckpoint read(std::istream& in,std::streampos at,const std::string& id,
                               uint64_t rev,unsigned expectedStep,std::stop_token token={}){
        cancel(token);
        require(at>=0&&bool(in.seekg(at)),"Invalid segment offset");
        std::string data;
        auto take=[&](size_t n){
            auto pos=data.size();data.resize(pos+n);
            require(bool(in.read(data.data()+pos,std::streamsize(n))),"Truncated heat checkpoint");
        };
        auto get=[&](){
            uint64_t value=0;
            for(int i=0;i<8;++i)value|=uint64_t(uint8_t(data[data.size()-8+i]))<<(8*i);
            return value;
        };
        auto word=[&](){take(8);return get();};
        auto integer=[&](){auto v=word();require(v<=100000000,"Invalid index");return unsigned(v);};
        take(8);require(data=="HEAT-E01","Unsupported checkpoint");
        auto len=integer();require(len&&len<=1024,"Source ID length");take(len);
        HeatCheckpoint c;
        c.source=data.substr(16,len);c.revision=word();
        require(c.source==id&&c.revision==rev,"Different dataset revision");
        c.x=integer();c.y=integer();c.z=integer();c.step=integer();c.boundary=Edge(integer());
        require(c.step==expectedStep&&c.x&&c.y&&c.z&&c.x<=100000&&c.y<=100000&&c.z<=100000&&
            uint64_t(c.x)*c.y*c.z<=250000,"Different step or invalid grid");
        const size_t n=size_t(c.x)*c.y*c.z;
        auto real=[&](){return std::bit_cast<double>(word());};
        c.rate=real();c.dt=real();c.decay=real();
        require(real()==c.dt*c.step,"Invalid time");
        auto start=data.size();
        take(24*n);auto hash=checksum(data);
        require(word()==hash,"Heat checkpoint damaged");
        for(auto f:{&c.initial,&c.forcing,&c.state}){
            f->resize(n);
            for(size_t i=0;i<n;++i){
                if(!(i%4096))cancel(token);
                uint64_t bits=0;
                for(int j=0;j<8;++j)bits|=uint64_t(uint8_t(data[start++]))<<(8*j);
                (*f)[i]=std::bit_cast<double>(bits);
            }
        }
        c.validate();return c;
    }
private:
    static uint64_t checksum(const std::string& data){
        // Accidental corruption only, not authenticity.
        uint64_t hash=14695981039346656037ULL;
        for(unsigned char c:data)hash=(hash^c)*1099511628211ULL;
        return hash;
    }
};
}
