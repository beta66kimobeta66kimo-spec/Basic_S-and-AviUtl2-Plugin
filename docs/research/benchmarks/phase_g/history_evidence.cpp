#include "Application/EditorApplicationServices.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>

namespace {
void Require(bool value){if(!value)throw std::runtime_error("History benchmark correctness failed");}
template<class F> double Time(F&& action) {
    const auto begin=std::chrono::steady_clock::now();action();
    return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
}
}
int main() {
    try {
        MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);
        if(memory.ullAvailPhys<1024ULL*1024*1024)throw std::runtime_error("Less than 1 GiB available: skipped");
        constexpr std::size_t rows=100000;
        DataModel::TypedDataset data;
        data.columns={{"value","Value",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Int64}};
        for(std::size_t i=0;i<rows;++i)data.rows.push_back({i+1,{DataModel::DatasetCell::Integer(std::int64_t(i))}});
        Application::DatasetId id{"history.benchmark"};
        Application::DatasetRegistry registry;
        Require(registry.Create({id,L"History benchmark",1,std::move(data),{}}).Succeeded());
        Application::EditorStateSession session;
        Require(session.CommitDatasetRegistry(registry,{}).Applied());
        registry={};
        std::cout<<"sample,rows,draft_apply_ms,history_commit_ms,undo_ms,redo_ms,working_set_bytes,process_peak_bytes\n";
        for(int sample=0;sample<9;++sample) {
            Application::DatasetRegistry candidate;
            const auto value=9007199254740993LL+sample;
            const auto apply=Time([&]{
                candidate=session.Datasets();
                Application::DatasetTableDraft draft(*candidate.Resolve(id));
                Require(draft.SetCell(255,0,std::to_string(value)).Succeeded());
                Require(draft.SetCell(256,0,std::to_string(value)).Succeeded());
                Require(draft.Apply(candidate).Succeeded());
            });
            const auto commit=Time([&]{Require(session.CommitDatasetRegistry(candidate,{}).Applied());});
            const auto undo=Time([&]{Require(session.Undo());});
            const auto redo=Time([&]{Require(session.Redo());});
            const auto* current=session.Datasets().Resolve(id);
            Require(current && current->dataset.rows[255].cells[0].IntegerValue()==value &&
                current->dataset.rows[256].cells[0].IntegerValue()==value &&
                current->dataset.rows[99999].cells[0].IntegerValue()==99999);
            PROCESS_MEMORY_COUNTERS counters{sizeof(counters)};
            Require(GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters))!=FALSE);
            std::cout<<sample<<','<<rows<<','<<apply<<','<<commit<<','<<undo<<','<<redo<<','
                <<counters.WorkingSetSize<<','<<counters.PeakWorkingSetSize<<'\n';
        }
    } catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
