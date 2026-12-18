// Compile against the corresponding checkout's BasicSCore.lib, never mix H1 ABIs.
#include "StatisticalEngine.h"
#include <windows.h>
#include <psapi.h>
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace DataModel;
using namespace Statistics;
using namespace Application;
using Clock=std::chrono::steady_clock;
static void check(bool ok){if(!ok)throw std::runtime_error("inconsistent result");}
int main(int argc,char** argv){
    if(argc!=4)return 2;
    const int n=std::stoi(argv[1]),p=std::stoi(argv[2]),runs=std::stoi(argv[3]);
    if(n<2||n>100000||p<1||p>32||runs<1||runs>50)return 2;
    std::cout<<"rows,variables,trial,stage,ms,private_bytes,working_bytes,peak_bytes,gdi,user,handles,cpu_ms\n";
    for(int r=0;r<runs;++r){
        auto start=Clock::now();
        auto mark=[&](const char* stage){
            auto now=Clock::now();auto h=GetCurrentProcess();
            PROCESS_MEMORY_COUNTERS_EX mem{};DWORD handles=0;
            FILETIME created,exit,k,u;
            check(GetProcessMemoryInfo(h,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),sizeof(mem))
                &&GetProcessHandleCount(h,&handles)&&GetProcessTimes(h,&created,&exit,&k,&u));
            auto units=[](FILETIME t){return (uint64_t(t.dwHighDateTime)<<32)+t.dwLowDateTime;};
            std::cout<<n<<','<<p<<','<<r<<','<<stage<<','<<std::chrono::duration<double,std::milli>(now-start).count()
                <<','<<mem.PrivateUsage<<','<<mem.WorkingSetSize<<','<<mem.PeakWorkingSetSize<<','
                <<GetGuiResources(h,0)<<','<<GetGuiResources(h,1)<<','<<handles<<','<<(units(k)+units(u))/10000.0<<'\n';
            start=Clock::now();
        };
        mark("base");
        {
            TypedDataset d;d.sourceId="study";
            Descriptive args;
            for(int j=0;j<p;++j){
                auto id="V"+std::to_string(j);
                d.columns.push_back({id,id,DatasetColumnRole::Value,DatasetValueType::Numeric});
                args.measures.push_back(id);
            }
            uint32_t seed=17;
            for(int i=0;i<n;++i){
                DatasetRow row;row.stableId=1+i;row.cells.reserve(p);
                for(int j=0;j<p;++j){
                    seed=1664525u*seed+1013904223u;
                    row.cells.push_back(DatasetCell::Finite(seed));
                }
                d.rows.push_back(std::move(row));
            }
            DatasetRegistry registry;
            DataModel::DatasetId id{"study"};
            check(registry.Create({id,L"Study",1,std::move(d),{}}).Succeeded());
            mark("construct");
            Specification spec{"proof","describe",id,1,1,args,Missing::Fail};
            auto result=Run(spec,*registry.Capture(id));
            check(result.Ok()&&result.table.rows.size()==size_t(p));mark("compute");
            check(Publish(registry,result,1).Succeeded());mark("publish");
            auto history=registry;mark("snapshot");
            auto current=history;mark("refresh");
            auto saved=Restore(*current.Resolve({"proof"}));mark("restore");
            check(saved.Ok()&&saved.table==result.table);
            for(int j=1;j<=p;++j){
                auto key="ordered."+std::to_string(j);
                auto& orig=std::get<Matrix>(result.outputs.at(key)).values;
                check(orig.size()==size_t(n)*3&&orig==std::get<Matrix>(saved.outputs.at(key)).values);
            }
            mark("verify");
        }
        mark("released");
    }
}
