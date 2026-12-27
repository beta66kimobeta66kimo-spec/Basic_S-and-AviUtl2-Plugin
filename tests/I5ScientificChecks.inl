// SPDX-License-Identifier: GPL-3.0-only
void checkI5(){
    using namespace ScientificData::Calculus;
    using namespace DataModel;
    auto start=Clock::now();
    {
        using namespace ScientificData::Models;
        TypedDataset grid;grid.sourceId="obs";
        grid.columns={{"x","X"},{"y","Y"},{"t","Time"},{"v","Value"}};
        for(double t:{1.,.1,0.,.5})for(int i=8;i>=0;--i){
            double x=(i%3)*.5,y=(i/3)*.5;
            grid.rows.push_back({grid.rows.size()+1,{DatasetCell::Finite(x),DatasetCell::Finite(y),
                DatasetCell::Finite(t),DatasetCell::Finite(t+2*x+3*y)}});
        }
        Application::DatasetRecord source{{"obs"},L"Field",5,grid,{}};
        {
            auto schema=grid;
            verify(checkResearchShape(schema,ResearchShape::Grid)==MappingCheck::Confirm);
            schema.columns[0].valueType=DatasetValueType::Int64;
            schema.columns[3].valueType=DatasetValueType::Textual;
            verify(checkResearchShape(schema,ResearchShape::Grid)==MappingCheck::Columns);
            verify(checkResearchShape(schema,ResearchShape::XYZ)==MappingCheck::Confirm);
            schema.columns[0].unit="m";schema.columns[1].unit="s";schema.columns[2].unit="K";
            verify(checkResearchShape(schema,ResearchShape::DualTime)==MappingCheck::Units);
            schema.columns[2].unit="m";
            verify(checkResearchShape(schema,ResearchShape::DualTime)==MappingCheck::Confirm);
            schema.rows.resize(3);
            verify(checkResearchShape(schema,ResearchShape::Wave)==MappingCheck::Rows);
            verify(checkResearchShape(schema,ResearchShape::StaticGrid)==MappingCheck::Rows);
            verify(checkResearchShape(schema,ResearchShape::Time)==MappingCheck::Confirm);
        }
        {
            auto two=source;
            two.dataset.rows.resize(3);
            for(size_t j=0;j<3;j++)two.dataset.rows[j].cells[2]=DatasetCell::Finite(j==0?0.:(j==1?.1:1.));
            PairBinding b{PairTool::Cursor,"t","x"};
            b.secondSeries="y";
            auto pair=pairSnapshot(two,b,"pair");
            verify(pair.columns.size()==3&&pair.rows[1].stableId==two.dataset.rows[1].stableId&&
                pair.rows[1].cells[2].value==two.dataset.rows[1].cells[1].value);
            Application::DatasetRecord savedPair{{"pair"},L"Two",1,pair,{}};
            verify(Application::SnapshotHistory::describe(savedPair).replay==581);
            two.dataset.columns[1].unit="m";
            bool rejected=false;
            try{pairSnapshot(two,b,"bad");}catch(const std::exception&){rejected=true;}
            verify(rejected);
        }
        auto run=[&](){return observations(source,{"x","y","t","v"},true,true,"result");};
        auto result=run();
        {
            namespace R=Application::SnapshotHistory;
            Application::DatasetRegistry db;
            verify(db.Create(source).Succeeded());
            Application::DatasetRecord saved{{"result"},L"Saved",1,result,{}};
            auto ref=R::describe(saved);
            verify(ref.replay==566&&ref.columns==std::vector<std::string>({"x","y","t","v"}));
            verify(R::status(db,saved,ref)==R::State::Current);
            {
                auto mid=saved,leaf=saved;
                leaf.id.value=leaf.dataset.sourceId="leaf";
                auto& line=leaf.dataset.lineage.front();
                line.sourceDatasetId=mid.id.value;
                line.transformationId="Time.Cursor.v1@1/1:X/1:Y";
                auto check=[&](R::State expected){
                    Application::DatasetRegistry chain;
                    verify(chain.Create(source).Succeeded()&&chain.Create(mid).Succeeded());
                    verify(R::status(chain,leaf,R::describe(leaf))==expected);
                };
                check(R::State::Current);
                auto& up=mid.dataset.lineage.front();
                up.transformationId="Time.Cursor.v1@4/1:x/1:y";
                check(R::State::Upstream);
                line.transformationId="Time.Cursor.v1@2/1:X/1:Y";
                check(R::State::Upstream); // direct drift cannot mask a changed ancestor
                up.sourceDatasetId="missing";
                check(R::State::Missing);
                up.sourceDatasetId="leaf";
                check(R::State::Cycle);
                up.transformationId="future.v2";
                check(R::State::Unknown);
            }
            ref.revision=4;verify(R::status(db,saved,ref)==R::State::Changed);
            ref.source.value="gone";verify(R::status(db,saved,ref)==R::State::Missing);
            saved.dataset.lineage.front().transformationId="Time.Cursor.v1@5/3:t/a/1:v";
            verify(R::describe(saved).columns.front()=="t/a");
            saved.dataset.lineage.front().transformationId+=";unknown";
            verify(!R::describe(saved).replay);
            saved.dataset.lineage.front().transformationId="Frames.Grid.v1@5/18446744073709551615:x";
            verify(!R::describe(saved).replay);
            std::stop_source stop;stop.request_stop();bool stopped=false;
            try{observations(source,{"x","y","t","v"},true,true,"cancel",stop.get_token());}
            catch(const std::runtime_error&){stopped=true;}
            verify(stopped&&db.Records().size()==1);
        }
        verify(result.rows.size()==9&&observationAt(result,2,.49).time==.1);
        verify(observationAt(result,2,.5).column==4&&observationAt(result,2,1).column==5);
        verify(std::abs(result.rows[4].cells[3].value-2.6)<1e-12);
        auto reject=[&](){try{run();}catch(const std::exception&){return true;}return false;};
        source.dataset.rows.back().cells[3]=DatasetCell::Missing();verify(reject());
        source.dataset.rows.back()=grid.rows.front();verify(reject());
        source.dataset.rows.resize(35);verify(reject());
    }
    auto expectClose=[](const char* label,double got,double expected,double tol=1e-11){
        std::cout<<std::setprecision(16)<<label<<" "<<got<<" expected "<<expected<<" abs "<<std::abs(got-expected)<<" tolerance "<<tol<<std::endl;
        verify(std::abs(got-expected)<=tol);
    };
    TypedDataset d;d.sourceId="tp";
    d.columns={{"deg","Temperature"},{"p","Pressure"}};
    for(int i=0;i<3;i++){
        DatasetRow r;r.stableId=10+i;
        r.cells={DatasetCell::Finite(i*10.),DatasetCell::Finite(i+1.)};
        d.rows.push_back(r);
    }
    Application::DatasetRecord rec{{"tp"},L"Test",3,d,{}};
    {
        auto run=[&](Experiment mode,std::array<std::wstring,3> f,std::wstring params){
            return experiment(rec,{mode,f,params},"result");
        };
        auto heat=run(Experiment::Heat,{L"1",L"2"},L"8 10 0.001 1 1 0");
        verify(heat.rows.size()==64&&heat.columns.size()==6&&heat.lineage.size()==1);
        verify(heat.lineage[0].transformationId.starts_with("PDE.Heat.v1@3/"));
        verify(KineticChart::kind(heat)==6);
        auto movie=run(Experiment::Heat,{L"1",L"2"},L"8 10 0.001 1 1 0 3 2 0");
        auto seek=[&](double t){return Numerical::Cartesian::selectTime(movie.columns,t);};
        verify(movie.columns.size()==9&&seek(0).column==3&&seek(.31).column==6&&seek(.99).column==8&&seek(1).column==2&&seek(.5).fixed);
        verify(std::abs(movie.rows[0].cells[seek(.61).column].value-1.012)<1e-10);
        movie.columns[6].id="fixed.5.10";
        bool refused=false;try{seek(.5);}catch(const std::exception&){refused=true;}verify(refused);
        for(auto& row:heat.rows)verify(std::abs(row.cells[2].value-1.02)<1e-12);
        auto a=run(Experiment::SumTerms,{L"y/2",L"z"} ,L"20 2 0 2");
        expectClose("SeriesResidual",a.rows.back().cells[4].value,std::ldexp(1.,-19));
        auto polynomial=run(Experiment::Polynomial,{L"sin(x)",L"0 1 0 -0.16666666666666666"},L"-1 1 3 0");
        auto harmonic=run(Experiment::Harmonics,{L"sin(x)",L"0 0 1"},L"-1 1 3 0");
        expectClose("TaylorGrid",polynomial.rows[2].cells[1].value,5./6);
        expectClose("FourierGrid",harmonic.rows[2].cells[1].value,std::sin(1.));
        auto trace=KineticChart::make(a);
        std::vector<uint32_t> pixels;std::vector<KineticChart::Hit> hits;
        KineticChart::render(trace,600,400,false,false,pixels,&hits,.5);
        verify(hits.size()==20&&hits[9].s==9&&hits.back().v==2&&hits.back().trace==4);
        hits.clear();KineticChart::render(trace,600,400,false,false,pixels,&hits,1.);
        verify(hits.size()==40&&hits[19].s==19);
        auto q=run(Experiment::Vector2,{L"-y",L"x"},L"-1 1 3 0.01 0");
        verify(q.rows.size()==9);expectClose("PlanarCurl",q.rows[4].cells[6].value,2);
        auto v3=run(Experiment::Scalar3,{L"x*x+y*y+z*z"},L"-1 1 3 0.125 0");
        expectClose("GridLaplacian",v3.rows[13].cells[7].value,6);
        auto line=run(Experiment::Stream,{L"-y",L"x",L"0"},L"1 0 0 0.01 100 0");
        expectClose("OrbitX",line.rows.back().cells[0].value,std::cos(1.),1e-9);
        auto box=run(Experiment::Volume,{L"x+y+z"},L"0 1 8 0");
        expectClose("BoxIntegral",box.rows[0].cells[1].value,1.5);
        auto flux=run(Experiment::Flux,{L"x",L"y",L"z"},L"0 1 16 0");
        auto surface=run(Experiment::Area,{L"2"},L"0 1 16 0");
        auto circulation=run(Experiment::Circulation,{L"-y",L"x"},L"0 1 16 0");
        expectClose("CubeFlux",flux.rows[0].cells[1].value,3);
        expectClose("GreenStokes",circulation.rows[0].cells[1].value,surface.rows[0].cells[1].value);
        expectClose("Patch",surface.rows[0].cells[1].value,2);
        std::stop_source cancel;cancel.request_stop();bool stopped=false;
        try{experiment(rec,{},"out",cancel.get_token());}catch(const std::exception&){stopped=true;}verify(stopped);
    }
    Models::PhaseBinding b{"deg","p","","C","kPa",true};
    auto phase=Models::phaseSnapshot(rec,b,"out");
    auto chart=KineticChart::make(phase);
    expectClose("T",chart.xmin,273.15);expectClose("log P",chart.ymin,3);
    expectClose("raw P",chart.groups[0].observed.back().raw,3000);
    verify(chart.groups[0].observed.back().row==12&&chart.recipe.starts_with("Phase.TP.v1@3"));
    {
        auto water=rec;auto& data=water.dataset;
        data.columns.push_back({"phase","PhaseBoundary",DatasetColumnRole::Value,DatasetValueType::Textual});
        data.rows.clear();
        for(int i=0;i<9;++i){
            DatasetRow row;row.stableId=100+i;
            row.cells={DatasetCell::Finite(i),DatasetCell::Finite(i<6?1:10),
                DatasetCell::Text(std::string(1,char('A'+i%3)))};
            data.rows.push_back(row);
        }
        bool blocked=false;
        try{Models::phaseSnapshot(water,b,"unsafe");}catch(const std::exception&){blocked=true;}
        verify(blocked);
        auto mapped=b;mapped.group="phase";
        auto make=[&]{return KineticChart::make(Models::phaseSnapshot(water,mapped,"valid"));};
        auto plot=make();verify(plot.groups.size()==3);
        for(int g=0;g<3;++g){
            auto& group=plot.groups[g];verify(group.label==std::wstring(1,wchar_t('A'+g))&&group.fitted.size()==3);
            for(int i=0;i<3;++i)verify(group.fitted[i].row==100+3*i+g);
        }
        for(bool log:{true,false}){
            KineticChart::AxisScale axis{log};
            for(double raw:{.1,1.,611.657,22064000.})verify(std::abs(axis.inverse(axis.map(raw))/raw-1)<1e-13);
        }
        mapped.roles=true;
        for(int i=0;i<9;++i)data.rows[i].cells[2]=DatasetCell::Text(i%3==0?"Region:A":i%3==1?"Point:B":"Path:C");
        auto roles=make();verify(roles.groups[1].point&&roles.groups[2].path);
        verify(KineticChart::regionAt(roles,276.15,1500)==L"Region:A"&&KineticChart::regionAt(roles,280.,1500).empty());
    }
    rec.dataset.rows[0].cells[1]=DatasetCell::Finite(0);
    bool rejected=false;try{Models::phaseSnapshot(rec,b,"zero");}catch(const std::exception&){rejected=true;}verify(rejected);
    b.logPressure=false;expectClose("linear P",KineticChart::make(Models::phaseSnapshot(rec,b,"linear")).ymin,0);
    expectClose("geometric",series([](size_t,double prev){return prev/2;},2,20).terms.back().partial,2-std::ldexp(1.,-19));
    expectClose("product",series([](size_t i,double){return double(i+1);},1,5,true).terms.back().partial,120);
    auto s=taylor({0,1,0,-1./6,0,1./120,0,-1./5040},0,.5);
    expectClose("sin Taylor",s.terms.back().partial,std::sin(.5),5.4e-9);
    expectClose("Fourier",fourier(0,{{0,1}},std::numbers::pi/2).terms.back().partial,1);
    auto f=expression(L"x*x+y*y+z*z");
    Vec x{1,2,3},h{.125,.125,.125};
    auto j=jet(f,x,h);expectClose("laplacian",j.laplacian,6);
    expectClose("differential",j.differential({1,1,1}),12);
    expectClose("Hxy",jet(expression(L"x*y"),x,h).hessian[0][1],1);
    auto v=flow([](Vec p){return Vec{p[0]*p[0],p[1]*p[1],p[2]*p[2]};},x,h);
    expectClose("Jzz",v.jacobian[2][2],6);expectClose("div",v.divergence,12);
    auto swirl=[](Vec p){return Vec{-p[1],p[0],0};};
    expectClose("curl",flow(swirl,x,h).curl[2],2);
    auto curve=streamline(swirl,{1,0,0},2*std::numbers::pi/1000,1000);
    expectClose("orbit",std::hypot(curve.back()[0]-1,curve.back()[1]),0,1e-10);
    expectClose("cube",integrate(f,{},{1,1,1},{100,100,100},3),1,2.51e-5);
    Scientific3D::Geometry::ImageGrid grid;grid.size={3,3,3};grid.extent={-1,1,-1,1,-1,1};grid.spacing=h;
    auto field=sampleGrid(grid,"example","grad(x*x+y*y+z*z)","m","m",3,[&](Vec p){return jet(f,p,h).gradient;});
    verify(field.points.size()==27);expectClose("field",field.fields[0].values.back(),.25);
    auto pair=[&](Models::PairTool op){return Models::pairSnapshot(rec,{op,"deg","p"},"pair");};
    expectClose("partial",pair(Models::PairTool::Partial).rows.back().cells[1].value,5);
    expectClose("derivative",pair(Models::PairTool::Derivative).rows[1].cells[1].value,.15);
    expectClose("trapezoid",pair(Models::PairTool::Integral).rows.back().cells[1].value,35);
    expectClose("agreement",pair(Models::PairTool::Agreement).rows.back().cells[1].value,17);
    rec.dataset.rows.clear();
    std::vector<double> sine;
    for(int i=0;i<1024;++i){
        double value=2*std::sin(2*std::numbers::pi*32*i/1024);
        sine.push_back(value);DatasetRow row;row.stableId=i+5;
        row.cells={DatasetCell::Finite(i/1024.),DatasetCell::Finite(value)};rec.dataset.rows.push_back(row);
    }
    for(auto op:{Models::PairTool::Reveal,Models::PairTool::Cursor,Models::PairTool::Window}){
        auto t=pair(op);
        verify(t.rows.size()==1024&&t.rows[73].stableId==rec.dataset.rows[73].stableId);
        verify(t.rows[73].cells[1].value==sine[73]&&KineticChart::kind(t)==10);
    }
    auto spec=pair(Models::PairTool::Spectrum);
    {
        auto observed=rec;
        observed.dataset.columns[0].unit="s";
        for(auto& row:observed.dataset.rows)
            row.cells[1]=DatasetCell::Finite(3*std::exp(-2*row.cells[0].value));
        auto fit=Models::pairSnapshot(observed,{Models::PairTool::ExponentialFit,"deg","p"},"fit");
        auto& mid=fit.rows.at(512).cells;
        verify(std::abs(mid[4].value+2)<1e-11 && mid[6].value<1e-11);
        verify(std::abs(mid[5].value-1.5/std::exp(1.))<1e-11);
        verify(fit.rows[512].stableId==observed.dataset.rows[512].stableId);
        for(size_t i=0;i<9;i++){
            auto& row=observed.dataset.rows[i];
            row.cells[0]=DatasetCell::Finite(i*.25);
            row.cells[1]=DatasetCell::Finite(3*std::exp(-.5*i)+.003*(i%2));
        }
        observed.dataset.rows.resize(9);
        auto noisy=Models::pairSnapshot(observed,{Models::PairTool::ExponentialFit,"deg","p"},"fit");
        std::cout<<"LogFit"<<std::setprecision(17);
        for(auto col:{2,3,4,5,6,7})std::cout<<","<<noisy.rows[3].cells[col].value;
        std::cout<<std::endl;
        {
            using namespace Models;
            auto quadratic=[](double t){return RootSample{t*t-2,2*t};};
            for(bool useNewton:{false,true}){
                auto result=bracketRoot(quadratic,0,2,1e-12,1e-11,100,{},useNewton);
                verify(std::abs(result.x-std::sqrt(2.))<1e-12);
            }
            auto fails=[&](auto fn){bool failed=false;try{fn();}catch(const std::exception&){failed=true;}verify(failed);};
            fails([&]{bracketRoot(quadratic,2,3,1e-12,1e-12,20);});
            fails([&]{bracketRoot(quadratic,0,2,1e-12,1e-12,1);});
            fails([&]{bracketRoot([](double x){return RootSample{x<0?-1.:1.,0};},-1,1,1e-10,1e-8,100);});
            std::stop_source stop;stop.request_stop();
            fails([&]{bracketRoot(quadratic,0,2,1e-12,1e-12,100,stop.get_token());});
            auto sample=observed;
            sample.dataset.columns.push_back({"precision","Relative precision"});
            for(size_t i=0;i<9;++i)sample.dataset.rows[i].cells.push_back(DatasetCell::Finite(i+1));
            for(auto mode:{PairTool::CompareResponse,PairTool::ErrorGrid}){
                bool grid=mode==PairTool::ErrorGrid;
                PairBinding b{mode,"deg","p"};
                auto out=pairSnapshot(sample,b,"comparison");
                verify(out.rows.size()==(grid?625:9)&&out.columns.size()==(grid?3:10));
                Application::DatasetRecord saved{{"comparison"},L"Compare",1,out,{}};
                auto ref=Application::SnapshotHistory::describe(saved);
                verify(ref.replay==(grid?586:585)&&ref.columns.size()==2);
                if(!grid)verify(out.rows[5].stableId==sample.dataset.rows[5].stableId);
                std::cout<<(grid?"GridRMSE":"CompareRaw")<<std::setprecision(17);
                for(const auto& row:out.rows)for(const auto& cell:row.cells)std::cout<<","<<cell.value;
                std::cout<<"\n";
                fails([&]{pairSnapshot(sample,b,"cancelled",stop.get_token());});
                b.weightColumn="precision";
                fails([&]{pairSnapshot(sample,b,"mixed");});
            }
            for(bool weighted:{false,true}){
                PairBinding binding{weighted?PairTool::WeightedExponential:PairTool::RawExponential,"deg","p"};
                if(weighted)binding.weightColumn="precision";
                auto out=pairSnapshot(sample,binding,"raw");
                Application::DatasetRecord saved{{"raw"},L"Raw",1,out,{}};
                auto ref=Application::SnapshotHistory::describe(saved);
                verify(ref.replay==(weighted?584:583)&&ref.columns.size()==(weighted?3:2));
                verify(out.rows[3].stableId==sample.dataset.rows[3].stableId);
                std::cout<<(weighted?"WeightedFit":"RawFit")<<std::setprecision(17);
                for(auto col:{2,3,4,5,6,7})std::cout<<","<<out.rows[3].cells[col].value;
                std::cout<<std::endl;
                if(weighted){
                    auto scaled=sample;
                    for(auto& row:scaled.dataset.rows)row.cells.back().value*=8;
                    verify(pairSnapshot(scaled,binding,"scaled").rows[0].cells[4].value==out.rows[0].cells[4].value);
                    scaled.dataset.rows[0].cells.back()=DatasetCell::Finite(0);
                    fails([&]{pairSnapshot(scaled,binding,"invalid");});
                    scaled.dataset.rows[0].cells.back()=DatasetCell::Finite(-1);
                    fails([&]{pairSnapshot(scaled,binding,"negative");});
                    binding.weightColumn="deg";
                    fails([&]{pairSnapshot(sample,binding,"alias");});
                    binding.weightColumn="removed";
                    fails([&]{pairSnapshot(sample,binding,"missing");});
                }
            }
            std::vector<double> times{2,3,4,6},values;
            for(double rate:{-1.,0.,.5})for(double a:{1e-160,2.,1e160}){
                values.clear();for(auto t:times)values.push_back(a*std::exp(rate*(t-2)));
                auto fitted=profileExponential(times,values);
                verify(std::abs(fitted.rate-rate)<1e-10&&std::abs(fitted.amplitude/a-1)<1e-10);
            }
            fails([&]{profileExponential(times,values,{},stop.get_token());});
            values.back()=std::numeric_limits<double>::infinity();
            fails([&]{profileExponential(times,values);});
            values.back()=1;
            times[2]=times[1];
            fails([&]{profileExponential(times,values);});
            std::stop_source during;
            fails([&]{bracketRoot([&](double x){during.request_stop();return quadratic(x);},0,2,1e-10,1e-9,40,during.get_token());});
        }
        observed.dataset.rows[3].cells[1]=DatasetCell::Finite(0);
        bool invalid=false;
        try{Models::pairSnapshot(observed,{Models::PairTool::ExponentialFit,"deg","p"},"fail");}
        catch(const std::exception&){invalid=true;}
        verify(invalid);
    }
    expectClose("frequency",spec.rows[32].cells[0].value,32);
    expectClose("one-sided amplitude",spec.rows[32].cells[1].value,2);
    expectClose("one-sided PSD",spec.rows[32].cells[2].value,2);
    auto tf=pair(Models::PairTool::Spectrogram);
    verify(tf.rows.size()==7*129);
    expectClose("STFTpeak",tf.rows[8].cells[2].value,2);
    Models::PairBinding filter{Models::PairTool::Band,"deg","p"};
    filter.lower=30;filter.upper=35;filter.stride=4;
    auto filtered=Models::pairSnapshot(rec,filter,"band");
    verify(filtered.rows.size()==256&&filtered.rows[1].stableId==rec.dataset.rows[4].stableId);
    expectClose("PassBand",filtered.rows[2].cells[1].value,2);
    filter.lower=0;filter.upper=0;filter.stride=32;
    expectClose("AntiAlias",Models::pairSnapshot(rec,filter,"dec").rows[0].cells[1].value,0);
    for(auto op:{Models::PairTool::Dose,Models::PairTool::Bifurcation}){
        auto points=pair(op);
        verify(points.rows[12].stableId==rec.dataset.rows[12].stableId&&points.rows[12].cells[1].value==sine[12]);
    }
    for(auto op:{Models::PairTool::Raster,Models::PairTool::Funnel}){
        bool blocked=false;try{pair(op);}catch(const std::invalid_argument&){blocked=true;}verify(blocked);
    }
    int frames=0;
    Signal::stft(sine,1024,256,128,Signal::Window::Hann,[&](size_t pos,const auto& bins){
        verify(pos==128*frames++&&std::abs(bins[8].amplitude-2)<1e-12);
        double energy=0;for(auto& bin:bins)energy+=bin.psd*4;
        verify(std::abs(energy-2)<1e-12);
    });
    verify(frames==7);
    for(int n:{13,1024}){
        std::vector<Signal::Complex> data(sine.begin(),sine.begin()+n);
        Signal::transform(data,false);Signal::transform(data,true);
        double error=0;for(int i=0;i<n;i++)error=std::max(error,std::abs(data[i]-sine[i]));
        expectClose(n==13?"DFT roundtrip":"FFT roundtrip",error,0);
    }
    std::stop_source cancel;cancel.request_stop();rejected=false;
    try{series([](size_t,double){return 1.;},0,10,false,0,cancel.get_token());}catch(const std::runtime_error&){rejected=true;}
    verify(rejected);
    std::cout<<"I5 ms "<<std::chrono::duration<double,std::milli>(Clock::now()-start).count()<<std::endl;
}
