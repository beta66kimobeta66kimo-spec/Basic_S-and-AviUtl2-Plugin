#include "ProbabilityModel.h"
#include "ResearchFormula.h"
#include "ResearchInference.h"
#include "Application/ResearchBoard.h"
#include "DataViewPresentation.h"
#include "CoordinateQuery.h"
#include "Application/FormulaTransaction.h"
#include "Application/EditorApplicationServices.h"
#include "Application/ProjectSerializer.h"
#include "DataImportModel.h"
#include <fstream>
#include <chrono>
#include <cassert>
#include <iostream>
#include <iomanip>
#ifdef NDEBUG
#error Release checks required
#endif
using namespace Probability;
using D=Statistics::DistributionParameters;
void near(const char* name,double got,double expected,double tolerance=1e-12){
    double err=std::abs(got-expected);
    std::cout<<std::setprecision(17)<<name<<","<<got<<","<<expected<<","<<err<<",";
    if(expected)std::cout<<err/std::abs(expected);
    std::cout<<","<<tolerance<<std::endl;
    assert(err<=tolerance);
}
template<class F> void rejects(F f){
    try{f();}catch(const std::exception&){return;}
    assert(false);
}
int main(int argc,char** argv){
    std::cout<<"case,actual,expected,absolute,relative,absolute_limit\n";
    near("dice",Weighted({1,2,3,4,5,6},Weight::Equal).mean,3.5);
    near("frequency",Weighted({2,4},Weight::Frequency,{1,3}).mean,3.5);
    near("probability",*Weighted({2,4},Weight::Probability,{.2,.6},true).probabilityVariance,.75);
    rejects([]{Weighted({1,2},Weight::Probability,{.2,.6});});
    rejects([]{Weighted({1},Weight::Custom,{0});});
    rejects([]{Weighted({1},Weight::Frequency,{.5});});
    rejects([]{Weighted({1},Weight::Time,{-1});});
    Model coin(Bernoulli{.25}),normal(D{}),die(Binomial{4,.5});
    near("coin",*coin.moments().mean,.25);
    near("coinVar",*coin.moments().variance,.1875);
    near("normal",*normal.moments().mean,0);
    near("normalVar",*normal.moments().variance,1);
    near("normalSecond",Integrate(normal,[](double x){return x*x;},-10,10,1e-11).value,1,1e-10);
    near("binomial",die.pmf(2),.375);
    near("urn",Model(Hypergeometric{5,2,2}).pmf(1),.6);
    near("geometric",Model(Geometric{.5}).quantile(.75),1);
    near("poisson",Model(Poisson{1}).survival(1),1-2/std::exp(1.));
    near("uniform",Model(Uniform{-2,2}).cdf(1),.75);
    near("expTail",Model(Exponential{2}).survival(20),4.248354255291589e-18,1e-31);
    assert(!Model(D{Statistics::DistributionKind::StudentT}).moments().mean);
    near("chi",*Model(D{Statistics::DistributionKind::ChiSquare}).moments().variance,2);
    assert(!Model(D{Statistics::DistributionKind::FisherF}).moments().variance);
    rejects([&]{normal.pmf(1);});
    rejects([&]{coin.pdf(1);});
    std::mt19937_64 r(123),s(123);
    for(int i=0;i<100;++i)assert(die.sample(r)==die.sample(s));
    using namespace DataModel;
    TypedDataset d;d.sourceId="source";
    d.columns.push_back({"x","x",DatasetColumnRole::Value,DatasetValueType::Numeric});
    d.rows={{1,{DatasetCell::Finite(2)}},{2,{DatasetCell::Finite(4)}}};
    Binding b{{"rv",Role::Quantitative,Nature::Continuous},DatasetId{"source"},1,"x"};
    Statistics::Input input({b.dataset,L"Test",1,d,{}});
    near("empirical",Bind(input,b).expectation([](double x){return x*x;}),10);
    b.mode=Mode::FitNormal;
    auto fit=Bind(input,b);
    near("fitMu",*fit.model->moments().mean,3);
    near("fitVariance",*fit.model->moments().variance,1);
    b.revision=2;
    rejects([&]{Bind(input,b);});
    b.revision=1;b.variable.role=Role::Identifier;
    rejects([&]{Bind(input,b);});
    using namespace Research;
    auto y=Affine(normal.moments(),-3,2);
    near("linearMean",*y.mean,2);
    near("linearVar",*y.variance,9);
    near("correlated",*Combine(y,y,1,1,0,3).variance,24);
    rejects([&]{Combine(y,y,1,1,0,10);});
    near("matrix",Multiply({{2,3}},{{1,2},{3,4}})[0][1],16);
    rejects([]{Multiply({{1}},{{1},{2}});});
    Formula f{b.dataset,1,L"(x-y)/z"};
    f.arguments[0]={"x"};f.arguments[1]={"x",Operation::Mean};f.arguments[2]={"x",Operation::PopulationSD};
    for(auto role:{DatasetColumnRole::RelationId,DatasetColumnRole::BranchId}){
        auto keyed=d; keyed.columns[0].role=role;
        Statistics::Input ids({b.dataset,L"Keys",1,keyed,{}});
        auto claimed=b;claimed.variable.role=Role::Quantitative;
        rejects([&]{Bind(ids,claimed);});
        rejects([&]{Plan(f).evaluate(ids);});
    }
    auto standardized=Plan(f).submit(input).get();
    near("standardized",*standardized.values.at(0),-1);
    assert(standardized.aggregateColumns==1&&standardized.rowIds.at(1)==2);
    std::stop_source cancel;cancel.request_stop();
    rejects([&]{Plan(f).submit(input,cancel.get_token()).get();});
    f.expression=L"x/(y/100)^2";
    f.arguments[0]={"",Operation::Constant,72};f.arguments[1]={"",Operation::Constant,180};
    near("bmi",*Plan(f).evaluate(input).values.at(0),200./9);
    auto half=[](double x){return 100*std::exp2(-x);};
    for(double x:{1.,2.,3.}){
        auto roots=Intersections(half,{0,5,100/std::pow(2.,x),1e-10,31});
        assert(roots.hits.size()==1&&!roots.unresolved);
        near("halfLife",roots.hits.front().x,x,1e-10);
    }
    auto roots=Intersections([&](double x){return normal.pdf(x);},{-4,4,.2,1e-10,100});
    assert(roots.hits.size()==2&&!roots.unresolved);
    near("normalCrossing",roots.hits[1].x,std::sqrt(-std::log(.08*std::acos(-1.))),1e-10);
    near("linearInverse",Query({{0,100},{1,50}},75,true,true).at(0).x,.5);
    assert(Query({{0,100},{1,50}},75,true,false).empty());
    assert(Query({{0,1},{2,1},{3,1}},1,true,true).at(0).throughX==3);
    near("quantile",InvertCDF(coin,.8).x,1);
    using namespace Application;
    EditorStateSession session;
    DatasetRegistry initial;
    assert(initial.Create({b.dataset,L"Test",1,d,{}}).Succeeded());
    assert(session.CommitDatasetRegistry(initial,{}).Applied());
    Definition first{"square",{b.dataset,1,L"x^2"},b.dataset,"sq","Square"};
    first.formula.arguments[0]={"x"};
    first.update=Statistics::Update::Live;
    first.nature=Nature::Continuous;
    auto proposal=Preview::Prepare(initial,first).get();
    assert(proposal.status().code==Code::Ready&&proposal.output()->dataset.columns.size()==2);
    assert(proposal.apply(session,false).code==Code::Denied&&session.Datasets()==initial);
    auto stale=Preview::Prepare(initial,first).get();
    assert(proposal.apply(session,true).code==Code::Applied);
    assert(stale.apply(session,true).code==Code::Stale);
    assert(session.Undo()&&session.Datasets()==initial&&session.Redo());
    Definition second{"reciprocal",{b.dataset,2,L"1/x"},DatasetId{"inverse"},"inv","Inverse"};
    second.formula.arguments[0]={"sq"};
    second.update=Statistics::Update::Live;
    std::stop_source stop;
    auto cancelled=Preview::Prepare(session.Datasets(),second,stop.get_token()).get();
    stop.request_stop();
    assert(cancelled.apply(session,true).code==Code::Cancelled);
    auto next=Preview::Prepare(session.Datasets(),second).get();
    assert(next.apply(session,true).code==Code::Applied);
    WorkflowDocumentController workflow{Workflow::WorkflowId{"formulas"}};
    auto doc=CaptureBasicSDocument(session,workflow);
    std::vector<std::byte> legacy;
    assert(!ProjectSerializer::EncodeCompatible(doc,25,legacy).IsSuccess());
    auto path=std::filesystem::temp_directory_path()/("h34-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".bspj");
    assert(!std::filesystem::exists(path)&&ProjectSerializer::Save(doc,path).IsSuccess());
    BasicSDocumentSnapshot opened;
    assert(ProjectSerializer::Load(path,opened).IsSuccess());
    std::filesystem::remove(path);
    auto reg=opened.datasets;
    assert(!reg.Remove(b.dataset).Succeeded());
    auto table=reg.Resolve(b.dataset)->dataset;
    assert(Definitions(table).at(0).nature==Nature::Continuous);
    table.rows[0].cells[0]=DatasetCell::Finite(0);
    assert(!reg.Replace(b.dataset,2,table).Succeeded()&&reg==opened.datasets);
    table.rows[0].cells[0]=DatasetCell::Finite(5);
    assert(reg.Replace(b.dataset,2,table).Succeeded());
    near("chain",reg.Resolve(second.output)->dataset.rows[0].cells[0].value,.04);
    assert(session.CommitDatasetRegistry(reg,{}).Applied()&&session.Undo()&&session.Redo());
    assert(session.Datasets().Resolve(second.output)->revision==2);
    auto fixed=first;
    fixed.id="frozen";fixed.column="frozen";fixed.formula.revision=3;
    fixed.update=Statistics::Update::Fixed;
    auto frozen=Preview::Prepare(session.Datasets(),fixed).get();
    assert(frozen.apply(session,true).code==Code::Applied);
    reg=session.Datasets();
    table=reg.Resolve(b.dataset)->dataset;
    table.rows[0].cells[0]=DatasetCell::Finite(6);
    assert(reg.Replace(b.dataset,4,table).Succeeded());
    near("fixed",reg.Resolve(b.dataset)->dataset.rows[0].cells[2].value,25);
    near("live",reg.Resolve(b.dataset)->dataset.rows[0].cells[1].value,36);
    auto board=*reg.Capture(b.dataset);
    std::map<std::string,Variable> roles{
        {"x",{"a",Role::Quantitative}},{"sq",{"b",Role::Quantitative}},{"frozen",{"c",Role::Identifier}}};
    {
        auto keyed=board.Dataset();
        keyed.columns[0].role=DatasetColumnRole::RelationId;
        Statistics::Input ids({b.dataset,L"Keys",board.Revision(),keyed,{}});
        assert(Candidates(ids,roles,0,100).empty());
        assert(Candidates(ids,roles,0,100,"x").empty());
        assert(!reg.Replace(b.dataset,board.Revision(),keyed).Succeeded());
        assert(reg.Resolve(b.dataset)->revision==board.Revision());
        assert(reg.Resolve(b.dataset)->dataset==board.Dataset());
    }
    auto page=Candidates(board,roles,0,100);
    assert(page.size()==1&&page[0].y=="sq");
    Selection group{page[0],{1,2}};
    assert(ResolveSelection(group,board).size()==2);
    auto brush=Brush(page[0],board,[](double u,double v){return u==6&&v==36;});
    assert(brush.members.size()==1&&ResolveSelection(brush,board).front()==0);
    rejects([&]{Brush(page[0],input,[](double,double){return true;});});
    rejects([&]{ResolveSelection(group,input);});
    for(int count:{2,5,12,24,50}){
        std::vector<Tile> tiles;
        for(int i=0;i<count;++i)tiles.push_back({std::to_string(i),i*100,0,100,100});
        assert(Visible(tiles,{"",0,0,300,200},3).size()==size_t((std::min)(3,count)));
    }
    RatioMarker marker{"half","t1/2",.5};
    near("ratioLive",marker.resolve([](double t){return 100*std::exp2(-t/2);},100,{0,6,0,1e-10,32}).hits.at(0).x,2,1e-10);
    rejects([&]{Plan(Formula{b.dataset,1,L"sqrt(-1)"}).evaluate(input);});
    near("discreteZero",coin.quantile(0),0);
    near("discreteOne",coin.quantile(1),1);
    near("rare",Model(Bernoulli{1e-15}).survival(0),1e-15,1e-28);
    auto cycle=reg.Records();
    auto& meta=cycle.at(b.dataset).dataset.lineage[0].transformationId;
    auto pos=meta.find("\"x\" 0 ");
    assert(pos!=std::string::npos);
    meta.replace(pos,3,"\"sq\"");
    assert(!ValidateGraph(cycle,nullptr));
    auto broken=reg.Resolve(b.dataset)->dataset;
    broken.columns[0].id="deleted";
    assert(!reg.Replace(b.dataset,5,broken).Succeeded());
    auto bad=first;bad.modelId="missing";
    assert(Preview::Prepare(initial,bad).get().status().code==Code::Invalid);
    auto simulation=SampleMeans({Bernoulli{.5},25,1000,42});
    near("meanSE",simulation.theoreticalSE,.1);
    assert(simulation.simulatedMeans==SampleMeans(simulation.source).simulatedMeans);
    Hypothesis h{Test::KnownSigmaMean,b.dataset,1,"x",3,.95,std::sqrt(2.)};
    auto z=Research::Evaluate(input,h);
    near("meanZp",z.p,1);
    Statistics::Specification inference{"test.z","mean.z.v1",b.dataset,1,17,
        Statistics::InferenceParameters{"x",3,std::sqrt(2.),.95,0}};
    auto formal=Statistics::Run(inference,input);
    assert(formal.Ok()&&formal.table.IsValid());
    assert(Statistics::Publish(initial,formal,17).Succeeded());
    auto recovered=Statistics::Restore(*initial.Resolve({"test.z"}));
    assert(recovered.Ok()&&recovered.table==formal.table&&
        std::get<Statistics::InferenceParameters>(recovered.provenance.parameters).knownSigma==std::sqrt(2.));
    near("registeredZ",std::get<double>(recovered.outputs.at("p")),1);
    near("meanLower",z.central.lower,1.040036015459946,1e-10);
    auto sample=d;
    sample.rows.push_back({3,{DatasetCell::Finite(3)}});
    h.method=Test::NormalVariance;h.nullValue=1;
    auto chi=Research::Evaluate(Statistics::Input({b.dataset,L"Test",1,sample,{}}),h);
    near("varianceP",chi.p,2/std::exp(1.));
    near("varianceLower",chi.central.lower,-1/std::log(.025),1e-10);
    {
        D params{Statistics::DistributionKind::ChiSquare};
        params.degreesOfFreedom=99999;
        Model largeLaw(params);
        near("chiLargeMedian",largeLaw.cdf(100000),1-.9970264581874765/2,1e-10);
        params.degreesOfFreedom=1;
        assert(!Statistics::Quantile(params,1e-200).valid);
        params.kind=Statistics::DistributionKind::FisherF;
        params.numeratorDegreesOfFreedom=params.denominatorDegreesOfFreedom=99999;
        near("largeFSymmetry",Model(params).survival(1),.5,1e-9);
        params.kind=Statistics::DistributionKind::StudentT;
        params.degreesOfFreedom=99999;
        near("largeTSymmetry",Model(params).cdf(-2),Model(params).survival(2));
    }
    if(argc==2&&std::string(argv[1])=="--chi"){
        std::cout<<std::setprecision(17);
        for(int df:{1,2,10,200,201,99999,100000,1000000}){
            D params{Statistics::DistributionKind::ChiSquare};params.degreesOfFreedom=df;
            Model law(params);
            assert(law.quantile(0)==0&&std::isinf(law.quantile(1)));
            assert(law.cdf(-1)==0&&law.survival(-1)==1&&law.survival(INFINITY)==0);
            double last=0;
            for(double p:{1e-40,1e-12,.025,.5,.975,1-1e-12,std::nextafter(1.,0.)}){
                double x=law.quantile(p);
                assert(x>last&&std::abs(law.cdf(x)+law.survival(x)-1)<1e-14);
                std::cout<<"tail,"<<df<<","<<p<<","<<x<<","<<law.cdf(x)<<","<<law.survival(x)<<"\n";
                last=x;
            }
        }
        sample.rows.clear();
        for(unsigned i=0;i<100000;++i)sample.rows.push_back({i+1,{DatasetCell::Finite(i%2?1:-1)}});
        auto large=Research::Evaluate(Statistics::Input({b.dataset,L"Test",1,sample,{}}),h);
        assert(large.count==100000&&large.df==99999);
        std::cout<<"inference,99999,"<<large.statistic<<","<<large.p<<","<<large.central.lower<<","<<large.central.upper<<"\n";
        return 0;
    }
    sample.rows.clear();
    for(unsigned i=0;i<40;++i)sample.rows.push_back({i+1,{DatasetCell::Finite(i%2)}});
    h.method=Test::ProportionScore;h.nullValue=.5;
    auto score=Research::Evaluate(Statistics::Input({b.dataset,L"Test",1,sample,{}}),h);
    near("scoreP",score.p,1);
    h.weight=Weight::Sampling;
    rejects([&]{Research::Evaluate(input,h);});
    if(argc==1)return 0;
    std::ifstream stream(argv[1],std::ios::binary);
    std::string bytes{std::istreambuf_iterator<char>(stream),{}};
    auto parsed=DataImport::ParseDelimitedText(bytes);
    auto data=DataImport::BuildTypedDataset(parsed.table,{DataImport::HeaderMode::FirstRowHeader});
    assert(data.Succeeded()&&data.dataset.rows.size()==100000);
    Application::DatasetRegistry registry;
    assert(registry.Create({b.dataset,L"Benchmark",1,std::move(data.dataset),{}}).Succeeded());
    auto snapshot=*registry.Capture(b.dataset);
    const auto& cols=snapshot.Dataset().columns;
    f.revision=snapshot.Revision();f.missing=Statistics::Missing::Exclude;
    f.arguments[0]={cols.at(6).id};f.arguments[1]={cols.at(5).id};
    EditorStateSession bench;
    assert(bench.CommitDatasetRegistry(registry,{}).Applied());
    for(int run=0;run<4;++run){
        Definition task{"BMI",f,b.dataset,"body.mass","BMI"};
        task.update=Statistics::Update::Live;
        auto preview=Preview::Prepare(bench.Datasets(),task).get();
        // Local caller, no external model. Only the first iteration includes the research flow.
        if(!run){
            auto describe=[&](std::string column){
                auto& src=*bench.Datasets().Resolve(b.dataset);
                Statistics::Specification spec{"mock.summary","describe",b.dataset,src.revision,1,
                    Statistics::Descriptive{{column}},Statistics::Missing::Exclude};
                auto result=Statistics::Run(spec,Statistics::Input(src));
                assert(result.Ok()&&result.table.IsValid());
                std::cerr<<"caller,describe,"<<column<<","<<src.revision<<std::endl;
            };
            assert(preview.apply(bench,false).code==Code::Denied);
            assert(bench.Datasets()==registry);
            describe(cols.at(6).id);
            std::stop_source abort;
            auto cancelledBMI=Preview::Prepare(bench.Datasets(),task,abort.get_token()).get();
            abort.request_stop();
            assert(cancelledBMI.apply(bench,true).code==Code::Cancelled);
            assert(bench.Datasets()==registry);
            auto old=Preview::Prepare(bench.Datasets(),task).get();
            assert(preview.apply(bench,true).code==Code::Applied);
            assert(old.apply(bench,true).code==Code::Stale);
            describe("body.mass");
            DatasetChartMapping xy;xy.mode=DatasetChartMappingMode::Explicit;
            xy.xColumnId=cols[5].id;xy.yColumnId="body.mass";
            assert(ResolveDatasetChartView(bench.Datasets().Resolve(b.dataset)->dataset,xy).IsReady());
            DashboardState page;page.layout=DashboardLayout::Research;
            page.cards.push_back({"mock.chart",0,true,L"BMI",bench.State(),xy});
            auto refs=bench.DatasetBindings();refs.dashboardCards["mock.chart"]=b.dataset;
            assert(bench.CommitDocument(bench.State(),bench.DatasetChart(),page,bench.Datasets(),refs).Applied());
            // Only the view changes. Compare complete official analysis tables, not display strings.
            auto statistics=[&]{
                const auto& input=*bench.Datasets().Resolve(b.dataset);
                Statistics::Specification spec{"range.summary","describe",b.dataset,input.revision,1,
                    Statistics::Descriptive{{"body.mass"}},Statistics::Missing::Exclude};
                auto output=Statistics::Run(spec,Statistics::Input(input));
                assert(output.Ok()&&output.table.IsValid());
                return output.table;
            };
            auto original=statistics();
            auto sourceBefore=bench.Datasets();
            refs.probes.ranges.push_back({{"card:mock.chart",b.dataset.value,cols[5].id,"body.mass","scatter"},160,180,18,25});
            assert(bench.CommitDocument(bench.State(),bench.DatasetChart(),page,bench.Datasets(),refs).Applied());
            assert(bench.Datasets()==sourceBefore&&statistics()==original);
            assert(bench.Undo()&&bench.DatasetBindings().probes.ranges.empty());
            assert(bench.Redo()&&bench.DatasetBindings().probes.ranges==refs.probes.ranges);
            assert(bench.Undo()&&bench.Datasets()==sourceBefore);
            std::cerr<<"viewport,source+summary+history,ok"<<std::endl;
            assert(bench.Undo()&&!bench.Dashboard()&&bench.Redo()&&bench.Dashboard());
            assert(bench.Undo()&&bench.Undo()&&bench.Datasets()==registry);
            std::cerr<<"caller,denied,cancelled,stale,BMI,projection,board,undo,redo,restored"<<std::endl;
            preview=Preview::Prepare(bench.Datasets(),task).get();
        }
        auto report=preview.apply(bench,true);
        assert(report.code==Code::Applied);
        auto edit=bench.Datasets();
        auto rows=edit.Resolve(b.dataset)->dataset;
        rows.rows[0].cells[6]=DatasetCell::Finite(81);
        auto start=std::chrono::steady_clock::now();
        assert(edit.Replace(b.dataset,f.revision+1,std::move(rows)).Succeeded());
        double liveMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        assert(std::abs(edit.Resolve(b.dataset)->dataset.rows[0].cells.back().value-81/(1.7062*1.7062))<1e-12);
        DatasetChartMapping mapping;mapping.mode=DatasetChartMappingMode::Explicit;
        mapping.xColumnId=cols[5].id;mapping.yColumnId="body.mass";
        start=std::chrono::steady_clock::now();
        auto projected=ResolveDatasetChartView(edit.Resolve(b.dataset)->dataset,mapping);
        double projectionMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        assert(projected.IsReady());
        std::cerr<<"transaction,"<<run<<","<<report.parseMs<<","<<report.queueMs<<","<<report.evaluateMs
            <<","<<report.stageMs<<","<<report.commitMs<<","<<liveMs<<","<<projectionMs<<std::endl;
        assert(bench.Undo());
    }
    for(int k=0;k<2;++k){
        if(k){
            f.expression=L"(x-y)/z";
            f.arguments[1]={cols[6].id,Operation::Mean};f.arguments[2]={cols[6].id,Operation::PopulationSD};
        }
        Plan plan(f);
        for(int i=0;i<6;++i){
            auto start=std::chrono::steady_clock::now();
            auto output=plan.submit(snapshot).get();
            auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            assert(output.values.size()==100000&&!output.values[30]&&output.aggregateColumns==size_t(k));
            if(!k)assert(std::abs(*output.values[0]-84.5/(1.7062*1.7062))<1e-12);
            std::cerr<<(k?"standardize":"bmi")<<","<<i<<","<<ms<<","<<output.aggregateColumns<<std::endl;
        }
    }
}
