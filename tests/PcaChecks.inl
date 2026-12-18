static void CheckComponents(bool dump){
    using namespace Statistics::Multivariate;
    for(std::string scenario:{"base","wide","constant","tied","collinear","extreme","offset"}){
        auto d=Data({"x","y","z"});
        int size=scenario=="wide"?3:9;
        for(int i=0;i<size;i++){
            double a=i-4,b=i*i%7,c=i%3;
            if(scenario=="tied"){a=i==0?1:i==1?-1:0;b=i==2?1:i==3?-1:0;c=i==4?1:i==5?-1:0;}
            if(scenario=="constant")b=1;
            if(scenario=="collinear")b=3*a;
            if(scenario=="extreme"){a*=1e140;b*=1e-130;}
            if(scenario=="offset")a+=1e15;
            d.rows.push_back({uint64_t(i)+9007199254740993ULL,{C::Finite(a),C::Finite(b),
                scenario=="base"&&i==2?C::Missing():C::Finite(c)}});
        }
        for(std::string method:{"pca.cov","pca.cor"}){
            Specification req{"h9.test",method,source,1,12,Descriptive{{"x","y","z"}},Missing::Exclude};
            auto snap=Snapshot(d);
            auto fit=Run(req,snap);
            if(scenario=="constant"&&method=="pca.cor"){assert(!fit.Ok());continue;}
            if(!fit.Ok())throw std::runtime_error(scenario+" "+fit.error);
            auto& scores=std::get<Matrix>(fit.outputs.at("scores"));
            auto& v=std::get<Matrix>(fit.outputs.at("loadings"));
            auto& ids=std::get<Matrix>(fit.outputs.at("row.hi.lo"));
            auto& center=std::get<Column>(fit.outputs.at("center"));
            auto& scale=std::get<Column>(fit.outputs.at("scale"));
            assert(scores.rows==size-(scenario=="base")&&scores.columns<=3);
            if(scenario=="wide"||scenario=="constant"||scenario=="collinear")assert(scores.columns==2);
            if(scenario=="offset")assert(!fit.warnings.empty());
            if(dump)std::cout<<"case,"<<scenario<<","<<method<<","<<scores.rows<<","<<scores.columns<<"\n";
            for(size_t i=0;i<scores.rows;++i){
                size_t row=i+(scenario=="base"&&i>=2);
                assert(((uint64_t(ids.values[2*i])<<32)|uint64_t(ids.values[2*i+1]))==d.rows[row].stableId);
                auto restored=Reconstruct(scores,v,center,scale,i,scores.columns);
                for(size_t j=0;j<3;++j){
                    double x=d.rows[row].cells[j].value;
                    if(scenario!="extreme"||method=="pca.cor")assert(std::abs(restored[j]-x)<=1e-11*scale[j]+1e-13*std::abs(x));
                    if(dump)std::cout<<"x,"<<std::setprecision(17)<<x<<","<<restored[j]<<"\n";
                }
            }
            if(dump){
                for(auto& row:fit.table.rows)std::cout<<"eig,"<<row.cells[1].value<<","<<row.cells[2].value<<","<<row.cells[3].value<<"\n";
                for(auto y:v.values)std::cout<<"v,"<<y<<"\n";
                for(auto y:scores.values)std::cout<<"t,"<<y<<"\n";
            }
            if(scenario=="base"){
                DatasetRegistry reg;assert(reg.Create({source,L"Sample",1,d,{}}).Succeeded());
                assert(Publish(reg,fit,12).Succeeded());RoundTrip(reg,req,fit);
                assert(!fit.Current(reg,13));
                auto savedRow=Wait(SubmitPcaDataset(*reg.Resolve({req.id}),PcaOutput::Scores,{"score.copy"}));
                assert(savedRow->Ok()&&savedRow->table.rows[2].stableId==d.rows[3].stableId);
                const auto& derived=savedRow->table;
                auto pairs=Application::PlanPairs(derived).Page(0,1);
                assert(pairs.size()==1);
                EditorStateSession::DatasetChartState chart;
                chart.mapping.mode=DatasetChartMappingMode::Explicit;
                chart.mapping.xColumnId=derived.columns[pairs.front().first].id;
                chart.mapping.yColumnId=derived.columns[pairs.front().second].id;
                assert(chart.mapping.xColumnId=="PC1"&&chart.mapping.yColumnId=="PC2");
                auto projected=ResolveDatasetChartView(derived,chart.mapping);
                assert(projected.IsReady()&&projected.categories.size()==scores.rows);
                std::vector<Research::Point> points;
                for(size_t j=0;j<scores.rows;++j){
                    auto& value=projected.series.at(0).alignedValues.at(j);
                    assert(value.sourceRowId==derived.rows[j].stableId);
                    points.push_back({projected.categories[j].numericX.value(),value.value});
                }
                auto hits=Research::Query(points,scores.values[2*scores.columns],false,false);
                assert(!hits.empty()&&hits.front().origin==Research::Origin::Original);
                Near(hits.front().y,scores.values[2*scores.columns+1]);
                Job job;
                auto weights=PcaDataset(fit,PcaOutput::Loadings,{"weights"},job);
                assert(weights.Ok()&&weights.table.rows[1].cells[0].textValue=="y");
                auto reconstruction=PcaDataset(fit,PcaOutput::Reconstruction,{"rebuilt"},job);
                assert(reconstruction.Ok());
                assert(fit.table.sourceId==req.id && fit.table.lineage.at(0).sourceDatasetId==source.value);
                for(const TypedDataset* table:std::array<const TypedDataset*,3>{&derived,&weights.table,&reconstruction.table}){
                    assert(table->lineage.at(0).sourceDatasetId==source.value);
                    assert(table->lineage.at(0).transformationId.ends_with(".rev"+std::to_string(req.revision)));
                    assert(table->lineage.at(1).sourceDatasetId==req.id);
                }
                Near(reconstruction.table.rows[2].cells[0].value,d.rows[3].cells[0].value);
                assert(!PcaDataset(fit,PcaOutput::Scores,source,job).Ok());
                job.Cancel();assert(PcaDataset(fit,PcaOutput::Scores,{"cancel"},job).cancelled);
                auto altered=d;altered.rows[0].cells[0]=C::Finite(300);
                assert(reg.Replace(source,1,altered).Succeeded());
                assert(!fit.Current(reg,12)&&!Publish(reg,fit,12).Succeeded());
                req.missing=Missing::Fail;assert(!Run(req,snap).Ok());req.missing=Missing::Exclude;
                std::get<Descriptive>(req.parameters).components=1;
                auto saved=Wait(Submit(req,snap));
                assert(saved->Ok()&&std::get<Matrix>(saved->outputs.at("scores")).columns==1);
                Job cancelled;cancelled.Cancel();assert(Run(req,snap,&cancelled).cancelled);
            }
        }
    }
}
static void ComponentTiming(bool reference){
    using namespace Statistics::Multivariate;
    using Clock=std::chrono::steady_clock;
    std::cout<<"n,p,repeat,prepare_ms,svd_ms,run_ms,rank\n";
    for(auto [n,p]:{std::pair{1000,5},{10000,12},{100000,12},{100000,32}}){
        auto d=Data({});Descriptive opt;
        for(int j=0;j<p;++j){
            auto key="x"+std::to_string(j);
            d.columns.push_back({key,key,DatasetColumnRole::Value,DatasetValueType::Numeric});
            opt.measures.push_back(key);
        }
        uint32_t seed=17;
        for(int i=0;i<n;++i){
            DatasetRow row;row.stableId=i+1;row.cells.reserve(p);
            for(int j=0;j<p;++j){
                seed=seed*1664525u+1013904223u;row.cells.push_back(C::Finite(double(seed)/4294967296.));
            }
            d.rows.push_back(std::move(row));
        }
        auto snap=Snapshot(d);
        Specification req{"large","pca.cor",source,1,1,opt,Missing::Fail};
        for(int j=0;j<(reference?1:4);++j){
            auto start=Clock::now();
            auto sample=Prepare(d,opt.measures,Missing::Fail,true,[](double){});
            auto prep=Clock::now();
            auto decomp=Decompose(sample.x,[](double){});
            auto split=Clock::now();
            auto result=Run(req,snap);
            auto stop=Clock::now();
            assert(result.Ok()&&std::get<double>(result.outputs.at("rank"))==p);
            if(reference){
                auto& scores=std::get<Matrix>(result.outputs.at("scores"));
                std::cout<<"large,"<<n<<","<<p<<std::setprecision(17)<<"\n";
                for(auto& row:result.table.rows)std::cout<<"e,"<<row.cells[1].value<<"\n";
                for(auto y:std::get<Matrix>(result.outputs.at("loadings")).values)std::cout<<"v,"<<y<<"\n";
                for(int row:{0,n/2,n-1})for(int l=0;l<p;++l)std::cout<<"t,"<<scores.values[row*p+l]<<"\n";
                continue;
            }
            auto ms=[](auto duration){return std::chrono::duration<double,std::milli>(duration).count();};
            std::cout<<n<<","<<p<<","<<j<<","<<ms(prep-start)<<","<<ms(split-prep)<<","<<ms(stop-split)<<","<<p<<std::endl;
        }
    }
}

static void LargePcaProject(){
    auto d=Data({});Descriptive opt;
    for(int i=0;i<32;++i){
        auto name="V"+std::to_string(i);opt.measures.push_back(name);
        d.columns.push_back({name,name,DatasetColumnRole::Value,DatasetValueType::Int64});
    }
    uint32_t seed=17;
    for(int i=0;i<100000;++i){
        DatasetRow row;row.stableId=i+1;row.cells.reserve(32);
        for(int j=0;j<32;++j){seed=1664525u*seed+1013904223u;row.cells.push_back(C::Integer(seed));}
        d.rows.push_back(std::move(row));
    }
    DatasetRegistry reg;assert(reg.Create({source,L"Large",1,d,{}}).Succeeded());
    Specification req{"large.analysis","pca.cor",source,1,12,opt,Missing::Fail};
    auto snapshot=reg.Capture(source);
    auto cancelled=Submit(req,*snapshot);assert(cancelled);
    while(!cancelled->completed.load()&&cancelled->progress<20)std::this_thread::sleep_for(std::chrono::milliseconds(1));
    auto start=std::chrono::steady_clock::now();
    cancelled->Cancel();auto halted=Wait(cancelled);assert(halted->cancelled&&halted->outputs.empty());
    std::cout<<"cancel_observed_ms,"<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<std::endl;
    auto fit=Wait(Submit(req,*snapshot));assert(fit->Ok());
    assert(Publish(reg,*fit,12).Succeeded());
    auto begin=std::chrono::steady_clock::now();
    RoundTrip(reg,req,*fit);
    std::cout<<"round_trip_scores,3200000,"<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()<<std::endl;
    auto scores=Wait(SubmitPcaDataset(*reg.Resolve({req.id}),PcaOutput::Scores,{"scores"}));
    assert(scores->Ok()&&scores->table.rows.size()==100000&&scores->table.rows.back().stableId==100000);
    auto& values=std::get<Matrix>(fit->outputs.at("scores")).values;
    for(size_t i=0;i<100000;++i)for(size_t j=0;j<32;++j)
        assert(scores->table.rows[i].cells[j].value==values[i*32+j]);
    assert(reg.Create({{"scores"},L"Saved scores",1,scores->table,{}}).Succeeded());
    for(int run=0;run<4;++run){
        auto t=std::chrono::steady_clock::now();
        RoundTrip(reg,req,*fit);
        std::cout<<"cycle,"<<run<<","<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()<<std::endl;
    }
    std::cout<<"scores_exact,"<<values.size()<<std::endl;
}
