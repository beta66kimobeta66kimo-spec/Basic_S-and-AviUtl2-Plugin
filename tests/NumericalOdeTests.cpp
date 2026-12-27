// SPDX-License-Identifier: GPL-3.0-only
#define NOMINMAX
#include "Application/Simulation.h"
#include "Standalone/ScientificResults.h"
#include <windows.h>
#include <psapi.h>
#include <iostream>
#include <iomanip>
#include "Standalone/KineticChart.h"
#include <thread>
#include "Application/ScientificFields.h"
#include "Application/ScientificExperiment.h"
#include "Application/PairAnalysis.h"
#include <chrono>

using namespace ScientificData;
using Clock=std::chrono::steady_clock;
unsigned checks=0,cases=0;
void verify(bool ok){++checks;if(!ok)throw std::logic_error("check "+std::to_string(checks));}
#include "Application/ResearchSnapshot.h"
#include "I5ScientificChecks.inl"
#include "I6CartesianChecks.inl"
int main(){
    try{checkCartesian();}catch(const std::exception& e){std::cerr<<"I.6: "<<e.what()<<std::endl;return 1;}
    try{checkI5();}catch(const std::exception& e){std::cerr<<"I.5: "<<e.what()<<std::endl;return 1;}
    {
        using namespace ScientificData::Models;
        auto reject=[&](auto fn){bool invalid=false;try{fn();}catch(const std::invalid_argument&){invalid=true;}verify(invalid);};
        std::vector<KineticPoint> data{{0,0},{1,4},{2,6},{4,8},{10,10}};
        for(double start:{.1,1.,10.}){
            auto fit=fitKinetics(data,false,start);
            verify(fit.converged&&std::abs(fit.km-2)<1e-8&&std::abs(fit.vmax-12)<1e-8&&fit.sse<1e-14);
        }
        auto noisy=data;noisy[1].rate+=.15;noisy[3].rate-=.12;
        auto estimated=fitKinetics(noisy,false);
        std::cout<<std::setprecision(17)<<"noisy "<<estimated.vmax<<" "<<estimated.km<<" "<<estimated.sse<<std::endl;
        verify(estimated.sse>0&&estimated.sse<.037&&estimated.converged);
        data.push_back({2,4,3});data.push_back({4,6,3});
        auto fit=fitKinetics(data,true);
        verify(std::abs(fit.ki-3)<1e-7&&fit.rmse<1e-8);
        std::cout<<std::setprecision(17)<<"competitive Vmax Km Ki SSE "<<fit.vmax<<" "<<fit.km<<" "<<fit.ki<<" "<<fit.sse<<"\n";
        reject([&]{fitKinetics(std::array<KineticPoint,2>{{{2,3},{2,4}}},false);});
        reject([&]{velocity(-1,2,3);});reject([&]{velocity(0,0,0);});
        verify(velocity(1e300,2,1e300)==1);
        auto t=ternary({2,3,5},TotalPolicy::Normalize);auto v=inverse(t.x,t.y);
        verify(std::abs(v[0]-.2)<1e-14&&std::abs(v[1]-.3)<1e-14&&std::abs(v[2]-.5)<1e-14);
        reject([&]{ternary({1,2,3});});reject([&]{inverse(-1,0);});
        verify(std::isnan(ternary({1,1,1},TotalPolicy::Warn).x));
        PK iv{{Route::IV,0,100},10,2,0,1},oral{{Route::Oral,0,100},10,2,.2,.8};
        verify(std::abs(iv.concentration(5)-10/std::exp(1.))<1e-12);
        verify(std::abs(oral.concentration(5)-8/std::exp(1.))<1e-12);
        oral.kaPerSecond+=1e-13;verify(std::abs(oral.concentration(5)-8/std::exp(1.))<1e-10);
        oral.litres=0;reject([&]{oral.validate();});
        using namespace DataModel;
        TypedDataset d;d.sourceId="synthetic";
        for(auto c:{"Dose_mg","V_L","CL_L_s","End_s","Step_s","ka_s","F"})d.columns.push_back({c,c});
        DatasetRow row;row.stableId=41;
        for(double x:{100.,10.,2.,10.,.1,.2,.8})row.cells.push_back(DatasetCell::Finite(x));
        d.rows.push_back(row);
        Application::DatasetRecord r{{"synthetic"},L"Synthetic Parameters",7,d,{}};
        auto e=evidence(r);verify(e.licenseReview=="Unreviewed"&&e.revision==7&&!e.warnings.empty());
        for(auto op:{Operation::IV,Operation::Oral}){
            auto o=derive(r,op,"out");verify(o.rows.size()==101&&o.lineage[0].sourceDatasetId=="synthetic");
            verify(std::abs(o.rows[50].cells[2].value-(op==Operation::IV?10.:8.)/std::exp(1.))<1e-6);
            std::cout<<"synthetic PK c5 ode5 auc peak tpeak ";
            for(int c:{1,2,4,7,8})std::cout<<o.rows[50].cells[c].value<<" ";
            std::cout<<std::endl;
        }
        auto h=r;
        for(int k=2;k<=5;k++)h.dataset.columns[k].displayName.back()='h';
        for(int k:{2,5})h.dataset.rows[0].cells[k].value*=3600;
        for(int k:{3,4})h.dataset.rows[0].cells[k].value/=3600;
        auto converted=derive(h,Operation::Oral,"from-hours");
        verify(std::abs(converted.rows.at(50).cells[1].value-8/std::exp(1.))<1e-10);
        h.dataset.rows[0].cells[6].value=0;
        auto zero=derive(h,Operation::Oral,"zero");
        for(auto& sample:zero.rows)for(int k:{1,2,4,5,6,7,8})verify(sample.cells[k].value==0);
        h.dataset.columns[2].displayName="CL_L_s";
        reject([&]{derive(h,Operation::Oral,"mixed");});
        {
            TypedDataset sample;sample.sourceId="arbitrary";
            sample.columns={{"key","sample_id",DatasetColumnRole::Value,DatasetValueType::Textual},
                {"input","substrate_mM"},{"block","inhibitor_mM",DatasetColumnRole::Value,DatasetValueType::Int64},
                {"response","velocity_umol_min"}};
            for(int i:{2,0,6})for(int j=1;j<=15;++j){
                auto key=100+sample.rows.size();
                sample.rows.push_back({key,{DatasetCell::Text("trial"),DatasetCell::Finite(j),DatasetCell::Integer(i),
                    DatasetCell::Finite(120.*j/(4*(1+i/2.)+j))}});
            }
            Application::DatasetRecord source{{"trial"},L"Trial",3,sample,{}};
            auto b=suggestEnzyme(source);
            auto mm=derive(source,Operation::MM,"fit",{},b);
            verify(mm.rows.size()==15&&mm.rows[0].stableId==115&&mm.columns[4].unit=="umol/min");
            verify(std::abs(mm.rows[0].cells[4].value-120)<1e-6);
            auto competitive=derive(source,Operation::Competitive,"full",{},b);
            verify(competitive.rows.size()==45&&std::abs(competitive.rows[0].cells[11].value-2)<1e-6);
            auto graph=KineticChart::make(competitive);
            verify(graph.count==45&&graph.groups.size()==3&&graph.source=="trial"&&graph.xUnit==L" (mM)");
            for(auto& group:graph.groups){
                verify(group.observed.size()==15&&group.fitted.size()==751&&group.fitted.front().x==0&&group.fitted.back().x==15);
                for(auto& p:group.observed){
                    auto& row=sample.rows.at(p.row-100);
                    verify(row.cells[1].value==p.x&&row.cells[2].IntegerValue()==group.level&&p.y==row.cells[3].value);
                }
                for(auto& p:group.fitted)verify(std::abs(p.y-120*p.x/(4*(1+group.level/2)+p.x))<1e-6);
            }
            verify(KineticChart::make(mm).groups.size()==1);
            auto shuffled=competitive;
            shuffled.rows[1].cells=shuffled.rows[0].cells;
            std::swap(shuffled.rows[0],shuffled.rows[10]);
            auto sorted=KineticChart::make(shuffled);
            verify(sorted.groups[1].observed.front().row==110&&sorted.groups[1].observed.size()==15);
            shuffled.rows[1].cells[2]=DatasetCell::Missing();reject([&]{KineticChart::make(shuffled);});
            Application::DatasetRecord saved{{"full"},L"Result",1,competitive,{}};
            verify(savedEnzyme(saved,source,true)->ids==b.ids);
            verify(source.dataset==sample);
            auto comparison=b;comparison.groups=true;
            auto groups=derive(source,Operation::MM,"compare",{},comparison);
            verify(groups.rows.size()==3);
            for(const auto& row:groups.rows){
                verify(row.cells[1].value==15&&std::abs(row.cells[2].value-120)<1e-6);
                verify(std::abs(row.cells[3].value-4*(1+row.cells[0].value/2))<1e-6);
            }
            auto spec=b;spec.spec="1 S:4:120 | I:2";
            auto predicted=derive(source,Operation::Competitive,"pred",{},spec);
            for(auto& row:predicted.rows)verify(std::abs(row.cells[2].value)<1e-12);
            auto multi=source;auto& data=multi.dataset;
            data.columns.push_back({"alt","alt_mM"});data.columns.push_back({"inh","other_mM"});
            for(size_t j=0;j<data.rows.size();j++){
                data.rows[j].cells.push_back(DatasetCell::Finite(6));
                data.rows[j].cells.push_back(DatasetCell::Finite(3));
            }
            spec.spec="0.5 S:4:120 alt:3:12 | I:2 inh:3\n2 S:1:10 | I:2";
            auto rates=derive(multi,Operation::Competitive,"pred",{},spec);
            verify(rates.rows[0].stableId==100&&std::abs(rates.rows[0].cells[1].value-(27/5.25+20/3.))<1e-12);
            saved.dataset=rates;verify(savedEnzyme(saved,multi,true).value().spec==spec.spec);
            for(auto invalid:{"0 S:4:120 | I:2","1 S:0:120 | I:2","1 S:1:3 S:1:4 | I:2","1 key:3:1 S:1:2 | I:2","1 S:1:2 | S:2","1 S:1:2 | I:nan"}){
                spec.spec=invalid;reject([&]{enzymeInput(multi,true,spec);});
            }
            auto other=source;other.dataset.columns[1].unit="mM";other.dataset.columns[1].displayName="anything";
            verify(enzymeInput(other,false,b).rows.size()==15);
            other.dataset.columns[1].id="replacement";
            reject([&]{enzymeInput(other,true,b);});
            ++source.revision;verify(!savedEnzyme(saved,source,true));reject([&]{enzymeInput(source,true,b);});--source.revision;
            for(std::string id:{"","key","block","deleted"}){
                auto bad=b;bad.ids[0]=id;reject([&]{enzymeInput(source,true,bad);});
            }
            for(auto cell:{DatasetCell::Missing(),DatasetCell::Finite(-1),DatasetCell::Integer(9007199254740993LL)}){
                auto bad=source;bad.dataset.rows[0].cells[2]=cell;reject([&]{enzymeInput(bad,false,b);});
            }
            source.dataset.columns[3].displayName="S";verify(suggestEnzyme(source).ids[0].empty());
        }
        TypedDataset drug;drug.columns={{"code","\xe8\x97\xa5\xe5\x93\x81\xe4\xbb\xa3\xe8\x99\x9f",DatasetColumnRole::Value,DatasetValueType::Textual}};
        drug.rows.push_back({1,{DatasetCell::Text("001")}});drug.rows.push_back({2,{DatasetCell::Text("001")}});
        drug.rows.push_back({3,{DatasetCell::Missing()}});
        auto quality=audit(drug,[]{return false;});
        verify(quality.scanned&&quality.duplicateRows==1&&quality.missing==1&&classify(drug).roles.at("code")=="code");
        auto duplicate=drug;duplicate.columns.push_back(drug.columns.front());duplicate.columns.back().id="other";
        verify(classify(duplicate).roles.at("code").empty()&&classify(duplicate).warnings.size()>=2);
        verify(!audit(drug,[]{return true;}).scanned);
        r.dataset.columns[0].unit="kg";reject([&]{derive(r,Operation::IV,"out");});
        reject([&]{scalar(DatasetCell::Missing());});reject([&]{scalar(DatasetCell::Integer(INT64_MAX));});
    }
    using namespace Numerical;
    for(bool two:{false,true}){
        double previous=1;
        for(double tol:{1e-4,1e-7,1e-10}){
            ++cases;
            Options o{0,two?100.:5.,1.3,Method::RK45};
            o.control={tol*.01,tol,1.3};
            Diagnostics diag;o.diagnostics=&diag;
            double initial[]={1,0},err=0,last=-1;
            Integrate(o,{initial,two?2u:1u},[&](double,State y,Output f){
                f[0]=two?y[1]:-2*y[0];if(two)f[1]=-y[0];
            },[&](double t,State y){
                last=t;err=std::max(err,std::abs(y[0]-(two?std::cos(t):std::exp(-2*t))));
                if(two)err=std::max(err,std::abs(y[1]+std::sin(t)));
            });
            std::cout<<std::setprecision(14)<<"dp54,"<<two<<","<<tol<<","<<err<<","<<diag.accepted<<","<<diag.rejected<<","<<diag.peakAccepted<<std::endl;
            verify(last==o.end&&diag.peakAccepted<=1&&diag.smallest<diag.largest&&diag.rejected);
            verify(err<previous&&err<tol*(two?40:2));previous=err;
        }
    }
    for(int i=0;i<6;i++){
        ++cases;
        Options o{0,2,2,Method::RK45};o.control.initial=2;
        if(i==0)o.control.rejections=0;
        if(i==1)o.control.attempts=1;
        if(i==2)o.control.minimum=2;
        if(i==3){o.start=1;o.control.initial=o.control.minimum=1e-25;}
        std::stop_source stop;
        double initial[]={1};bool failed=false;
        try{Integrate(o,initial,[&](double,State y,Output f){
            if(i==4)stop.request_stop();
            if(i!=5)f[0]=-2*y[0];
        },[](double,State){},stop.get_token());}catch(const std::exception& ex){
            failed=true;std::cout<<"dp54 guard "<<i<<" "<<ex.what()<<"\n";
        }
        verify(failed);
    }
    Config s;s.id="simulation.v1.1";s.revision=1;
    std::cout<<std::setprecision(12)<<"osc,rk4,h,final_abs,final_rel_x,max_abs,limit\n";
    for(bool osc:{false,true})for(bool rk:{false,true}){
        s.oscillator=osc;s.rk4=rk;s.rate=osc?1:2;s.end=osc?50:1;
        double prior=100;
        for(double h:{.02,.01,.005}){
            ++cases;
            s.step=h;
            auto r=Solve(s);
            Application::DatasetRecord saved{{s.id},L"Simulation",1,r.series().snapshot().Dataset(),{}};
            auto recalled=HistoryConfig(saved);verify(recalled&&recipe(*recalled)==recipe(s));
            saved.revision++;saved.displayName=L"Renamed";auto renamed=HistoryConfig(saved);
            verify(renamed&&RestoreRun(*renamed,Application::DatasetReadSnapshot(saved)).output.has_value());
            saved.dataset.rows[1].cells[1].value+=1;
            bool refused=false;
            try{RestoreRun(*renamed,Application::DatasetReadSnapshot(saved));}catch(const std::invalid_argument&){refused=true;}
            verify(refused);
            auto& ts=r.series();auto& rows=ts.snapshot().Dataset().rows;
            verify(ts.at(0)==0&&ts.at(ts.size()-1)==s.end&&rows[0].cells.size()==(osc?3:2));
            double err=0,final=0,rel=0;
            for(size_t i=0;i<ts.size();++i){
                double t=ts.at(i),ref=osc?std::cos(t):std::exp(-2*t);
                final=std::abs(ts.sample(i).value-ref);
                if(i==ts.size()-1)rel=final/std::abs(ref);
                if(osc)final=std::max(final,std::abs(rows[i].cells[2].value+std::sin(t)));
                err=std::max(err,final);
            }
            double limit=rk?(osc?.5:1.)*std::pow(h,4):(osc?35.:.5)*h;
            std::cout<<osc<<","<<rk<<","<<h<<","<<final<<","<<rel<<","<<err<<","<<limit<<std::endl;
            verify(err<limit&&err<prior*(rk?.09:.6));prior=err;
        }
    }
    auto invalid=[](Config a){++cases;auto r=Solve(a);verify(!r.output&&!r.error.empty());};
    s.end=1;s.step=.3;auto r=Solve(s);auto& t=r.series();
    ++cases;verify(t.size()==5&&Nearest(t,.96)==4&&Nearest(t,-1)==0&&Nearest(t,2)==4);
    auto cloud=Scientific3D::TimeCloud(r,"v");auto xy=t.points();
    ++cases;verify(cloud.values[3][1]==xy.points[3].y&&cloud.values[3][0]==xy.points[3].x);
    ++cases;auto bad=s;++bad.revision;
    try{RestoreRun(bad,t.snapshot());verify(false);}catch(const std::invalid_argument&){verify(true);}
    ++cases;auto changed=t.snapshot().Dataset();changed.columns[2].unit="mm";
    try{RestoreRun(s,Application::DatasetReadSnapshot({{s.id},L"Fixture",1,changed,{}}));verify(false);}
    catch(const std::invalid_argument&){verify(true);}
    ++cases;changed.rows[1].cells[1]=DataModel::DatasetCell::Missing();
    TimeSeries irregular(Application::DatasetReadSnapshot({{s.id},L"Fixture",1,changed,{}}),"t","x");
    verify(Nearest(irregular,.28)==1&&!irregular.sample(Nearest(irregular,.28)).HasFiniteValue());
    ++cases;
    verify(!LinearSample(irregular,.28)&&!LinearSample(t,-1)&&!LinearSample(t,2));
    verify(LinearSample(t,.15)==std::midpoint(t.sample(0).value,t.sample(1).value)&&!LinearSample(t,.15,true));
    s.end=0;++cases;auto one=Solve(s);verify(one.series().size()==1&&Nearest(one.series(),10)==0&&t.size()==5);
    verify(LinearSample(one.series(),0)==s.x&&!LinearSample(one.series(),.1));
    s.end=-1;invalid(s);s.end=1;
    for(double step:{0.,-1.,1e-9,double(NAN),double(INFINITY)}){s.step=step;invalid(s);}
    s.step=.1;s.rate=0;invalid(s);s.rate=1e300;invalid(s);
    ++cases;try{
        double init=1;
        Numerical::Integrate({0,1,.1},{&init,1},[](double,auto,auto){},[](double,auto){});
        verify(false);
    }catch(const std::domain_error&){verify(true);}
    std::cout<<"steps,samples,wall_ms,cpu_ms,private_bytes,peak_ws\n";
    for(int n:{1000,10000,100000,1000000}){
        ++cases;
        auto begin=Clock::now();
        auto cpu=[](){FILETIME a,b,c,d;GetProcessTimes(GetCurrentProcess(),&a,&b,&c,&d);
            auto val=[](FILETIME f){return (uint64_t(f.dwHighDateTime)<<32)|f.dwLowDateTime;};
            return (val(c)+val(d))/10000.;};
        auto start=cpu();
        s.end=n;s.rate=.001;s.step=1;
        SolverResult run;
        size_t samples=0;
        if(n<=100000){run=Solve(s);samples=run.series().size();}
        else{
            double init[]={1,0};
            Numerical::Integrate({0,double(n),1},init,[](double,auto y,auto f){f[0]=y[1];f[1]=-1e-6*y[0];},
                [&](double,auto){++samples;});
        }
        verify(samples==n+1);
        PROCESS_MEMORY_COUNTERS_EX p{};GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p),sizeof(p));
        std::cout<<n<<","<<samples<<","<<std::chrono::duration<double,std::milli>(Clock::now()-begin).count()
                 <<","<<cpu()-start<<","<<p.PrivateUsage<<","<<p.PeakWorkingSetSize<<std::endl;
    }
    invalid(s);s.end=100000;
    std::stop_source source;std::atomic<unsigned> progress{};SolverResult stopped;
    std::jthread worker([&]{stopped=Solve(s,source.get_token(),&progress);});
    auto deadline=Clock::now()+std::chrono::seconds(10);
    while(progress.load()<2&&Clock::now()<deadline)std::this_thread::yield();
    auto t0=Clock::now();source.request_stop();worker.join();
    ++cases;verify(stopped.status==SolverResult::Status::Cancelled&&!stopped.output);
    std::cout<<"cancel_ms,"<<std::chrono::duration<double,std::milli>(Clock::now()-t0).count()<<"\ncases,"<<cases<<",checks,"<<checks<<"\n";
}
