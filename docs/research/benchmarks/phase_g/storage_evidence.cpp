#include <windows.h>
#include <psapi.h>
#include "Application/DatasetColumnSnapshot.h"
#include <chrono>
#include <iostream>
#include <iomanip>

volatile double observed;
using Clock=std::chrono::steady_clock;
void Check(bool condition){if(!condition)throw std::runtime_error("integrity failure");}
template<class F> void Measure(std::size_t n,const char* operation,F operationBody)
{
    for(int repeat=0;repeat<9;++repeat)
    {
        const auto start=Clock::now();
        observed=operationBody();
        const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        PROCESS_MEMORY_COUNTERS_EX memory{};
        GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),sizeof(memory));
        std::cout<<n<<','<<operation<<','<<repeat<<','<<(repeat?"warm":"first_call")<<','
            <<std::setprecision(12)<<ms<<','<<memory.PeakWorkingSetSize<<','<<memory.PrivateUsage<<','<<observed<<'\n';
    }
}
int main(int argc,char** argv)
{
    try
    {
        const std::size_t n=argc==2?std::stoull(argv[1]):10000;
        if(n<1 || n>1000000)return 2;
        MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);
        if(n*768ULL+2ULL*1024*1024*1024>memory.ullAvailPhys)
        {std::cerr<<"SKIPPED available-memory reserve\n";return 3;}
        DataModel::TypedDataset data;
        data.columns={{"value","Value",DataModel::DatasetColumnRole::Value,DataModel::DatasetValueType::Numeric}};
        for(std::size_t i=0;i<n;++i)data.rows.push_back({i+1,{DataModel::DatasetCell::Finite(static_cast<double>(i%1000))}});
        const Application::DatasetRecord record{{"bench.production.rows"},L"Benchmark",1,std::move(data),{}};
        const auto& rows=record.dataset.rows;
        const std::vector<DataModel::DatasetRow> legacy(rows.begin(),rows.end());
        const Application::DatasetReadSnapshot snapshot(record);
        auto column=Application::DatasetColumnSnapshot::Capture(snapshot,"value");
        Check(column.has_value());
        const auto values=*column->Values<double>();
        const auto expected=[&]{double sum=0;for(std::size_t i=0;i<n;++i)sum+=i%1000;return sum;}();
        std::cout<<"rows,operation,repeat,phase,ms,process_peak_working_set,private_bytes,result\n";
        Measure(n,"legacy_snapshot_edit_readback",[&]{auto copy=legacy;const auto j=n/2;copy[j].cells[0].value+=1;
            Check(legacy[j].cells[0].value==static_cast<double>(j%1000));return copy[j].cells[0].value;});
        Measure(n,"cow_snapshot_edit_readback",[&]{auto copy=rows;const auto j=n/2;
            auto edited=std::as_const(copy)[j];edited.cells[0].value+=1;copy.ReplaceRow(j,std::move(edited));
            Check(rows[j].cells[0].value==static_cast<double>(j%1000));
            return std::as_const(copy)[j].cells[0].value;});
        Measure(n,"cow_snapshot_only",[&]{auto copy=rows;Check(copy.SharedChunkCount()==copy.ChunkCount());return double(copy.size());});
        Measure(n,"row_chunk_batch_scan",[&]{double sum=0;for(std::size_t first=0;first<n;)
            {const auto batch=rows.ContiguousRows(first,n-first);for(const auto& row:batch)sum+=row.cells[0].value;first+=batch.size();}
            Check(sum==expected);return sum;});
        Measure(n,"contiguous_column_scan",[&]{double sum=0;for(const auto value:values)sum+=value;Check(sum==expected);return sum;});
        Measure(n,"column_projection_build",[&]{auto projection=Application::DatasetColumnSnapshot::Capture(snapshot,"value");
            Check(projection->Values<double>()->size()==n);return double(projection->Statuses().size());});
        return 0;
    }
    catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
