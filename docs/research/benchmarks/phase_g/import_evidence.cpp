#include "Application/EditorApplicationServices.h"
#include "DataImportModel.h"
#include <fstream>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <atomic>
#include <cstdlib>
#include <new>
#include <charconv>
#include "DatasetInspection.h"
#include "Application/ProjectSerializer.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
namespace { std::atomic<std::uint64_t> allocations=0,allocatedBytes=0; }
void* operator new(std::size_t n){if(auto* p=std::malloc(n?n:1)){++allocations;allocatedBytes+=n;return p;}throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
namespace {
template<class F> double Time(F&& f){auto begin=std::chrono::steady_clock::now();f();return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();}
void Require(bool v){if(!v)throw std::runtime_error("Import benchmark validation failed");}
}
int main(int argc,char** argv){try{
    if(argc!=2 && argc!=3)throw std::runtime_error("Usage: PhaseGImportBenchmark input.csv");
    MEMORYSTATUSEX memory{sizeof(memory)};GlobalMemoryStatusEx(&memory);Require(memory.ullAvailPhys>1024ULL*1024*1024);
    std::cout<<"sample,io_ms,parse_utf8_ms,inference_ms,categories_ms,cells_storage_ms,validation_ms,snapshot_ms,registry_ms,history_ms,total_ms,peak_working_set,rows,columns,cpp_new_calls,cpp_new_bytes\n";
    const int samples=argc==3?1:3;
    for(int sample=0;sample<samples;++sample){
        std::string bytes;DataImport::ParseResult parsed;DataImport::TypedImportResult imported;DataImport::ImportProfile profile;
        Application::DatasetRegistry registry;Application::EditorStateSession session;DataModel::TypedDataset snapshot;
        double io=0,parse=0,snap=0,commit=0,history=0;
        const auto callsBefore=allocations.load(),bytesBefore=allocatedBytes.load();
        const double total=Time([&]{
            io=Time([&]{std::ifstream file(argv[1],std::ios::binary);Require(bool(file));bytes.assign(std::istreambuf_iterator<char>(file),{});});
            parse=Time([&]{parsed=DataImport::ParseDelimitedText(bytes);Require(parsed.Succeeded());});
            DataImport::TypedImportOptions options;options.headerMode=DataImport::HeaderMode::FirstRowHeader;options.profile=&profile;
            imported=DataImport::BuildTypedDataset(parsed.table,options);Require(imported.Succeeded());
            snap=Time([&]{snapshot=imported.dataset;});
            commit=Time([&]{Require(registry.Create({{"import.bench"},L"Import",1,std::move(imported.dataset),{}}).Succeeded());});
            history=Time([&]{Require(session.CommitDatasetRegistry(registry,{}).Applied());});
        });
        const auto calls=allocations.load()-callsBefore,allocationBytes=allocatedBytes.load()-bytesBefore;
        Require(snapshot.rows.size()+1==parsed.table.rows.size());
        const auto& immutable=snapshot;
        for(std::size_t row=0;row<immutable.rows.size();++row)for(std::size_t col=0;col<immutable.columns.size();++col) {
            const auto& token=parsed.table.rows[row+1][col];const auto& cell=immutable.rows[row].cells[col];
            if(cell.status==DataModel::DatasetCellStatus::Missing){Require(token.empty() || token=="NA" || token=="NULL");continue;}
            if(immutable.columns[col].valueType==DataModel::DatasetValueType::Numeric){double value=0;const auto p=std::from_chars(token.data(),token.data()+token.size(),value);Require(p.ec==std::errc{} && p.ptr==token.data()+token.size() && cell.value==value);}
            else Require(DataModel::FormatDatasetCell(immutable.columns[col],cell)==token);
        }
        Require(session.Undo());Require(session.Redo());
        Require(session.Datasets().Resolve({"import.bench"})->dataset==snapshot);
        PROCESS_MEMORY_COUNTERS counters{sizeof(counters)};Require(GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters))!=FALSE);
        std::cout<<sample<<','<<io<<','<<parse<<','<<profile.inferenceMs<<','<<profile.categoryMs<<','<<profile.cellsAndStorageMs<<','<<profile.validationMs<<','<<snap<<','<<commit<<','<<history<<','<<total<<','<<counters.PeakWorkingSetSize<<','<<snapshot.rows.size()<<','<<snapshot.columns.size()<<','<<calls<<','<<allocationBytes<<std::endl;
        if(sample==0)for(const auto& column:snapshot.columns)std::cerr<<column.displayName<<':'<<int(column.valueType)<<'\n';
        if(sample==samples-1) {
            Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"import.benchmark"}};
            std::vector<std::byte> encoded;Application::BasicSDocumentSnapshot restored;
            const auto saved=Application::ProjectSerializer::Encode(Application::CaptureBasicSDocument(session,workflow),encoded);
            if(!saved.IsSuccess())throw std::runtime_error("Project Encode: "+saved.diagnostic);
            const auto loaded=Application::ProjectSerializer::Decode(encoded,restored);
            if(!loaded.IsSuccess())throw std::runtime_error("Project Decode: "+loaded.diagnostic);
            Require(restored.datasets.Resolve({"import.bench"})->dataset==snapshot);
            restored={};encoded.clear();encoded.shrink_to_fit();
            const auto scratch=std::filesystem::temp_directory_path()/
                ("BasicS-import-benchmark-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64())+".bspj");
            Require(!std::filesystem::exists(scratch));
            struct Cleanup {std::filesystem::path path;~Cleanup(){std::error_code error;std::filesystem::remove(path,error);}} cleanup{scratch};
            const auto diskSave=Application::ProjectSerializer::Save(Application::CaptureBasicSDocument(session,workflow),scratch);
            if(!diskSave.IsSuccess())throw std::runtime_error("Disk Save: "+diskSave.diagnostic);
            const auto diskOpen=Application::ProjectSerializer::Load(scratch,restored);
            if(!diskOpen.IsSuccess())throw std::runtime_error("Disk Open: "+diskOpen.diagnostic);
            Require(restored.datasets.Resolve({"import.bench"})->dataset==snapshot);
            std::cerr<<"Integrity, Undo/Redo, Encode/Decode and disk Save/Open: PASS\n";
        }
    }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
