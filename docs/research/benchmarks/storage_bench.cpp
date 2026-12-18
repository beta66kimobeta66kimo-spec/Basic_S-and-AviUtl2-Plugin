// Independent research only. No production engine or serializer modifications.
#include "TypedDataset.h"
#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <numeric>
#include <thread>
#include <unordered_map>
#include <vector>
#include <iomanip>
#include <mutex>
#include <condition_variable>
#include <functional>
using Clock=std::chrono::steady_clock;
std::atomic<unsigned long long> allocations{},allocatedBytes{};
void* operator new(std::size_t n){if(auto p=std::malloc(n?n:1)){++allocations;allocatedBytes+=n;return p;}throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t) noexcept{::operator delete(p);}
std::uint64_t mix(std::uint64_t x){x+=0x9e3779b97f4a7c15ULL;x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
struct Row {double number{};std::uint64_t id{};std::int64_t date{};std::uint32_t text{},category{};std::uint8_t missing{};};
Row generated(std::size_t i){auto x=mix(i+20261203);return {static_cast<double>(static_cast<int>(x%20001)-10000)/16,i+1,18000+static_cast<std::int64_t>(i%3650),static_cast<std::uint32_t>(i%1024),static_cast<std::uint32_t>(i%32),static_cast<std::uint8_t>(x%20==0)};}
struct Rows {
 std::vector<Row> rows;std::vector<std::vector<double>> extra;
 explicit Rows(std::size_t n){rows.reserve(n);for(std::size_t i=0;i<n;++i)rows.push_back(generated(i));}
 std::size_t size()const{return rows.size();} Row get(std::size_t i)const{return rows[i];}
 double number(std::size_t i)const{return rows[i].number;} bool missing(std::size_t i)const{return rows[i].missing;}
 void set(std::size_t i,double v){rows[i].number=v;}void append(Row r){rows.push_back(r);}
 void column(){extra.emplace_back(size(),0);}std::size_t copyBytes()const{return size()*sizeof(Row);}
};
struct Columns {
 std::vector<double> numbers;std::vector<std::uint64_t> ids;std::vector<std::int64_t> dates;
 std::vector<std::uint32_t> texts,categories;std::vector<std::uint8_t> missingValues;std::vector<std::vector<double>> extra;
 explicit Columns(std::size_t n=0){reserve(n);for(std::size_t i=0;i<n;++i)append(generated(i));}
 void reserve(std::size_t n){numbers.reserve(n);ids.reserve(n);dates.reserve(n);texts.reserve(n);categories.reserve(n);missingValues.reserve(n);}
 std::size_t size()const{return numbers.size();}double number(std::size_t i)const{return numbers[i];}bool missing(std::size_t i)const{return missingValues[i];}
 Row get(std::size_t i)const{return {numbers[i],ids[i],dates[i],texts[i],categories[i],missingValues[i]};}
 void set(std::size_t i,double v){numbers[i]=v;}
 void append(Row r){numbers.push_back(r.number);ids.push_back(r.id);dates.push_back(r.date);texts.push_back(r.text);categories.push_back(r.category);missingValues.push_back(r.missing);}
 void column(){extra.emplace_back(size(),0);}std::size_t copyBytes()const{return size()*33;}
};
template<bool Cow>struct Chunks {
 std::size_t chunk,n{};std::vector<std::shared_ptr<Columns>> blocks;
 Chunks(std::size_t count,std::size_t k):chunk(k){for(std::size_t i=0;i<count;++i)append(generated(i));}
 Chunks(const Chunks& s):chunk(s.chunk),n(s.n){for(auto& b:s.blocks){if constexpr(Cow)blocks.push_back(b);else blocks.push_back(std::make_shared<Columns>(*b));}}
 std::size_t size()const{return n;}Row get(std::size_t i)const{return blocks[i/chunk]->get(i%chunk);}
 double number(std::size_t i)const{return blocks[i/chunk]->number(i%chunk);}bool missing(std::size_t i)const{return blocks[i/chunk]->missing(i%chunk);}
 void writable(std::size_t i){if constexpr(Cow)if(blocks[i].use_count()!=1)blocks[i]=std::make_shared<Columns>(*blocks[i]);}
 void set(std::size_t i,double v){writable(i/chunk);blocks[i/chunk]->set(i%chunk,v);}
 void append(Row r){if(n%chunk==0){auto b=std::make_shared<Columns>();b->reserve(chunk);blocks.push_back(b);}else writable(n/chunk);blocks.back()->append(r);++n;}
 void column(){for(std::size_t i=0;i<blocks.size();++i){writable(i);blocks[i]->column();}}
 std::size_t copyBytes()const{if constexpr(Cow)return blocks.size()*sizeof(std::shared_ptr<Columns>);else return n*33;}
};
struct Basic {
 DataModel::TypedDataset dataset;
 explicit Basic(std::size_t n){dataset.rows.reserve(n);dataset.columns.resize(4);for(std::size_t i=0;i<n;++i)append(generated(i));}
 std::size_t size()const{return dataset.rows.size();}double number(std::size_t i)const{return dataset.rows[i].cells[0].value;}
 bool missing(std::size_t i)const{return dataset.rows[i].cells[0].status==DataModel::DatasetCellStatus::Missing;}
 Row get(std::size_t i)const{auto& r=dataset.rows[i];return {r.cells[0].value,r.stableId,r.cells[3].temporalValue,static_cast<std::uint32_t>(std::stoul(r.cells[1].textValue)),static_cast<std::uint32_t>(std::stoul(r.cells[2].textValue)),static_cast<std::uint8_t>(missing(i))};}
 void set(std::size_t i,double v){dataset.rows[i].cells[0].value=v;}
 void append(Row r){using C=DataModel::DatasetCell;auto v=C::Finite(r.number);if(r.missing)v.status=DataModel::DatasetCellStatus::Missing;dataset.rows.push_back({r.id,{v,C::Text(std::to_string(r.text)),C::Category(std::to_string(r.category)),C::Temporal(r.date)}, {}});}
 void column(){dataset.columns.emplace_back();for(auto& r:dataset.rows)r.cells.push_back(DataModel::DatasetCell::Finite(0));}
 std::size_t copyBytes()const{return size()*(sizeof(DataModel::DatasetRow)+4*sizeof(DataModel::DatasetCell));}
};
// Bounded persistent worker pool; no nested spawning. Task indices are dynamic;
// reduction order is fixed independently of worker scheduling.
class Pool {
 std::mutex mutex;std::condition_variable start,done;std::vector<std::thread> threads;
 std::function<void(std::size_t)> work;std::atomic<std::size_t> next{};std::size_t total{},epoch{},remaining{};bool stop{};
 public:explicit Pool(unsigned workers){for(unsigned i=0;i<workers;++i)threads.emplace_back([this]{std::size_t seen=0;for(;;){std::unique_lock lock(mutex);start.wait(lock,[&]{return stop||epoch!=seen;});if(stop)return;seen=epoch;lock.unlock();for(;;){auto k=next.fetch_add(1);if(k>=total)break;work(k);}lock.lock();if(--remaining==0)done.notify_one();}});}
 ~Pool(){{std::lock_guard lock(mutex);stop=true;}start.notify_all();for(auto& t:threads)t.join();}
 template<class F>void run(std::size_t count,F f){{std::lock_guard lock(mutex);work=f;total=count;next=0;remaining=threads.size();++epoch;}start.notify_all();std::unique_lock lock(mutex);done.wait(lock,[&]{return remaining==0;});}
};
struct alignas(64) Sum {std::int64_t sum{},squares{},count{};};
template<class S>Sum reduce(const S& s,std::size_t begin,std::size_t end){Sum r;for(auto i=begin;i<end;++i)if(!s.missing(i)){auto v=static_cast<std::int64_t>(s.number(i)*16);r.sum+=v;r.squares+=v*v;++r.count;}return r;}
void check(bool okay){if(!okay)throw std::runtime_error("semantic check failed");}
volatile double sink{};
std::string layout;std::size_t count,chunkSize;unsigned workerCount=1;
std::uint64_t peakRam(){PROCESS_MEMORY_COUNTERS p{};GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p));return p.PeakWorkingSetSize;}
template<class F>void measure(const char* op,std::size_t units,F f,std::size_t copied=0){for(int rep=0;rep<6;++rep){auto a=allocations.load(),b=allocatedBytes.load();auto t=Clock::now();double result=f();auto ms=std::chrono::duration<double,std::milli>(Clock::now()-t).count();sink=result;std::cout<<layout<<','<<count<<','<<chunkSize<<','<<workerCount<<','<<op<<','<<rep<<','<<(rep?"warm":"first_call")<<','<<std::setprecision(12)<<ms<<','<<units/(ms/1000)<<','<<peakRam()<<','<<(allocations-a)<<','<<(allocatedBytes-b)<<','<<copied<<','<<result<<'\n';std::cout.flush();}}
template<class S>void run(S& s){
 Sum expected;std::uint64_t referenceHash=0;
 for(std::size_t i=0;i<count;++i){auto r=generated(i);if(!r.missing){auto v=static_cast<std::int64_t>(r.number*16);expected.sum+=v;expected.squares+=v*v;++expected.count;}referenceHash+=r.id+r.text+r.category+static_cast<std::uint64_t>(r.date);}
 auto r=reduce(s,0,count);check(r.sum==expected.sum&&r.squares==expected.squares&&r.count==expected.count);
 measure("sequential_rows",count,[&]{std::uint64_t h=0;for(std::size_t i=0;i<count;++i){auto r=s.get(i);h+=r.id+r.text+r.category+r.date;}check(h==referenceHash);return static_cast<double>(h);});
 const auto accesses=std::min<std::size_t>(count,100000);
 measure("random_numeric",accesses,[&]{double v=0;for(std::size_t i=0;i<accesses;++i)v+=s.number(mix(i+20261203)%count);return v;});
 measure("single_cell_edit_restore",1000,[&]{for(std::size_t i=0;i<1000;++i){auto j=mix(i)%count;auto v=s.number(j);s.set(j,v+1);s.set(j,v);}return s.number(0);});
 measure("column_scan_mean_variance",count,[&]{auto r=reduce(s,0,count);check(r.sum==expected.sum&&r.squares==expected.squares&&r.count==expected.count);double mean=double(r.sum)/16/r.count;return double(r.squares)/256/r.count-mean*mean;});
 measure("filter_indices",count,[&]{std::vector<std::uint64_t> ids;for(std::size_t i=0;i<count;++i)if(!s.missing(i)&&s.number(i)>0)ids.push_back(i);return double(ids.size());});
 measure("sort_numeric_index",count,[&]{std::vector<std::pair<double,std::size_t>> keys;keys.reserve(count);for(std::size_t i=0;i<count;++i)if(!s.missing(i))keys.emplace_back(s.number(i),i);std::sort(keys.begin(),keys.end());check(std::is_sorted(keys.begin(),keys.end()));return double(keys.size());});
 measure("group_by_32",count,[&]{std::array<std::int64_t,32> sums{};for(std::size_t i=0;i<count;++i)if(!s.missing(i)){auto r=s.get(i);sums[r.category]+=static_cast<std::int64_t>(r.number*16);}auto total=std::accumulate(sums.begin(),sums.end(),std::int64_t{});check(total==expected.sum);return double(total);});
 std::unordered_map<std::uint32_t,int> dimension;for(int i=0;i<32;++i)dimension[i]=i*2;
 measure("join_dimension_32",count,[&]{std::uint64_t sum=0;for(std::size_t i=0;i<count;++i)sum+=dimension.at(s.get(i).category);return double(sum);});
 measure("transform_materialize",count,[&]{std::vector<double> output(count);double sum=0;for(std::size_t i=0;i<count;++i)if(!s.missing(i)){output[i]=s.number(i)*2+1;sum+=output[i];}check(sum==double(expected.sum)/8+expected.count);return sum;},count*8);
 measure("snapshot_then_edit",count,[&]{S snapshot=s;auto old=snapshot.number(0);snapshot.set(0,old+1);check(s.number(0)==old);return double(snapshot.size());},s.copyBytes());
 // Append timing includes the pre-edit snapshot on every repeat: identical setup semantics.
 measure("snapshot_row_append_1000",1000,[&]{S copy=s;for(std::size_t i=0;i<1000;++i)copy.append(generated(count+i));check(copy.size()==count+1000);return double(copy.size());},s.copyBytes());
 measure("snapshot_column_append",count,[&]{S copy=s;copy.column();return double(copy.size());},s.copyBytes());
 // Portable field-wise binary interchange, NOT Basic_S project persistence.
 std::string filename="interchange-"+layout+".tmp";
 measure("binary_export",count,[&]{std::ofstream out(filename,std::ios::binary|std::ios::trunc);for(std::size_t i=0;i<count;++i){auto r=s.get(i);out.write(reinterpret_cast<char*>(&r.number),8);out.write(reinterpret_cast<char*>(&r.id),8);out.write(reinterpret_cast<char*>(&r.date),8);out.write(reinterpret_cast<char*>(&r.text),4);out.write(reinterpret_cast<char*>(&r.category),4);out.write(reinterpret_cast<char*>(&r.missing),1);}out.close();check(bool(out));return double(count*33);});
 measure("binary_import_validate",count,[&]{std::ifstream in(filename,std::ios::binary);std::uint64_t h=0;for(std::size_t i=0;i<count;++i){Row r;in.read(reinterpret_cast<char*>(&r.number),8);in.read(reinterpret_cast<char*>(&r.id),8);in.read(reinterpret_cast<char*>(&r.date),8);in.read(reinterpret_cast<char*>(&r.text),4);in.read(reinterpret_cast<char*>(&r.category),4);in.read(reinterpret_cast<char*>(&r.missing),1);auto e=generated(i);check(r.number==e.number&&r.id==e.id&&r.date==e.date&&r.text==e.text&&r.category==e.category&&r.missing==e.missing);h+=r.id;}check(bool(in));return double(h);});std::remove(filename.c_str());
 if(layout=="column")for(unsigned workers:{1u,2u,4u,8u,12u}){if(workers>std::thread::hardware_concurrency())continue;workerCount=workers;Pool pool(workers);std::vector<Sum> partial((count+chunkSize-1)/chunkSize);
 measure("pool_reduction",count,[&]{pool.run(partial.size(),[&](std::size_t k){partial[k]=reduce(s,k*chunkSize,std::min(count,(k+1)*chunkSize));});Sum r;for(auto p:partial){r.sum+=p.sum;r.squares+=p.squares;r.count+=p.count;}check(r.sum==expected.sum&&r.squares==expected.squares&&r.count==expected.count);return double(r.sum);});
 std::atomic<bool> cancel{true};measure("cancel_pre_requested",partial.size(),[&]{std::atomic<int> executed{};pool.run(partial.size(),[&](std::size_t){if(!cancel.load())++executed;});check(executed==0);return double(executed);});}
}
int main(int argc,char** argv){try{if(argc!=5)return 2;layout=argv[1];count=std::stoull(argv[2]);chunkSize=std::stoull(argv[3]);auto budget=std::stoull(argv[4]);MEMORYSTATUSEX m{sizeof(m)};GlobalMemoryStatusEx(&m);
 const auto bytes=layout=="basic"?sizeof(DataModel::DatasetRow)+4*sizeof(DataModel::DatasetCell):layout=="row"?sizeof(Row):33;
 const auto estimate=count*bytes*3+128ULL*1024*1024;
 if(estimate>budget||estimate+2ULL*1024*1024*1024>m.ullAvailPhys){std::cerr<<"SKIP resource estimate="<<estimate<<" available="<<m.ullAvailPhys<<" budget="<<budget<<'\n';return 3;}
 std::cerr<<"sizeof(Row)="<<sizeof(Row)<<" sizeof(DatasetCell)="<<sizeof(DataModel::DatasetCell)<<" sizeof(DatasetRow)="<<sizeof(DataModel::DatasetRow)<<'\n';
 std::cout<<"layout,rows,chunk,workers,operation,repeat,phase,ms,units_per_second,process_peak_ram_bytes,new_calls,new_requested_bytes,estimated_snapshot_payload_bytes,result\n";
 if(layout=="basic"){Basic s(count);run(s);}else if(layout=="row"){Rows s(count);run(s);}else if(layout=="column"){Columns s(count);run(s);}else if(layout=="chunk"){Chunks<false>s(count,chunkSize);run(s);}else if(layout=="hybrid"){Chunks<true>s(count,chunkSize);run(s);}else return 2;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}return 0;}
