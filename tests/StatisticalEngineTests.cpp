#include "StatisticalEngine.h"
#include "DesignQR.h"
#include "MultivariateMatrix.h"
#include "Application/PcaOutput.h"
#include "HierarchicalClustering.h"
#include "CoordinateQuery.h"
#include "StatisticalRegression.h"
#include "StudentizedRange.h"
#include "MultipleComparisons.h"
#include "../src/Standalone/PreviewProjection.h"
#include "Application/DashboardPairs.h"
#include "Application/DataTaskExecutor.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataViewPresentation.h"
#include "DataImportModel.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <iostream>
#include <iomanip>
#include <filesystem>
using namespace DataModel;
using namespace Application;
using namespace Statistics;
using C=DatasetCell;

static const DataModel::DatasetId source{"test.source"};
static Input Snapshot(const TypedDataset& d)
{
    assert(d.IsValid());
    return Input({source,L"Test",1,d,{}});
}
static TypedDataset Data(std::initializer_list<std::string> names)
{
    TypedDataset d;d.sourceId=source.value;
    for(auto& name:names)d.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Numeric});
    return d;
}
static void Dump(std::string prefix,const TypedDataset& t,size_t i)
{
    for(size_t j=0;j<t.columns.size();++j){
        const auto& c=t.rows[i].cells[j];
        if(c.HasFiniteValue())std::cout<<prefix<<"."<<t.columns[j].id<<","<<std::setprecision(17)<<c.value<<"\n";
    }
}
static void Near(double a,double e){assert(std::abs(a-e)<=1e-12*std::max(1.,std::abs(e)));}
static auto Wait(std::shared_ptr<Job> job)
{
    assert(job);
    for(int i=0;i<3000 && !job->completed.load();++i)std::this_thread::sleep_for(std::chrono::milliseconds(10));
    auto result=job->completed.load();assert(result);return result;
}
#include <fstream>
static void Official(const char* path)
{
    std::ifstream input(path);
    auto d=Data({"age","width","q","l","a"});
    double age,m,q,l,dx,e;
    std::vector<double> deaths,mx;
    while(input>>age>>m>>q>>l>>dx>>e){
        assert(age==d.rows.size());
        d.rows.push_back({d.rows.size()+1,{C::Finite(age),C::Finite(1),C::Finite(q),C::Finite(l),C::Finite(.5)}});
        deaths.push_back(dx);mx.push_back(m);
    }
    assert(d.rows.size()==101);
    // Synthetic closing interval starts at 100. Never compare it or life expectancy.
    d.rows[100].cells[2]=C::Finite(1);
    std::cout<<"mode,age,field,reference,actual,abs,rel\n"<<std::setprecision(17);
    for(bool survivors:{false,true}){
        Life params{survivors?Basis::Survivors:Basis::Probability,"age","width","",survivors?"l":"q","a",100000,false,true};
        auto result=Run({"ons","life",source,1,1,params},Snapshot(d));
        assert(result.Ok());
        for(size_t i=0;i<100;++i){
            const auto& cells=result.table.rows[i].cells;
            auto compare=[&](int j,double ref){
                double value=cells[j].value,err=std::abs(value-ref);
                std::cout<<(survivors?"l":"q")<<','<<i<<','<<result.table.columns[j].id<<','<<ref<<','<<value<<','<<err<<','<<err/ref<<'\n';
            };
            compare(3,d.rows[i].cells[3].value);compare(4,deaths[i]);
            compare(5,d.rows[i].cells[2].value);compare(6,1-d.rows[i].cells[2].value);
            compare(7,deaths[i]/mx[i]);
        }
    }
}
static void RoundTrip(DatasetRegistry& freq,const Specification& counts,const Result& result)
{
        EditorStateSession history;
        assert(history.CommitDatasetRegistry(freq,{}).Applied());
        WorkflowDocumentController frequencyWorkflow{Workflow::WorkflowId{"frequency"}};
        auto file=std::filesystem::temp_directory_path()/("frequency-"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count())+".bspj");
        assert(!std::filesystem::exists(file));
        assert(ProjectSerializer::Save(CaptureBasicSDocument(history,frequencyWorkflow),file).IsSuccess());
        BasicSDocumentSnapshot opened;
        assert(ProjectSerializer::Load(file,opened).IsSuccess());
        std::filesystem::remove(file);
        auto record=opened.datasets.Resolve({counts.id});
        assert(record && opened.datasets.Resolve(source));
        if(auto saved=freq.Resolve({"scores"})){
            auto loaded=opened.datasets.Resolve({"scores"});
            assert(loaded&&loaded->dataset==saved->dataset);
        }
        if(counts.id=="large.analysis")std::cout<<"reopened_records,"<<opened.datasets.Records().size()<<std::endl;
        auto persisted=Restore(*record);
        assert(persisted.Ok() && persisted.table==result.table);
        if(counts.method=="cluster.lloyd"){
            assert(persisted.provenance.seed==counts.seed);
            assert(persisted.warnings==result.warnings);
            for(auto key:{"WCSS","TSS","BSS","converged.starts","best.start","excluded"})
                assert(std::get<double>(persisted.outputs.at(key))==std::get<double>(result.outputs.at(key)));
        }
        for(auto& [id,value]:result.outputs)if(auto matrix=std::get_if<Matrix>(&value))
            assert(matrix->values==std::get<Matrix>(persisted.outputs.at(id)).values);
}

static void Pressure(const char* path,bool association=false,bool matrix=false,bool groups=false)
{
    std::ifstream csv(path,std::ios::binary);
    std::string bytes{std::istreambuf_iterator<char>(csv),{}};
    auto parsed=DataImport::ParseDelimitedText(bytes);
    assert(parsed.Succeeded());
    auto imported=DataImport::BuildTypedDataset(parsed.table,{DataImport::HeaderMode::FirstRowHeader});
    assert(imported.Succeeded() && imported.dataset.rows.size()==100000);
    DatasetRegistry registry;assert(registry.Create({source,L"Stress",1,std::move(imported.dataset),{}}).Succeeded());
    auto input=*registry.Capture(source);
    if(groups){
        for(auto method:{"partial.r1","anova.one","anova.welch"}){
            Specification s{"bench",method,source,1,12,Descriptive{{"column.4"},"column.5"},Missing::Exclude};
            if(s.method=="partial.r1")s.parameters=Descriptive{{"column.4","column.6"},"column.7"};
            for(int i=0;i<6;++i){
                auto start=std::chrono::steady_clock::now();
                auto r=Run(s,input);
                auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                assert(r.Ok());
                std::cout<<method<<","<<i<<","<<std::setprecision(17)<<ms;
                for(auto& c:r.table.rows[0].cells){std::cout<<",";if(c.HasFiniteValue())std::cout<<c.value;}
                std::cout<<"\n";
            }
        }
        return;
    }
    if(matrix){
        for(size_t n:{1000,10000,100000}){
            auto sample=input.Dataset();sample.rows.resize(n);
            auto view=Snapshot(sample);
            for(auto method:{"pearson.v1","spearman.v1","kendall.b.v1"}){
                Specification spec{"benchmark",method,source,1,12,Descriptive{{"column.4","column.6","column.7"}},Missing::Exclude};
                spec.algorithmVersion=2;
                for(int run=0;run<=5;++run){
                    auto begin=std::chrono::steady_clock::now();
                    auto r=Run(spec,view);
                    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
                    assert(r.Ok() && r.table.rows.size()==3);
                    for(const auto& row:r.table.rows){
                        std::cout<<n<<","<<method<<","<<run<<","<<std::setprecision(17)<<ms;
                        for(const auto& c:row.cells){
                            std::cout<<",";
                            if(c.HasFiniteValue())std::cout<<c.value;
                            else if(c.HasTextValue())std::cout<<c.textValue;
                        }
                        std::cout<<"\n";
                    }
                }
            }
        }
        return;
    }
    if(association){
        for(auto id:{"pearson.v1","spearman.v1","kendall.b.v1"}){
            auto r=Run({"pair",id,source,1,1,Descriptive{{"column.4","column.6","column.7"}},Missing::Exclude},input);
            assert(r.Ok() && r.table.rows.size()==3);
            for(const auto& row:r.table.rows){
                std::cout<<id<<","<<row.cells[0].textValue<<","<<row.cells[1].textValue<<std::setprecision(17);
                for(size_t i=2;i+1<row.cells.size();++i){
                    assert(row.cells[i].HasFiniteValue());std::cout<<","<<row.cells[i].value;
                }
                std::cout<<std::endl;
            }
        }
        return;
    }
    auto& d=input.Dataset();auto plan=PlanPairs(d);
    std::cout<<"eligible,"<<plan.eligible.size()<<"\npairs,"<<plan.count<<"\n";
    assert(plan.count>=5);
    for(auto i:plan.eligible)assert(i!=0 && i!=1);
    auto& pool=SharedDataTaskExecutor();
    auto stamp=[](){return std::chrono::steady_clock::now();};
    auto ms=[&](auto t){return std::chrono::duration<double,std::milli>(stamp()-t).count();};
    std::atomic<bool> importedAgain=false;
    auto begin=stamp();
    assert(pool.Submit([&](auto){
        auto second=DataImport::BuildTypedDataset(parsed.table,{DataImport::HeaderMode::FirstRowHeader});
        assert(second.Succeeded());importedAgain=true;
    },192ull<<20));
    Specification spec{"descriptive","describe",source,1,1,Descriptive{{"column.4","column.6"}},Missing::Exclude};
    auto summary=Submit(spec,input);auto cancelled=Submit(spec,input);assert(summary && cancelled);
    std::atomic<int> projections=0;
    std::cout<<"workers,"<<pool.WorkerCount()<<"\n";
    for(auto [x,y]:plan.Page(0,5)){
        DatasetChartMapping m;m.mode=DatasetChartMappingMode::Explicit;
        m.xColumnId=d.columns[x].id;m.yColumnId=d.columns[y].id;
        assert(pool.Submit([&,m](auto){
            auto view=ResolveDatasetChartView(d,m);assert(view.IsReady());++projections;
        },32ull<<20));
    }
    auto start=stamp();cancelled->Cancel();auto result=Wait(cancelled);
    std::cout<<"cancelled,"<<result->cancelled<<"\ncancel_observed_ms,"<<ms(start)<<"\n";
    auto edited=d;edited.rows[0].cells[3]=C::Integer(25);
    assert(registry.Replace(input,std::move(edited)).Succeeded());
    auto done=Wait(summary);assert(done->Ok() && !done->Current(registry,1));
    while((!importedAgain || projections!=5 || pool.ReservedBytes()) && ms(begin)<60000)
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    assert(importedAgain && projections==5 && !pool.ReservedBytes());
    std::cout<<"complete_ms,"<<ms(begin)<<"\nprojections,"<<projections<<"\n";
    auto capacity=DashboardLayoutCapacity(DashboardLayout::ThreeAboveTwoBelow);
    for(size_t n:{6,12,24,50}){
        assert(n>capacity);
        std::cout<<"over_capacity_"<<n<<","<<capacity<<"\n";
    }
}
#include "PcaChecks.inl"
#include "ClusterChecks.inl"
#include <latch>
#include "FinalStudyChecks.inl"
int main(int argc,char** argv)
{
    if(argc==2&&std::string(argv[1])=="--pca-project"){LargePcaProject();return 0;}
    if(argc==2&&std::string(argv[1])=="--pca-time"){ComponentTiming(false);return 0;}
    if(argc==2&&std::string(argv[1])=="--pca-reference"){ComponentTiming(true);return 0;}
    if(argc==2&&std::string(argv[1])=="--pca"){CheckComponents(true);return 0;}
    if(argc==2&&std::string(argv[1])=="--cluster-large"){ClusterChecks(true);RepairFixture(true);return 0;}
    if(argc==2&&std::string(argv[1])=="--hc"){TreeChecks(true);return 0;}
    if(argc==2&&std::string(argv[1])=="--final-study"){FinalStudyChecks();return 0;}
    if(argc==2&&std::string(argv[1])=="--completion-order"){CompletionOrderChecks();return 0;}
    if(argc==1){CompletionOrderChecks();FinalStudyChecks();TreeChecks(false);CheckComponents(false);ClusterChecks(false);RepairFixture(false);}
    if(argc==1||(argc==2&&std::string(argv[1])=="--cluster")){
        auto d=Data({"x","y"});
        for(double z:{0.,0.,1.,2.,10.,11.,12.,12.})
            d.rows.push_back({d.rows.size()+1,{C::Finite(z),C::Finite(z/2)}});
        d.rows.push_back({9,{C::Missing(),C::Finite(5)}});
        Specification req{"km","cluster.lloyd",source,1,12,Descriptive{{"x","y"}},Missing::Exclude};
        if(argc==1)for(unsigned linkage=0;linkage<4;++linkage){
            auto task=req;task.method="cluster.tree";
            auto& dsc=std::get<Descriptive>(task.parameters);
            dsc.linkage=linkage;dsc.clusters.k=2;
            for(int height=0;height<2;++height){
                if(height)dsc.cutHeight=0.;
                auto tree=Run(task,Snapshot(d));
                assert(tree.Ok()&&tree.table.rows.size()==8);
                auto& sizes=std::get<std::vector<double>>(tree.outputs.at("tree.counts"));
                assert(sizes.size()==(height?6:2));
                if(!height)assert(sizes[0]==4&&sizes[1]==4);
                DatasetRegistry registry;assert(registry.Create({source,L"Tree",1,d,{}}).Succeeded());
                assert(Publish(registry,tree,12).Succeeded());RoundTrip(registry,task,tree);
            }
            dsc.cutHeight=-1.;assert(!Run(task,Snapshot(d)).Ok());
        }
        req.seed=42;
        auto& opt=std::get<Descriptive>(req.parameters).clusters;
        for(auto k:{1u,2u,3u}){
            opt.k=k;
            auto fit=Run(req,Snapshot(d));assert(fit.Ok());
            auto repeated=Run(req,Snapshot(d));assert(repeated.Ok());
            auto& labels=std::get<Matrix>(fit.outputs.at("row.hi.lo.cluster"));
            assert(labels.rows==8&&labels.values==std::get<Matrix>(repeated.outputs.at("row.hi.lo.cluster")).values);
            if(k==2){
                Near(std::get<double>(fit.outputs.at("WCSS")),6.875);
                DatasetRegistry reg;assert(reg.Create({source,L"Clusters",1,d,{}}).Succeeded());
                assert(Publish(reg,fit,12).Succeeded());RoundTrip(reg,req,fit);
            }
            if(argc==2){
                std::cout<<std::setprecision(17)<<k;
                for(auto name:{"WCSS","TSS","BSS"})std::cout<<","<<std::get<double>(fit.outputs.at(name));
                std::cout<<","<<(k==1?0:std::get<double>(fit.outputs.at("silhouette")));
                for(double x:std::get<Matrix>(fit.outputs.at("centroids")).values)std::cout<<","<<x;
                for(size_t i=0;i<8;++i)std::cout<<","<<labels.values[3*i+2];
                std::cout<<std::endl;
            }
        }
        opt.k=7;assert(!Run(req,Snapshot(d)).Ok());
        opt.k=2;opt.standardize=true;assert(Run(req,Snapshot(d)).Ok());
        opt.standardize=false;opt.limit=0;assert(!Run(req,Snapshot(d)).Ok());opt.limit=100;
        auto extreme=d;extreme.rows[0].cells[0]=C::Finite(1e210);
        assert(!Run(req,Snapshot(extreme)).Ok());
        req.seed.reset();assert(!Run(req,Snapshot(d)).Ok());
        if(argc==2)return 0;
    }
    if(argc==1){
#ifdef _MSC_VER
        _set_error_mode(_OUT_TO_STDERR);
#endif
        namespace mv=Statistics::Multivariate;
        auto d=Data({"x","y","constant"});
        for(int i=0;i<5;++i)d.rows.push_back({uint64_t(11+i),
            {C::Finite(i),i==2?C::Missing():C::Finite(2*i),C::Finite(1)}});
        try{
        auto a=mv::Prepare(d,{"y","x"},Missing::Exclude,false,[](double){});
        assert((a.ids==std::vector<uint64_t>{11,12,14,15}));
        auto m=mv::Cross(a.x,a.x,3);
        auto e=mv::Symmetric(m);
        Near(e.values[0],50./3);Near(e.values[1],0);
        }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
        auto reject=[](auto f){try{f();}catch(const std::invalid_argument&){return;}assert(false);};
        using mv::Metric;
        mv::Column x{0,0},y{3,4},z{-3,-4};
        Near(mv::Distance(x,y,Metric::Euclidean),5);Near(mv::Distance(x,y,Metric::SquaredEuclidean),25);
        Near(mv::Distance(x,y,Metric::Manhattan),7);Near(mv::Distance(x,y,Metric::Minkowski,3),std::cbrt(91.));
        Near(mv::Distance(y,z,Metric::Cosine),2);
        reject([&]{mv::Distance(x,y,Metric::Cosine);});
        reject([&]{mv::Distance(x,y,Metric::Minkowski,.5);});
        Near(mv::Distance(x,mv::Column{3e200,4e200},Metric::Euclidean),5e200);
        reject([&]{mv::Distance(x,mv::Column{3e200,4e200},Metric::SquaredEuclidean);});
        reject([]{mv::Symmetric({2,2,{1,2,2,1}});});
        reject([]{mv::Symmetric({3,3,{1,0,1,0,1,1,1,2,1}});});
        reject([&]{mv::Prepare(d,{"x","constant"},Missing::Exclude,true,[](double){});});
        reject([&]{mv::Prepare(d,{"x","y"},Missing::Fail,true,[](double){});});
    }
    if(argc==1||(argc==2&&std::string(argv[1])=="--epi2")){
        using D=PlanningDesign;
        bool dump=argc==2;
        for(auto design:{D::Mean,D::Paired,D::TwoMeans,D::Proportion,D::TwoProportions}){
            StudyPlan plan{design,.1,1,.3,.05,.8,1,.1};
            auto size=PlanStudy(plan);
            assert(size&&size->approximatePower>=.8&&size->recruitFirst>size->first);
            if(dump)std::cout<<"size."<<int(design)<<","<<size->first<<","<<size->second<<","<<size->recruitFirst<<"\n";
        }
        auto upper=PlanStudy({D::Mean,.5,1,.5,.05,.8,1,.1,1});
        auto lower=PlanStudy({D::Mean,-.5,1,.5,.05,.8,1,.1,-1});
        assert(upper&&lower&&upper->first==25&&upper->recruitFirst==28&&
               lower->first==25&&upper->approximatePower==lower->approximatePower);
        assert(!PlanStudy({D::Mean,-.5,1,.5,.05,.8,1,0,1}));
        auto unequal=PlanStudy({D::TwoMeans,.5,1,.5,.05,.8,1.3});
        assert(unequal&&unequal->first==56&&unequal->second==73);
        assert(!PlanStudy({D::Mean,0})&&!PlanStudy({D::Proportion,.8}));
        assert(!PlanStudy({D::TwoMeans,.2,1,.5,.05,.8,1,1}));
        auto study=Data({"x","event","arm","time"});
        study.columns[2].valueType=DatasetValueType::Textual;
        const int counts[2][4]={{8,2,2,8},{3,9,6,2}};
        for(int g=0;g<2;++g)for(int j=0;j<4;++j)for(int k=0;k<counts[g][j];++k)
            study.rows.push_back({study.rows.size()+1,{C::Finite(j<2),C::Finite(j%2==0),C::Text(g?"B":"A"),C::Finite(j<2?2:1)}});
        auto evaluate=[&](const TypedDataset& data,std::string id,Descriptive args){
            Specification req{"h8.test",id,source,1,12,args,Missing::Fail};
            auto fit=Run(req,Snapshot(data));assert(fit.Ok());
            DatasetRegistry reg;assert(reg.Create({source,L"Epi",1,data,{}}).Succeeded());
            assert(Publish(reg,fit,12).Succeeded());RoundTrip(reg,req,fit);
            if(dump)for(const auto& row:fit.table.rows){
                std::cout<<id<<"."<<row.cells[0].textValue;
                for(size_t j=1;j<4;++j){
                    std::cout<<",";
                    if(auto x=ExactNumericProjection(row.cells[j]))std::cout<<std::setprecision(17)<<*x;
                }
                std::cout<<"\n";
            }
            return fit;
        };
        auto val=[](const Result& r,const char* key){return std::get<double>(r.outputs.at(key));};
        auto mh=evaluate(study,"epi.mh",{{"x","arm"},"event"});
        Near(val(mh,"MH.OR"),70./58);
        Near(val(mh,"BD.Tarone.p"),.000546781135406819);
        Near(val(mh,"CMH.p"),.70800388823764582);
        Near(val(mh,"Fisher.crude.p"),.76051682092693951);
        assert(mh.warnings.front().starts_with("Heterogeneous"));
        auto cc=evaluate(study,"epi.mhcc",{{"x","arm"},"event"});
        assert(!cc.outputs.contains("MH.RR")&&!cc.outputs.contains("RR"));
        auto trial=evaluate(study,"epi.trial",{{"x"},"event"});
        Near(val(trial,"NNH"),1./(.5-8./18));
        assert(std::any_of(trial.warnings.begin(),trial.warnings.end(),
            [](const auto& s){return s.find("unbounded")!=std::string::npos;}));
        for(const auto& row:trial.table.rows)if(row.cells[0].textValue=="NNH")
            assert(!ExactNumericProjection(row.cells[2])&&!ExactNumericProjection(row.cells[3]));
        auto emptyControl=study;
        for(auto& row:emptyControl.rows)row.cells[0]=C::Finite(1);
        Specification invalidTrial{"h8.empty","epi.trial",source,1,12,Descriptive{{"x"},"event"},Missing::Fail};
        assert(!Run(invalidTrial,Snapshot(emptyControl)).Ok());
        auto af=evaluate(study,"epi.population",{{"x"},"event"});
        Near(val(af,"PAF"),1.-(8./18)/(19./40));
        Near(val(af,"AF.exposed"),1.-(8./18)/.5);
        evaluate(study,"epi.rates",{{"time","x"},"event"});
        auto high=evaluate(study,"epi.diagnostic",{{"x"},"event"});
        auto low=evaluate(study,"epi.low",{{"x"},"event"});
        Near(val(high,"AUC")+val(low,"AUC"),1);
        auto standard=Data({"cases","pt","ref","key"});
        standard.columns[3].valueType=DatasetValueType::Textual;
        standard.rows.push_back({1,{C::Finite(40),C::Finite(1000),C::Finite(.02),C::Text("A")}});
        standard.rows.push_back({2,{C::Finite(20),C::Finite(250),C::Finite(.04),C::Text("B")}});
        Descriptive stdargs{{"cases","pt","ref"},"key"};
        Near(val(evaluate(standard,"epi.direct",stdargs),"standardized.rate"),1./15);
        for(std::string id:{"epi.smr","epi.sir"})Near(val(evaluate(standard,id,stdargs),id=="epi.smr"?"SMR":"SIR"),2);
        Specification req{"std","epi.direct",source,1,12,stdargs,Missing::Exclude};
        standard.rows[1].cells[3]=C::Text("A");assert(!Run(req,Snapshot(standard)).Ok());
        standard.rows[1].cells[3]=C::Text("B");
        standard.rows[1].cells[1]=C::Missing();assert(!Run(req,Snapshot(standard)).Ok());
        for(auto& row:study.rows)row.cells[0]=row.cells[1];
        req.method="epi.diagnostic";req.parameters=Descriptive{{"x"},"event",2};
        auto perfect=Run(req,Snapshot(study));
        assert(perfect.Ok()&&val(perfect,"AUC")==1&&!perfect.outputs.contains("PPV")&&!perfect.outputs.contains("AUC.SE"));
        for(auto& row:study.rows)row.cells[0]=C::Finite(0);
        Near(val(Run(req,Snapshot(study)),"AUC"),.5);
        req.method="epi.rates";req.parameters=Descriptive{{"time","x"},"event"};
        assert(!Run(req,Snapshot(study)).Ok());
        for(auto& row:study.rows){
            row.cells[0]=C::Finite(row.stableId==1);
            row.cells[1]=C::Finite(0);
        }
        auto emptyRate=Run(req,Snapshot(study));
        assert(emptyRate.Ok()&&!emptyRate.outputs.contains("IRR")&&val(emptyRate,"rate.difference")==0);
        study.rows[0].cells[3]=C::Finite(0);
        assert(!Run(req,Snapshot(study)).Ok());
        if(dump){
            req.method="epi.diagnostic";req.parameters=Descriptive{{"x"},"event",2};
            for(auto& row:study.rows){
                row.cells[0]=C::Finite(0);row.cells[1]=C::Finite(row.stableId<=19);
            }
            for(size_t i=40;i<100000;++i)study.rows.push_back({i+1,{C::Finite(i%317),C::Finite(i%19==0),C::Text("A"),C::Finite(1)}});
            auto fit=Run(req,Snapshot(study));assert(fit.Ok()&&val(fit,"n")==100000);
            std::cout<<"large.AUC,"<<val(fit,"AUC")<<",,\n";
            return 0;
        }
    }
    if(argc==1||(argc==2&&std::string(argv[1])=="--km-large")){
        const size_t count=argc==1?1000:100000;
        auto kmData=Data({"time","event","arm"});
        kmData.columns[2].valueType=DatasetValueType::Textual;
        for(size_t i=0;i<count;++i)
            kmData.rows.push_back({i+1,{DatasetCell::Finite(i%101+1),DatasetCell::Finite(i%13==0),
                DatasetCell::Text(i%2?"B":"A")}});
        Specification request{"km.large","survival.km",source,1,12,Descriptive{{"time","arm"},"event"},Missing::Fail};
        auto km=Run(request,Snapshot(kmData));
        assert(km.Ok()&&km.table.rows.size()==202&&std::get<double>(km.outputs.at("n"))==count);
        auto risk=AtRisk(km,1);
        assert(risk.at("A")==count/2&&risk.at("B")==count/2);
        if(argc==2){
            for(auto& row:km.table.rows){
                std::cout<<row.cells[0].textValue;
                for(size_t j=1;j<9;++j){
                    std::cout<<",";
                    if(auto v=ExactNumericProjection(row.cells[j]))std::cout<<std::setprecision(17)<<*v;
                }
                std::cout<<"\n";
            }
            std::cout<<"logrank,"<<std::get<double>(km.outputs.at("logRankChi2"))<<","<<std::get<double>(km.outputs.at("logRankP"))<<"\n";
            return 0;
        }
    }
    if(argc==2 && std::string(argv[1])=="--large-model"){
        auto d=Data({"x","y","z"});
        for(int i=0;i<100000;++i)d.rows.push_back({9007199254740993ULL+i,{C::Finite(i%193),C::Finite(i%17+i%39),C::Finite(i%39)}});
        DatasetRegistry reg;assert(reg.Create({source,L"Large",1,d,{}}).Succeeded());
        Specification req{"large.ols","model.ols",source,1,12,Descriptive{{"x","z"},"y"},Missing::Fail};
        auto view=*reg.Capture(source);
        auto stopped=Submit(req,view);assert(stopped);stopped->Cancel();assert(Wait(stopped)->cancelled);
        auto start=std::chrono::steady_clock::now();
        auto r=Wait(Submit(req,view));assert(r->Ok());
        auto clock=[&](){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
        double solve=clock();
        assert(Publish(reg,*r,12).Succeeded());
        auto record=reg.Resolve({req.id});assert(record&&record->analysis.Fields().size()<10000);
        double publish=clock()-solve;
        RoundTrip(reg,req,*r);
        std::cout<<"solve_ms,publish_ms,roundtrip_ms,fields\n"<<solve<<","<<publish<<","<<clock()-solve-publish<<","<<record->analysis.Fields().size()<<"\n";
        return 0;
    }
    if(argc==2 && std::string(argv[1])=="--widths"){
        for(int n:{1000,10000,100000}){
            auto data=Data({"factor"});
            std::vector<std::string> names;
            for(int j=0;j<32;++j){
                names.push_back("v"+std::to_string(j));
                data.columns.push_back({names.back(),names.back(),DatasetColumnRole::Value,DatasetValueType::Numeric});
            }
            uint64_t state=5489;
            for(int i=0;i<n;++i){
                DatasetRow row;row.stableId=i+1;row.cells.reserve(33);
                row.cells.push_back(C::Finite(i%4==0?i%997:0));
                for(int j=0;j<32;++j){
                    state=state*6364136223846793005ULL+1;
                    row.cells.push_back(C::Finite(double((state>>32)%10007)));
                }
                data.rows.push_back(std::move(row));
            }
            auto input=Snapshot(data);
            for(int width:{3,5,10,20,32})for(auto method:{"pearson.v1","spearman.v1","kendall.b.v1","anova.one"}){
                const bool groups=std::string(method)=="anova.one";
                if(groups&&width!=3)continue;
                Descriptive params;
                params.measures.assign(names.begin(),names.begin()+(groups?1:width));
                if(groups)params.group="factor";
                Specification spec{"widths",method,source,1,12,params,Missing::Exclude};
                spec.algorithmVersion=groups?1:2;
                auto start=std::chrono::steady_clock::now();
                auto r=Run(spec,input);
                double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                assert(r.Ok()&&(groups||r.table.rows.size()==width*(width-1)/2));
                std::cout<<n<<","<<(groups?1:width)<<","<<method<<","<<ms<<","<<r.table.rows.size()<<std::endl;
            }
        }
        return 0;
    }
    if(argc==3 && std::string(argv[1])=="--groups"){Pressure(argv[2],false,false,true);return 0;}
    if(argc==3 && std::string(argv[1])=="--matrix"){Pressure(argv[2],false,true);return 0;}
    if(argc==3 && std::string(argv[1])=="--association"){Pressure(argv[2],true);return 0;}
    if(argc==3 && std::string(argv[1])=="--pressure"){Pressure(argv[2]);return 0;}
    if(argc==2&&std::string(argv[1])!="--cox"&&std::string(argv[1])!="--epi"){Official(argv[1]);return 0;}
    {
        auto pair=Data({"x","y","z"});
        int i=0;
        for(double y:{3.,2.,7.,5.}){
            ++i;pair.rows.push_back({uint64_t(i),{C::Finite(i),C::Finite(y),C::Finite(2)}});
        }
        Specification request{"pair.analysis","pearson.v1",source,1,12,Descriptive{{"x","y","z"}},Missing::Fail};
        auto r=Run(request,Snapshot(pair));
        assert(r.Ok() && r.table.rows.size()==3);
        const auto& cells=r.table.rows[0].cells;
        Near(cells[4].value,5.5/std::sqrt(73.75));
        Near(cells[5].value,1-5.5/std::sqrt(73.75));
        assert(r.table.rows[1].cells[4].status==DatasetCellStatus::Missing);
        std::cout<<"h5pair"<<std::setprecision(17);
        for(int j=2;j<=7;++j)std::cout<<","<<cells[j].value;
        std::cout<<"\n";
        DatasetRegistry reg;
        assert(reg.Create({source,L"Sample",1,pair,{}}).Succeeded());
        assert(Publish(reg,r,12).Succeeded());
        EditorStateSession session;
        assert(session.CommitDatasetRegistry(reg,{}).Applied());
        WorkflowDocumentController workflow{Workflow::WorkflowId{"association"}};
        std::vector<std::byte> bytes;
        assert(ProjectSerializer::Encode(CaptureBasicSDocument(session,workflow),bytes).IsSuccess());
        BasicSDocumentSnapshot loaded;
        assert(ProjectSerializer::Decode(bytes,loaded).IsSuccess());
        auto restored=Restore(*loaded.datasets.Resolve({request.id}));
        assert(restored.Ok() && restored.provenance.method==request.method && restored.table==r.table);
        request.method="spearman.v1";
        auto rank=Run(request,Snapshot(pair));
        assert(rank.Ok());Near(rank.table.rows[0].cells[4].value,.6);
        request.method="kendall.b.v1";
        auto tau=Run(request,Snapshot(pair));
        assert(tau.Ok());Near(tau.table.rows[0].cells[4].value,1./3.);
        auto tied=pair;
        tied.rows[1].cells[0]=C::Finite(1);
        tied.rows[1].cells[1]=C::Finite(3);
        tied.rows[3].cells[1]=C::Finite(7);
        auto same=Run(request,Snapshot(tied));
        assert(same.Ok());Near(same.table.rows[0].cells[4].value,4/std::sqrt(20.));
        pair.rows[1].cells[0]=C::Missing();
        assert(!Run(request,Snapshot(pair)).Ok());
        request.missing=Missing::Exclude;
        auto omitted=Run(request,Snapshot(pair));
        assert(omitted.Ok() && omitted.table.rows[0].cells[2].value==3);
    }
    {
        auto ranks=Data({"x","y","z"});
        for(int i=1;i<=6;++i)
            ranks.rows.push_back({uint64_t(i),{C::Finite(i),C::Finite(7-i),i==3?C::Missing():C::Finite(i)}});
        Specification test{"rank.mask","spearman.v1",source,1,12,Descriptive{{"x","y","z"}},Missing::Exclude};
        for(bool listwise:{false,true}){
            test.algorithmVersion=2;
            std::get<Descriptive>(test.parameters).listwise=listwise;
            auto out=Run(test,Snapshot(ranks));
            assert(out.Ok());
            Near(out.table.rows[0].cells[2].value,listwise?5:6);
            Near(out.table.rows[1].cells[4].value,1.);
            Near(out.table.rows[2].cells[4].value,-1.);
        }
        auto adjusted=AdjustFamily({.04,.01,.03});
        Near(adjusted[0].bonferroni,.12);Near(adjusted[1].holm,.03);
        Near(adjusted[2].holm,.06);Near(adjusted[2].bh,.04);
        auto data=Data({"x","y","z"});
        for(int i=1;i<=5;i++)data.rows.push_back({uint64_t(i),{C::Finite(i),C::Finite(i),i==5?C::Missing():C::Finite(2)}});
        Specification req{"matrix","kendall.b.v1",source,1,12,Descriptive{{"x","y","z"}},Missing::Exclude};
        req.algorithmVersion=2;
        for(auto method:{"spearman.v1","kendall.b.v1"}){
            req.method=method;
            auto& opt=std::get<Descriptive>(req.parameters);
            opt.tail=0;opt.listwise=false;
            auto result=Run(req,Snapshot(data));assert(result.Ok());
            Near(result.table.rows[0].cells[5].value,2./120);
            Near(std::get<double>(result.outputs.at("family.size")),3);
            assert(std::get<Matrix>(result.outputs.at("scatter.0")).rows==5);
            Near(result.table.rows[0].cells.back().value,6./120);
            assert(result.table.rows[1].cells.back().status==DatasetCellStatus::Missing);
            const auto& mask=std::get<Matrix>(result.outputs.at("correlation.valid")).values;
            assert(mask[0]==1&&mask[1]==1&&mask[3]==1&&mask[2]==0&&mask[8]==0);
            opt.tail=2;opt.listwise=true;
            result=Run(req,Snapshot(data));assert(result.Ok());
            Near(result.table.rows[0].cells[5].value,1./24);
            assert(std::get<Matrix>(result.outputs.at("pair.n")).values[1]==4);
            DatasetRegistry reg;assert(reg.Create({source,L"Matrix",1,data,{}}).Succeeded());
            assert(Publish(reg,result,12).Succeeded());RoundTrip(reg,req,result);
            auto restored=Restore(*reg.Resolve({req.id}));assert(restored.Ok());
            assert(std::get<Matrix>(restored.outputs.at("pair.p")).values==std::get<Matrix>(result.outputs.at("pair.p")).values);
            assert(std::get<Descriptive>(restored.provenance.parameters).listwise);
            opt.tail=1;Near(Run(req,Snapshot(data)).table.rows[0].cells[5].value,1);
        }
    }
    {
        auto data=Data({"x","y","g"});
        int i=0;
        for(int y:{1,3,2,5,8,4,7,9,12}){
            ++i;data.rows.push_back({uint64_t(i),{C::Finite(i),C::Finite(y),C::Finite(i<=2?1:i<=5?2:3)}});
        }
        data.rows.push_back({10,{C::Finite(10),C::Missing(),C::Finite(3)}});
        Specification spec{"group.result","partial.r1",source,1,12,Descriptive{{"x","y"},"g"},Missing::Exclude};
        auto part=Run(spec,Snapshot(data));assert(part.Ok());
        Dump("partial",part.table,0);
        Near(part.table.rows[0].cells[2].value,6);
        auto collinear=data;
        for(auto& row:collinear.rows)row.cells[0]=row.cells[2];
        assert(!Run(spec,Snapshot(collinear)).Ok());
        for(auto method:{"spearman.v1","kendall.b.v1"}){
            auto perm=spec;perm.method=method;perm.algorithmVersion=2;
            perm.parameters=Descriptive{{"x","y"}};
            auto a=Run(perm,Snapshot(data)),b=Run(perm,Snapshot(data));
            assert(a.Ok() && a.table==b.table && a.table.rows[0].cells[5].value>=.0005);
        }
        spec.parameters=Descriptive{{"y"},"g"};
        for(auto method:{"anova.tukey","anova.games"}){
            spec.method=method;
            auto results=Run(spec,Snapshot(data));assert(results.Ok()&&results.table.rows.size()==3);
            Near(results.table.rows[0].cells[3].value,spec.method=="anova.games"?.40891879833902045:.55079805048284847);
            for(int j=0;j<3;++j)Dump("qr."+spec.method+std::to_string(j),results.table,j);
            DatasetRegistry registry;assert(registry.Create({source,L"Post",1,data,{}}).Succeeded());
            assert(Publish(registry,results,12).Succeeded());RoundTrip(registry,spec,results);
        }
        for(auto method:{"anova.levene","anova.bf"}){
            spec.method=method;
            auto uneven=data;uneven.rows[4].cells[1]=C::Finite(14);
            auto test=Run(spec,Snapshot(uneven));assert(test.Ok());
            Dump(spec.method,test.table,0);
            assert(test.table.rows[0].cells[10].status==DatasetCellStatus::Missing);
            uneven.rows[0].cells[1]=C::Missing();
            assert(!Run(spec,Snapshot(uneven)).Ok());
        }
        for(auto method:{"anova.one","anova.welch"}){
            spec.method=method;
            auto res=Run(spec,Snapshot(data));assert(res.Ok());
            for(size_t j=0;j<res.table.rows.size();++j)Dump(spec.method+std::to_string(j),res.table,j);
            Near(res.table.rows[0].cells[2].value,9);
            auto& groups=std::get<Matrix>(res.outputs.at("groups.display"));
            Near(groups.values[2],2);Near(groups.values[5],2);Near(groups.values[8],1);
            Near(res.table.rows[0].cells[8].value,spec.method=="anova.one"?25./9:4.234277899081027);
            Near(res.table.rows[0].cells[9].value,spec.method=="anova.one"?.13998492262175694:.10704032989046845);
            auto balanced=data;
            balanced.rows.resize(6);
            for(int j=0;j<6;++j)balanced.rows[j].cells[2]=C::Finite(j/2);
            assert(Run(spec,Snapshot(balanced)).Ok());
            Near(res.table.rows[0].cells[6].value,2);
            Near(std::get<double>(res.outputs.at("excluded")),1);
            auto keys=data;
            keys.columns[2].valueType=DatasetValueType::Int64;
            for(auto& row:keys.rows)row.cells[2]=C::Integer(9007199254740991LL+int(row.cells[2].value));
            auto coded=Run(spec,Snapshot(keys));assert(coded.Ok());
            Near(coded.table.rows[0].cells[8].value,res.table.rows[0].cells[8].value);
            keys.columns[2].valueType=DatasetValueType::Textual;
            for(auto& row:keys.rows)row.cells[2]=C::Text(std::to_string(row.cells[2].IntegerValue().value()-9007199254740991LL));
            auto text=Run(spec,Snapshot(keys));assert(text.Ok());
            DatasetRegistry reg;assert(reg.Create({source,L"Levels",1,keys,{}}).Succeeded());
            assert(Publish(reg,text,12).Succeeded());RoundTrip(reg,spec,text);
            keys.columns[2].valueType=DatasetValueType::Ordinal;
            keys.columns[2].categories={{"3","C"},{"2","B"},{"1","A"},{"4","Unused"}};
            for(auto& row:keys.rows)row.cells[2]=C::Category(row.cells[2].textValue);
            auto ord=Run(spec,Snapshot(keys));assert(ord.Ok());
            Near(ord.table.rows[ord.table.rows.size()-3].cells[2].value,4);
            auto shifted=data;
            for(auto& row:shifted.rows)if(row.cells[1].HasFiniteValue())row.cells[1].value+=1e14;
            auto stable=Run(spec,Snapshot(shifted));assert(stable.Ok());
            Near(stable.table.rows[0].cells[8].value,res.table.rows[0].cells[8].value);
            shifted.rows[0].cells[1]=C::Missing();
            assert(Run(spec,Snapshot(shifted)).Ok()==(spec.method=="anova.one"));
            for(auto& row:shifted.rows)row.cells[1]=C::Finite(3);
            assert(!Run(spec,Snapshot(shifted)).Ok());
        }
    }
    {
        auto grid=Data({"y","a","b"});
        int j=0;
        for(double v:{2,4,3,7,8,10,1,5,6,8,13,17}){
            grid.rows.push_back({uint64_t(j+1),{C::Finite(v),C::Finite(j/6),C::Finite((j/2)%3)}});
            ++j;
        }
        Specification s{"factorial","anova.two",source,1,12,Descriptive{{"y","b"},"a"},Missing::Exclude};
        auto res=Run(s,Snapshot(grid));assert(res.Ok());
        for(int i=0;i<5;++i)Dump("two"+std::to_string(i),res.table,i);
        Near(res.table.rows[3].cells[4].value,30);
        grid.rows[0].cells[0]=C::Missing();
        assert(!Run(s,Snapshot(grid)).Ok());
        grid.rows[1].cells[0]=C::Missing();
        assert(!Run(s,Snapshot(grid)).Ok());
    }
    {
        auto ranks=Data({"block","a","b","c","d","e","f","g","level"});
        for(int i=0;i<18;++i){
            DatasetRow row;row.stableId=i+1;row.cells.push_back(C::Finite(i));
            for(int j=0;j<7;++j)row.cells.push_back(C::Finite((i*3+j*5+i*j)%9+j/2));
            row.cells.push_back(C::Finite(i%3));ranks.rows.push_back(row);
        }
        Specification spec{"ranks","rank.kw",source,1,12,Descriptive{{"a"},"level"},Missing::Exclude};
        auto kw=Run(spec,Snapshot(ranks));assert(kw.Ok());
        Dump("kw",kw.table,0);Near(kw.table.rows[0].cells[3].value,17);
        spec.method="rank.friedman";
        spec.parameters=Descriptive{{"a","b","c","d","e","f","g"},"block"};
        auto fried=Run(spec,Snapshot(ranks));assert(fried.Ok());
        Dump("fried",fried.table,0);
        Near(fried.table.rows[0].cells[3].value,16.710743801652892);
        Near(fried.table.rows[0].cells[4].value,.010407205630866096);
        ranks.rows[0].cells[2]=C::Missing();
        Near(Run(spec,Snapshot(ranks)).table.rows[0].cells[0].value,17);
        ranks.rows[1].cells[0]=C::Finite(0);
        assert(!Run(spec,Snapshot(ranks)).Ok());
        ranks.rows[1].cells[0]=C::Finite(1);ranks.rows.resize(9);
        auto small=Run(spec,Snapshot(ranks));assert(small.Ok());
        assert(small.table.rows[0].cells[4].status==DatasetCellStatus::Missing);
    }
    {
        Design::PivotQR qr({{1,1,1,1},{1,2,3,4}},[]{});
        auto co=qr.coefficients({5,8,11,14});
        Near(co[0],2);Near(co[1],3);
        auto sample=Data({"x","y","a","b","z","w"});
        for(int i=0;i<23;++i){
            sample.rows.push_back({uint64_t(i+1),{C::Finite(i%7),C::Finite(i*i%17+i%3),
                C::Finite(i%2),C::Finite(i%3),C::Finite(i%5),i==22?C::Missing():C::Finite(i)}});
        }
        Specification req{"qr.fixture","partial.multi",source,1,12,Descriptive{{"y","z","w"},"x"},Missing::Exclude};
        auto res=Run(req,Snapshot(sample));assert(res.Ok());
        Near(res.table.rows[0].cells[3].value,-.045095679950772245);
        Dump("qr.part",res.table,0);Near(res.table.rows[0].cells[2].value,18);
        auto save=[&](const Result& result){
            DatasetRegistry registry;assert(registry.Create({source,L"Fixture",1,sample,{}}).Succeeded());
            assert(Publish(registry,result,12).Succeeded());RoundTrip(registry,req,result);
        };
        save(res);
        req.missing=Missing::Fail;assert(!Run(req,Snapshot(sample)).Ok());req.missing=Missing::Exclude;
        auto bad=sample;
        for(auto& row:bad.rows)row.cells[4]=row.cells[5];
        assert(!Run(req,Snapshot(bad)).Ok());
        for(auto& row:bad.rows)row.cells[4]=C::Finite(1);
        assert(!Run(req,Snapshot(bad)).Ok());
        auto scaled=sample;
        for(auto& row:scaled.rows){row.cells[0].value*=1e250;row.cells[1].value*=1e-250;}
        auto other=Run(req,Snapshot(scaled));assert(other.Ok());
        Near(other.table.rows[0].cells[3].value,res.table.rows[0].cells[3].value);
        req.method="model.ols";
        for(int width:{1,2}){
            Descriptive args{{"x"},"y"};
            if(width==2)args.measures.push_back("w");
            req.parameters=args;
            auto ols=Run(req,Snapshot(sample));assert(ols.Ok());save(ols);
            if(width==1)Near(ols.table.rows[1].cells[1].value,-.097914777878513257);
            auto prefix="ols"+std::to_string(width);
            for(size_t j=0;j<ols.table.rows.size();++j)Dump(prefix+"."+std::to_string(j),ols.table,j);
            for(auto& [id,v]:ols.outputs){
                if(auto number=std::get_if<double>(&v))std::cout<<prefix<<"."<<id<<","<<std::setprecision(17)<<*number<<"\n";
                if(auto matrix=std::get_if<Matrix>(&v))for(size_t j=0;j<matrix->values.size();++j)
                    std::cout<<prefix<<"."<<id<<"."<<j<<","<<std::setprecision(17)<<matrix->values[j]<<"\n";
            }
            auto fit=FitLinearModel(sample,"y",args.measures);
            assert(fit.IsReady()&&!PredictLinear(fit,{}));
            std::vector<std::pair<std::string,double>> values{{"x",2.5}};
            if(width==2)values.insert(values.begin(),{"w",7.});
            auto estimate=PredictLinear(fit,values);assert(estimate);
            auto pi=Predict(ols,width==1?std::vector<double>{2.5}:std::vector<double>{2.5,7});
            assert(pi&&pi->individualLower<pi->meanLower&&pi->individualUpper>pi->meanUpper);
            Near(pi->estimate,*estimate);
            std::cout<<prefix<<".meanLower,"<<pi->meanLower<<"\n"<<prefix<<".meanUpper,"<<pi->meanUpper
                     <<"\n"<<prefix<<".individualLower,"<<pi->individualLower<<"\n"<<prefix<<".individualUpper,"<<pi->individualUpper<<"\n";
            for(size_t j=0;j<fit.vif.size();++j)std::cout<<prefix<<".vif."<<j<<","<<fit.vif[j]<<"\n";
            std::cout<<prefix<<".prediction,"<<std::setprecision(17)<<*estimate<<"\n";
            if(width==2){
                req.missing=Missing::Fail;assert(!Run(req,Snapshot(sample)).Ok());req.missing=Missing::Exclude;
                auto invalid=sample;invalid.rows[0].cells[1]=C::Invalid("bad");
                assert(!Run(req,Snapshot(invalid)).Ok());
            }
        }
        req.parameters=Descriptive{{"y","b"},"a"};
        for(auto method:{"anova.seq","anova.marginal","anova.adjusted"}){
            req.method=method;
            auto result=Run(req,Snapshot(sample));assert(result.Ok());save(result);
            assert(std::get<Matrix>(result.outputs.at("cell.means")).values.size()==6);
            for(int i=0;i<5;++i)Dump("qr."+req.method+std::to_string(i),result.table,i);
            Near(result.table.rows[3].cells[1].value,17);
            Near(result.table.rows[0].cells[4].value,req.method=="anova.seq"?3.163372859025:
                req.method=="anova.marginal"?3.10803571428565:1.12280701754387);
            auto empty=sample;
            for(auto& row:empty.rows)if(row.cells[2].value==0&&row.cells[3].value==0)row.cells[1]=C::Missing();
            assert(!Run(req,Snapshot(empty)).Ok());
        }
    }
    for(int k:{2,3,4,12})for(int df:{2,10,100,100000}){
        for(double q:{.25,3.,8.,12.}){
            auto sf=Range::survival(q,k,df);assert(sf>=0&&sf<=1);
            std::cout<<"range,"<<k<<","<<df<<","<<q<<","<<std::setprecision(17)<<sf<<"\n";
        }
    }
    Near(Range::survival(0,4,10),1);
    assert(std::abs(Range::survival(12,12,2)-.0743436980246)<1e-10);
    {
        auto data=Data({"x","y","arm","exposure","count"});
        data.columns[2].valueType=DatasetValueType::Textual;
        for(int i=0;i<120;++i){
            double x=i%5-2;
            data.rows.push_back({uint64_t(i+1),{C::Finite(x),C::Finite((i*17%31)<(13+x*2+i%2*3)),
                C::Text(i%2?"B":"A"),C::Finite(1+i%3),C::Finite((i*7%11)+i%2+int(x+2))}});
        }
        Descriptive roles{{"x"},"y"};roles.terms.factor="arm";roles.terms.reference="A";roles.terms.interaction=true;
        Specification spec{"model.test","model.logit",source,1,12,roles,Missing::Exclude};
        for(auto method:{"model.logit","model.poisson","model.linear"}){
            spec.method=method;
            roles.group=spec.method=="model.logit"?"y":"count";
            roles.terms.exposure=spec.method=="model.poisson";
            roles.terms.offset=roles.terms.exposure?"exposure":"";
            roles.terms.quadratic=roles.terms.sumCoding=spec.method=="model.linear";
            spec.parameters=roles;
            auto fit=Run(spec,Snapshot(data));if(!fit.Ok())std::cerr<<fit.error<<std::endl;
            assert(fit.Ok());
            for(size_t j=0;j<fit.table.rows.size();++j)Dump(spec.method+std::to_string(j),fit.table,j);
            for(auto& [key,v]:fit.outputs){
                if(auto x=std::get_if<double>(&v))std::cout<<method<<"."<<key<<","<<std::setprecision(17)<<*x<<"\n";
                if(key=="row.hi.lo.fit.residual"){
                    auto& matrix=std::get<Matrix>(v);
                    for(size_t i=0;i<matrix.rows;++i)for(int j=2;j<=3;++j)
                        std::cout<<method<<"."<<i<<"."<<j<<","<<std::setprecision(17)<<matrix.values[4*i+j]<<"\n";
                }
            }
            DatasetRegistry reg;assert(reg.Create({source,L"GLM",1,data,{}}).Succeeded());
            assert(Publish(reg,fit,12).Succeeded());RoundTrip(reg,spec,fit);
            if(spec.method=="model.linear"){
                auto saved=Restore(*reg.Resolve({spec.id}));
                auto raw=PredictCase(saved,{2},"A"),design=Predict(fit,{2,-1,-2,4});
                assert(raw&&design&&!PredictCase(saved,{2},"unknown"));
                Near(raw->estimate,design->estimate);
            }
            auto bad=data;
            for(auto& row:bad.rows)row.cells[0]=C::Finite(1);
            assert(!Run(spec,Snapshot(bad)).Ok());
            bad=data;
            if(spec.method=="model.logit"){
                Near(fit.table.rows[0].cells[1].value,-.443547787809454);
                bad.rows[0].cells[1]=C::Finite(2);assert(!Run(spec,Snapshot(bad)).Ok());
                for(auto& row:bad.rows)row.cells[1]=C::Finite(row.cells[0].value>=0);
                assert(!Run(spec,Snapshot(bad)).Ok());
                for(auto& row:bad.rows)if(row.cells[0].value==0)row.cells[1]=C::Finite(row.stableId%2);
                assert(!Run(spec,Snapshot(bad)).Ok());
            }else if(spec.method=="model.poisson"){
                Near(fit.table.rows[0].cells[1].value,1.215613844484623);
                Near(std::get<double>(fit.outputs.at("deviance")),376.690142130479);
                for(auto& row:bad.rows)if(row.cells[2].textValue=="A")row.cells[4]=C::Finite(0);
                assert(!Run(spec,Snapshot(bad)).Ok());
                bad=data;
                bad.rows[0].cells[3]=C::Finite(0);assert(!Run(spec,Snapshot(bad)).Ok());
                bad=data;bad.rows[0].cells[4]=C::Finite(.5);assert(!Run(spec,Snapshot(bad)).Ok());
            }
            roles.terms.reference="absent";spec.parameters=roles;assert(!Run(spec,Snapshot(data)).Ok());roles.terms.reference="A";
        }
    }
    {
        auto sample=Data({"x","event"});
        for(size_t i=0;i<20;++i)sample.rows.push_back({i+1,{C::Finite(i<10),C::Finite(i<8||(i>=10&&i<12))}});
        Specification req{"epi.test","epi.cohort",source,1,12,Descriptive{{"x"},"event"},Missing::Fail};
        for(std::string method:{"epi.cohort","epi.cross","epi.casecontrol","epi.diagnostic","epi.incidence","epi.mortality"}){
            auto study=sample;
            req.method=method;
            bool rate=method=="epi.incidence"||method=="epi.mortality";
            if(rate)for(size_t i=0;i<20;++i)study.rows[i].cells[0]=C::Finite(2);
            auto fit=Run(req,Snapshot(study));assert(fit.Ok());
            auto val=[&](const char* id){return std::get<double>(fit.outputs.at(id));};
            assert(val("n")==20);
            if(rate){
                assert(val("person.time")==40&&val(method=="epi.incidence"?"incidence.rate":"mortality.rate")==.25);
                assert(std::abs(*ExactNumericProjection(fit.table.rows[2].cells[2])-.119884717403)<1e-9);
            }else if(method=="epi.diagnostic"){
                assert(val("sensitivity")==.8&&val("specificity")==.8&&val("LR+")==4&&val("LR-")==.25&&val("AUC")==.8);
                assert(std::get<Matrix>(fit.outputs.at("roc")).rows==3);
            }else{
                assert(val("OR")==16);
                if(method=="epi.cohort")assert(val("RR")==4&&std::abs(val("risk.difference")-.6)<1e-12);
                else assert(!fit.outputs.contains("RR")&&!fit.outputs.contains("cumulative.incidence"));
                if(method=="epi.cross")assert(val("prevalence")==.5&&val("prevalence.ratio")==4);
            }
            DatasetRegistry reg;assert(reg.Create({source,L"Epi",1,study,{}}).Succeeded());
            assert(Publish(reg,fit,12).Succeeded());RoundTrip(reg,req,fit);
            if(argc==2&&std::string(argv[1])=="--epi")
                for(const auto& row:fit.table.rows){
                    std::cout<<method<<","<<row.cells[0].textValue;
                    for(size_t j=1;j<4;++j){
                        std::cout<<",";
                        if(auto x=ExactNumericProjection(row.cells[j]))std::cout<<std::setprecision(17)<<*x;
                    }
                    std::cout<<"\n";
                }
        }
        assert(!Run(req,Snapshot(sample)).Ok());
        req.method="epi.cohort";
        sample.rows[0].cells[1]=C::Finite(2);assert(!Run(req,Snapshot(sample)).Ok());
        sample.rows[0].cells[1]=C::Missing();assert(!Run(req,Snapshot(sample)).Ok());
        req.missing=Missing::Exclude;
        assert(std::get<double>(Run(req,Snapshot(sample)).outputs.at("n"))==19);
        for(size_t i=0;i<20;++i)sample.rows[i].cells[1]=C::Finite(0);
        auto zero=Run(req,Snapshot(sample));assert(zero.Ok()&&!zero.outputs.contains("RR"));
        req.method="epi.diagnostic";assert(!Run(req,Snapshot(sample)).Ok());
    }
    {
        auto study=Data({"time","event","x","arm"});
        study.columns[3].valueType=DatasetValueType::Textual;
        bool large=argc==2&&std::string(argv[1])=="--cox";
        for(size_t i=0;i<(large?100000:150);++i)
            study.rows.push_back({i+1,{C::Finite((i*37+i/7)%23+1),C::Finite(i%4!=0),
                C::Finite(double((i*13+i/11)%17)-8),C::Text(i%3?"B":"A")}});
        Descriptive roles{{"x"},"time"};
        roles.terms.factor="arm";roles.terms.reference="A";roles.terms.event="event";
        Specification fit{"cox.fit","model.cox",source,1,12,roles,Missing::Exclude};
        for(bool b:{false,true}){
            roles.terms.breslow=b;fit.parameters=roles;
            auto start=std::chrono::steady_clock::now();
            auto result=Run(fit,Snapshot(study));
            if(!result.Ok())std::cerr<<result.error<<std::endl;
            assert(result.Ok());
            std::string key=b?"coxB":"coxE";
            std::cout<<key<<".ms,"<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<"\n";
            for(size_t j=0;j<2;++j)Dump(key+std::to_string(j),result.table,j);
            for(auto& [name,v]:result.outputs){
                if(auto scalar=std::get_if<double>(&v))std::cout<<key<<"."<<name<<","<<std::setprecision(17)<<*scalar<<"\n";
                if(auto a=std::get_if<Matrix>(&v)){
                    for(size_t i=0;i<a->values.size();++i)if(!large||i<100||i+100>=a->values.size())
                        std::cout<<key<<"."<<name<<"."<<i<<","<<std::setprecision(17)<<a->values[i]<<"\n";
                }
            }
            auto prediction=CoxSurvival(result,12,{2.,1.});
            assert(prediction&&*prediction>0&&*prediction<1&&!CoxSurvival(result,24,{2.,1.}));
            std::cout<<key<<".prediction,"<<*prediction<<"\n";
            assert(result.outputs.contains("PH.globalP"));
            double total=0;
            const auto& residuals=std::get<Matrix>(result.outputs.at("martingale.deviance"));
            for(size_t i=0;i<residuals.rows;++i)total+=residuals.values[4*i+2];
            assert(std::abs(total)<1e-6);
            if(!large){
                Near(result.table.rows[0].cells[1].value,b?.158421798335598:.167830560117754);
                Near(result.table.rows[1].cells[1].value,b?.046564547789975:.038305855338849);
                DatasetRegistry reg;assert(reg.Create({source,L"Cox",1,study,{}}).Succeeded());
                assert(Publish(reg,result,12).Succeeded());RoundTrip(reg,fit,result);
                assert(std::get<Descriptive>(Restore(*reg.Resolve({fit.id})).provenance.parameters).terms.breslow==b);
            }
        }
        if(large)return 0;
        auto nonph=study;
        // Early events predominantly B and late events predominantly A, with overlap.
        for(auto& row:nonph.rows){
            row.cells[0]=C::Finite(double(row.stableId));
            row.cells[1]=C::Finite(1);
            row.cells[3]=C::Text(((row.stableId<=75)!=(row.stableId%7==0))?"B":"A");
        }
        auto changing=fit;
        std::get<Descriptive>(changing.parameters).measures.clear();
        auto scoreTest=Run(changing,Snapshot(nonph));
        assert(scoreTest.Ok()&&std::get<double>(scoreTest.outputs.at("PH.globalP"))<.001);
        auto stress=study;
        for(auto& row:stress.rows){row.cells[0].value*=1e180;row.cells[2].value*=1e150;row.cells[1]=C::Finite(1);}
        assert(Run(fit,Snapshot(stress)).Ok());
        for(auto& row:stress.rows)row.cells[1]=C::Finite(row.stableId%11==0);
        assert(Run(fit,Snapshot(stress)).Ok());
        study.rows[0].cells[1]=C::Missing();
        assert(std::get<double>(Run(fit,Snapshot(study)).outputs.at("n"))==149);
        study.rows[0].cells[1]=C::Finite(2);assert(!Run(fit,Snapshot(study)).Ok());
        for(auto& row:study.rows)row.cells[1]=C::Finite(0);
        assert(!Run(fit,Snapshot(study)).Ok());
        for(auto& row:study.rows){row.cells[1]=C::Finite(1);row.cells[2]=C::Finite(1);}
        assert(!Run(fit,Snapshot(study)).Ok());
        for(auto& row:study.rows)row.cells[2]=row.cells[0];
        roles.terms.factor.clear();roles.terms.reference.clear();fit.parameters=roles;
        assert(!Run(fit,Snapshot(study)).Ok());
    }
    {
        auto survival=Data({"time","event","arm"});
        survival.columns[2].valueType=DatasetValueType::Textual;
        int times[]{1,2,2,4,1,2,3,4},events[]{1,1,0,1,0,1,0,0};
        for(size_t i=0;i<8;++i)survival.rows.push_back({i+1,{C::Finite(times[i]),C::Finite(events[i]),C::Text(i<4?"A":"B")}});
        Specification km{"km.test","survival.km",source,1,12,Descriptive{{"time","arm"},"event"},Missing::Fail};
        auto result=Run(km,Snapshot(survival));
        assert(result.Ok()&&result.table.rows.size()==7);
        const auto& row=result.table.rows[2].cells;
        Near(row[2].value,3);Near(row[5].value,.5);Near(row[6].value,.0625);
        Near(std::get<double>(result.outputs.at("median.1")),2);
        assert(AtRisk(result,0).at("A")==4&&AtRisk(result,2).at("A")==3&&AtRisk(result,2.5).at("A")==1);
        assert(AtRisk(result,4).at("B")==1&&AtRisk(result,5).at("B")==0&&AtRisk(result,-1).empty());
        assert(!result.outputs.contains("median.2"));
        Near(std::get<double>(result.outputs.at("logRankChi2")),10./9.);
        for(size_t i=0;i<result.table.rows.size();++i)Dump("km"+std::to_string(i),result.table,i);
        std::cout<<"km.p,"<<std::setprecision(17)<<std::get<double>(result.outputs.at("logRankP"))<<"\n";
        DatasetRegistry reg;assert(reg.Create({source,L"Survival",1,survival,{}}).Succeeded());
        assert(Publish(reg,result,12).Succeeded());RoundTrip(reg,km,result);
        survival.rows[0].cells[1]=C::Finite(2);assert(!Run(km,Snapshot(survival)).Ok());
        survival.rows[0].cells[1]=C::Missing();assert(!Run(km,Snapshot(survival)).Ok());
        km.missing=Missing::Exclude;assert(Run(km,Snapshot(survival)).Ok());
        for(auto& r:survival.rows)r.cells[1]=C::Finite(0);
        auto censored=Run(km,Snapshot(survival));
        assert(censored.Ok()&&!censored.outputs.contains("logRankP")&&!censored.outputs.contains("median.1"));
        km.parameters=Descriptive{{"time"},"event"};
        assert(Run(km,Snapshot(survival)).Ok());
        survival.rows[0].cells[0]=C::Finite(-1);assert(!Run(km,Snapshot(survival)).Ok());
    }
    auto d=Data({"x","y","group"});
    auto columns=Data({"Age","PatientID","Height","Weight","Glucose"});
    auto pairs=PlanPairs(columns);
    assert(pairs.count==6 && pairs.Page(0,4).size()==4 && pairs.Page(4,4).size()==2);
    assert(PlanPairs(columns,2).count==3 && !PlanPairs(columns,1).count);
    assert(PlanPairs(columns,{},{"Age"}).count==3);
    for(auto [x,y]:pairs.Page(0,10))assert(x<y && x!=1 && y!=1);
    d.columns[1].valueType=DatasetValueType::Int64;
    d.columns[2].valueType=DatasetValueType::Textual;
    for(int x:{1,2,2,5,0}){
        d.rows.push_back({d.rows.size()+1,{x?C::Finite(x):C::Missing(),C::Integer(x+1),C::Text(x<=1?"a":"b")}});
    }
    Specification desc{"summary","describe",source,1,12,Descriptive{{"x","y"},"",.8},Missing::Exclude};
    {
        auto d1=Data({"x"});d1.columns[0].unit="cm";
        for(int x:{2,4,4,6,9,-1})d1.rows.push_back({9007199254740993ULL+d1.rows.size(),{x<0?C::Missing():C::Finite(x)}});
        auto one=desc;one.parameters=Descriptive{{"x"}};
        auto a=Run(one,Snapshot(d1));
        assert(a.Ok());const auto& cells=a.table.rows[0].cells;
        Near(cells[2].value,5);Near(cells[3].value,1);Near(cells[5].value,5);Near(cells[6].value,4);Near(cells[11].value,7);
        const auto& v=std::get<Matrix>(a.outputs.at("ordered.1"));
        assert(v.rows==5&&v.values[6]==4&&v.values[9]==6&&v.values[2]==1);
        DatasetRegistry reg;assert(reg.Create({source,L"D1",1,d1,{}}).Succeeded());
        assert(Publish(reg,a,12).Succeeded());RoundTrip(reg,one,a);
        d1.rows[4].cells[0]=C::Finite(19);
        auto b=Run(one,Snapshot(d1));Near(b.table.rows[0].cells[5].value,7);Near(v.values[12],9);
    }
    auto stats=Run(desc,Snapshot(d));
    assert(stats.Ok() && stats.table.rows.size()==2 && !stats.warnings.empty());
    Dump("desc",stats.table,0);
    Near(stats.table.rows[0].cells[5].value,2.5);
    auto grouped=desc;std::get<Descriptive>(grouped.parameters).group="group";
    auto by=Run(grouped,Snapshot(d));
    assert(by.Ok() && by.table.rows.size()==4);
    Near(by.table.rows[1].cells[6].value,3);
    {
        auto counts=desc; counts.parameters=Descriptive{{},"group",.5};
        auto keys=Data({"group"});
        keys.columns[0].valueType=DatasetValueType::Textual;
        for(auto k:{C::Text("001"),C::Text("1"),C::Text("001"),C::Missing()})
            keys.rows.push_back({keys.rows.size()+1,{k}});
        auto result=Run(counts,Snapshot(keys));
        assert(result.Ok() && result.table.rows.size()==2 && result.warnings.size()==1);
        assert(result.table.rows[0].cells[0].textValue=="001" && result.table.rows[0].cells[1].IntegerValue()==2);
        DatasetRegistry freq;
        assert(freq.Create({source,L"Codes",1,keys,{}}).Succeeded());
        assert(Publish(freq,result,12).Succeeded());
        auto reopened=Restore(*freq.Resolve({counts.id}));
        assert(reopened.Ok() && reopened.table==result.table);
        const auto& restoredParams=std::get<Descriptive>(reopened.provenance.parameters);
        assert(restoredParams.measures.empty() && restoredParams.group=="group");
        EditorStateSession history;
        assert(history.CommitDatasetRegistry(freq,{}).Applied());
        WorkflowDocumentController frequencyWorkflow{Workflow::WorkflowId{"frequency"}};
        auto file=std::filesystem::temp_directory_path()/("frequency-"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count())+".bspj");
        assert(!std::filesystem::exists(file));
        assert(ProjectSerializer::Save(CaptureBasicSDocument(history,frequencyWorkflow),file).IsSuccess());
        BasicSDocumentSnapshot opened;
        assert(ProjectSerializer::Load(file,opened).IsSuccess());
        std::filesystem::remove(file);
        auto record=opened.datasets.Resolve({counts.id});
        assert(record && opened.datasets.Resolve(source));
        auto persisted=Restore(*record);
        assert(persisted.Ok() && persisted.table==result.table);
        assert(std::get<Descriptive>(persisted.provenance.parameters).group=="group");
        assert(opened.datasets.Resolve(source)->dataset==keys);
        counts.missing=Missing::Fail;
        assert(!Run(counts,Snapshot(keys)).Ok());
        counts.missing=Missing::Exclude;
        keys.rows[3].cells[0]=C::Invalid("bad");
        assert(!Run(counts,Snapshot(keys)).Ok());
        keys.columns[0].valueType=DatasetValueType::Int64;
        for(int i=0;i<4;++i)keys.rows[i].cells[0]=C::Integer(9007199254740992LL+i%2);
        auto exact=Run(counts,Snapshot(keys));
        assert(exact.Ok() && exact.table.rows.size()==2 && exact.table.rows[1].cells[0].IntegerValue()==9007199254740993LL);
        keys.columns[0].role=DatasetColumnRole::RelationId;
        for(int i=0;i<4;++i)keys.rows[i].cells[0]=C::Integer(i%2);
        counts.parameters=Descriptive{{"group"}};
        assert(!Run(counts,Snapshot(keys)).Ok());
        auto incomplete=d;
        incomplete.rows[0].cells[2]=C::Missing();
        auto omitted=Run(grouped,Snapshot(incomplete));
        assert(omitted.Ok() && omitted.table.rows.size()==4);
        assert(std::count(omitted.warnings.begin(),omitted.warnings.end(),"Excluded missing group rows: 1")==1);
    }
    auto fail=desc;fail.missing=Missing::Fail;
    assert(!Run(fail,Snapshot(d)).Ok());
    for(auto c:{C::Invalid("bad"),C::Finite(INFINITY),C::Finite(NAN)}){
        auto bad=d;bad.rows[0].cells[0]=c;
        assert(!Run(desc,Snapshot(bad)).Ok());
    }
    d.rows[0].cells[1]=C::Integer(9007199254740993LL);
    assert(!Run(desc,Snapshot(d)).Ok());
    auto one=Data({"x"});
    auto single=desc;single.parameters=Descriptive{{"x"}};
    assert(Run(single,Snapshot(one)).table.rows[0].cells[5].status==DatasetCellStatus::Missing);
    one.rows.push_back({1,{C::Finite(1e15)}});
    one.rows.push_back({2,{C::Finite(1e15)}});
    assert(Run(single,Snapshot(one)).table.rows[0].cells[18].status==DatasetCellStatus::Missing);
    one.rows[1].cells[0]=C::Finite(1e15+1);
    auto precise=Run(single,Snapshot(one));
    std::map<std::string,double> fields;
    for(size_t i=1;i<precise.table.columns.size();++i)
        fields[precise.table.columns[i].id]=precise.table.rows[0].cells[i].value;
    Near(fields.at("sampleVariance"),.5);
    Near(fields.at("populationVariance"),.25);
    one.rows[1].cells[0]=C::Finite(1e300);
    assert(!Run(single,Snapshot(one)).Ok());
    auto life=Data({"age","width","end","q","l","d","a"});
    auto add=[&](std::initializer_list<double> values){
        DatasetRow row{life.rows.size()+1,{}};
        for(auto v:values)row.cells.push_back(C::Finite(v));
        life.rows.push_back(row);
    };
    add({0,5,5,.1,100,10,2.5});add({5,5,10,.2,90,18,2.5});add({10,10,20,1,72,72,5});
    Life p{Basis::Probability,"age","width","","q","",100,true,true};
    Specification spec{"life.test","life",source,1,42,p};
    DatasetRegistry registry;
    assert(registry.Create({source,L"Population",1,life,{}}).Succeeded());
    auto input=*registry.Capture(source);
    auto job=Submit(spec,input);
    auto result=Wait(job);
    assert(result->Current(registry,42) && job->progress==100 && !result->Current(registry,43));
    const auto& table=result->table;
    for(size_t i=0;i<3;++i){
        Dump("life"+std::to_string(i),table,i);
        const auto& c=table.rows[i].cells;
        Near(c[5].value+c[6].value,1);
        assert(c[4].value>=0 && c[5].value>=0 && c[5].value<=1);
        if(i)assert(c[3].value<=table.rows[i-1].cells[3].value);
    }
    Near(table.rows[0].cells[9].value,12.4);
    for(auto basis:{Basis::Survivors,Basis::Deaths}){
        auto alternate=spec;
        alternate.parameters=Life{basis,"age","","end",basis==Basis::Deaths?"d":"l","a",100,false,true};
        auto same=Run(alternate,input);
        assert(same.Ok() && same.table==table);
    }
    for(auto [i,j,x]:std::vector<std::tuple<int,int,double>>{{0,3,-.1},{1,3,1.5},{2,3,.9},{1,0,6},{1,1,0}}){
        auto bad=life;bad.rows[i].cells[j]=C::Finite(x);
        auto error=Run(spec,Snapshot(bad));assert(!error.Ok() && error.table.rows.empty());
    }
    auto open=spec;std::get<Life>(open.parameters).closed=false;
    auto edge=life;edge.rows[0].cells[3]=C::Finite(0);edge.rows[1].cells[3]=C::Finite(std::nextafter(1.,0.));
    edge.rows[1].cells[6]=C::Finite(1.25);
    auto custom=spec;std::get<Life>(custom.parameters).ax="a";std::get<Life>(custom.parameters).uniform=false;
    auto boundary=Run(custom,Snapshot(edge));assert(boundary.Ok());
    Near(boundary.table.rows[1].cells[7].value,125);
    assert(!Run(open,input).Ok());
    auto updated=life;updated.rows[0].cells[3]=C::Finite(.2);
    assert(registry.Replace(input,updated).Succeeded());
    assert(!result->Current(registry,42) && !Run(spec,*registry.Capture(source)).Ok());
    assert(input.Dataset()==life);
    auto saved=spec;saved.revision=2;saved.id="analysis.1";
    auto current=Run(saved,*registry.Capture(source));
    current.outputs["matrix"]=Matrix{1,2,{1.5,2.75}};
    current.outputs["vector"]=std::vector<double>{-1,0,.25};
    assert(Publish(registry,current,42).Succeeded());
    auto unknown=*registry.Resolve({saved.id});auto corrupt=unknown.analysis.Fields();
    corrupt[3]="999";
    unknown.analysis=std::move(corrupt);
    assert(!Restore(unknown).Ok());
    assert(!registry.Remove(source).Succeeded());
    assert(!Publish(registry,current,43).Succeeded());
    for(auto id:{"lx","Sx","qx","ex","dx"}){
        EditorStateSession::DatasetChartState chart;
        chart.mapping.mode=DatasetChartMappingMode::Explicit;
        chart.mapping.xColumnId="age";chart.mapping.yColumnId=id;
        auto projection=ResolveDatasetChartView(table,chart.mapping);
        assert(projection.IsReady() && projection.series[0].alignedValues.size()==3);
    }
    EditorStateSession session;
    assert(session.CommitDatasetRegistry(registry,{}).Applied());
    DataModel::DatasetId derived{"derived.life"};
    assert(!result->Export(registry,43,derived,L"Stale").Succeeded());
    spec.update=Update::Fixed;
    auto fixed=Run(spec,input);
    assert(!fixed.Current(registry,43) && fixed.Export(registry,43,derived,L"Life").Succeeded());
    assert(session.CommitDatasetRegistry(registry,{}).Applied() && !session.DatasetChart());
    assert(session.Undo() && !session.Datasets().Resolve(derived));
    assert(session.Redo() && session.Datasets().Resolve(derived));
    WorkflowDocumentController workflow{Workflow::WorkflowId{"study"}};
    auto file=std::filesystem::temp_directory_path()/("h-study-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".bspj");
    assert(!std::filesystem::exists(file));
    assert(ProjectSerializer::Save(CaptureBasicSDocument(session,workflow),file).IsSuccess());
    BasicSDocumentSnapshot opened;
    assert(ProjectSerializer::Load(file,opened).IsSuccess());
    std::filesystem::remove(file);
    assert(opened.datasets.Resolve(derived)->dataset==table && opened.datasets.Resolve(source)->dataset==updated);
    auto restored=Restore(*opened.datasets.Resolve({saved.id}));
    std::vector<std::byte> incompatible;
    assert(!ProjectSerializer::EncodeCompatible(opened,24,incompatible).IsSuccess());
    std::vector<std::byte> prior;
    assert(ProjectSerializer::EncodeCompatible(opened,25,prior).IsSuccess());
    BasicSDocumentSnapshot migrated;
    assert(ProjectSerializer::Decode(prior,migrated).IsSuccess());
    DashboardCard card;card.stableId="pairs.validation";card.chart=session.State();
    card.mapping.mode=DatasetChartMappingMode::Explicit;
    card.mapping.xColumnId="age";card.mapping.yColumnId="lx";card.predicateSource=derived;
    card.boardFilter=DatasetFilterSpecification{"age",DatasetFilterComparison::GreaterOrEqual,C::Finite(5)};
    card.localFilter=DatasetFilterSpecification{"age",DatasetFilterComparison::Less,C::Finite(10)};
    EditorStateSession::DatasetChartState viewInput;
    viewInput.dataset=table;viewInput.mapping=card.mapping;viewInput.filter=card.localFilter;
    viewInput.mapping.source=DatasetChartSource::Filtered;
    auto intersection=Standalone::ResolveBoardProjection(viewInput,card.boardFilter);
    assert(intersection.IsReady() && intersection.series.at(0).alignedValues.size()==1);
    Near(intersection.series.at(0).alignedValues[0].value,90);
    migrated.dashboard=DashboardState{};
    migrated.dashboard->cards.push_back(card);
    migrated.datasetBindings.dashboardCards[card.stableId]=derived;
    SynchronizeDatasetDependencies(migrated.datasets,migrated.datasetBindings);
    std::vector<std::byte> filtered;
    assert(!ProjectSerializer::EncodeCompatible(migrated,25,incompatible).IsSuccess());
    assert(ProjectSerializer::Encode(migrated,filtered).IsSuccess());
    BasicSDocumentSnapshot readBack;
    assert(ProjectSerializer::Decode(filtered,readBack).IsSuccess());
    assert(readBack.dashboard->cards[0].boardFilter==card.boardFilter);
    assert(readBack.dashboard->cards[0].localFilter==card.localFilter);
    assert(restored.Ok() && restored.table==current.table && restored.warnings==current.warnings);
    assert(std::get<Matrix>(restored.outputs.at("matrix")).values[1]==2.75);
    assert(std::get<std::vector<double>>(restored.outputs.at("vector")).size()==3);
    assert(std::get<Life>(restored.provenance.parameters).uniform && restored.provenance.revision==2);
    auto change=saved;std::get<Life>(change.parameters).radix=500;
    assert(Publish(opened.datasets,Run(change,*opened.datasets.Capture(source)),42).Succeeded());
    assert(opened.datasets.Resolve({saved.id})->revision==2);
    Near(opened.datasets.Resolve({saved.id})->dataset.rows[0].cells[3].value,500);
    assert(opened.datasets.Remove({saved.id}).Succeeded());
    auto big=Data({"x"});
    for(size_t i=1;i<=100000;++i)big.rows.push_back({i,{C::Finite(double(i))}});
    auto large=Snapshot(big);
    auto& pool=SharedDataTaskExecutor();
    assert(!pool.Submit([](auto){},513ull<<20));
    std::vector<std::shared_ptr<Job>> tasks;
    for(int i=0;i<4;++i)tasks.push_back(Submit(single,large));
    assert(tasks.back());tasks.back()->Cancel();
    big.rows[0].cells[0]=C::Finite(-100);
    for(int i=0;i<3;++i){
        auto old=Wait(tasks[i]);assert(old->Ok());
        Near(old->table.rows[0].cells[5].value,50000.5);
    }
    auto fourth=Wait(tasks.back());assert(fourth->cancelled || fourth->Ok());
    auto task=Submit(single,large);
    auto computed=Wait(task);assert(computed->Ok());
    Near(computed->table.rows[0].cells[5].value,50000.5);
    Job stopped;stopped.Cancel();assert(Run(single,large,&stopped).cancelled);
    auto cancel=Submit(single,large);assert(cancel);cancel->Cancel();
    auto done=Wait(cancel);assert(done->cancelled || (done->Ok() && cancel->progress==100));
    std::cout<<"cancelled,"<<done->cancelled<<"\n";
}
