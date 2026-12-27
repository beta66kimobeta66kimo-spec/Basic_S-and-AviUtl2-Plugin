// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "CartesianSolver.h"
#include <charconv>
#include <atomic>
#include <condition_variable>
#include <mutex>

namespace Numerical::Cartesian {
// A gate between complete steps. Both wave levels remain in the solver.
class RunControl {
    std::mutex lock;
    std::condition_variable_any resumed;
    std::atomic<bool> paused{false};
public:
    std::atomic<unsigned> percent{0};
    bool isPaused() const{return paused.load();}
    bool toggle(){
        std::lock_guard guard(lock);
        paused=!paused.load();
        if(!paused)resumed.notify_all();
        return paused.load();
    }
    void tick(unsigned step,unsigned count,std::stop_token token){
        cancel(token);
        percent.store(unsigned(100ULL*step/count));
        std::unique_lock guard(lock);
        if(paused)resumed.wait(guard,token,[&]{return !paused;});
        cancel(token);
    }
};

// Immutable output samples, never accepted as a solver restart state.
struct FieldHistory {
    unsigned last,stride,cells;
    double dt;
    double maxResidual=0;
    unsigned iterations=0;
    std::vector<Field> interior;
    FieldHistory(unsigned n,unsigned steps,unsigned interval,double delta)
        :last(steps),stride(interval),cells(n),dt(delta){
        require(n&&steps&&interval&&interval<=steps&&delta>0&&checked(delta*steps)>0,"Invalid output times");
        auto count=(steps-1)/interval;
        require(count<=56&&n<=600000/(6+count),"Too many saved cells. Increase save stride");
        interior.reserve(count);
    }
    void observe(unsigned step,const Field& values,unsigned it,double residual){
        require(values.size()==cells&&step<=last,"Invalid snapshot");
        iterations+=it;
        maxResidual=(std::max)(maxResidual,checked(residual));
        if(step&&step!=last&&step%stride==0){
            require(step/stride==interior.size()+1,"Frame sequence");
            interior.push_back(values);
        }
    }
    std::string key(size_t index,bool fixed)const{
        const unsigned step=unsigned(index+1)*stride;
        return std::string(fixed?"fixed.":"auto.")+std::to_string(step)+"."+std::to_string(last);
    }
};
struct SampleTime {size_t column=2;double fraction=1;bool fixed=false;};
// Select the last saved time at or before the requested time, including
// a shorter final interval. No interpolation or solver evaluation.
template<class Columns> SampleTime selectTime(const Columns& columns,double fraction){
    require(columns.size()>=7&&columns.size()<=62&&checked(fraction)>=0&&fraction<=1,"Invalid timeline");
    bool fixed=columns[6].id.starts_with("fixed.");
    SampleTime result{3,0,fixed};
    unsigned last=0,stride=0;
    for(size_t j=6;j<columns.size();++j){
        const auto& id=columns[j].id;
        require(id.starts_with(fixed?"fixed.":"auto."),"Mixed scales");
        auto end=id.data()+id.size();
        unsigned step=0,n=0;
        auto a=std::from_chars(id.data()+(fixed?6:5),end,step);
        require(a.ec==std::errc{}&&a.ptr!=end&&*a.ptr=='.',"Bad step ID");
        auto b=std::from_chars(a.ptr+1,end,n);
        if(j==6){last=n;stride=step;}
        require(b.ec==std::errc{}&&b.ptr==end&&last==n&&step>0&&step<n&&
            step==stride*(j-5),"Invalid frame index");
        if(double(step)/n<=fraction)result={j,double(step)/n,fixed};
    }
    require((last-1)/stride==columns.size()-6,"Incomplete series");
    return fraction==1?SampleTime{2,1,fixed}:result;
}
}
