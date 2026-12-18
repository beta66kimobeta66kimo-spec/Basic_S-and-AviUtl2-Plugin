static void FinalStudyChecks(){
    auto check=[](const char* id,double actual,double expected){
        double error=std::abs(actual-expected);
        std::cout<<std::setprecision(17)<<id<<","<<actual<<","<<expected<<","<<error<<","<<error/(expected?std::abs(expected):1.)<<"\n";
        assert(error<=1e-12*std::max(1.,std::abs(expected)));
    };
    Specification s{"fixture","describe",source,1,12,Descriptive{{"x"},"g"},Missing::Exclude};
    auto d=Data({"x","g"});
    for(double v:{4.,5.,5.,5.,6.,1.,2.,5.,8.,9.})d.rows.push_back({1+d.rows.size(),{C::Finite(v),C::Finite(d.rows.size()<5?0:1)}});
    auto a=Run(s,Snapshot(d));assert(a.Ok());
    for(size_t i=0;i<2;++i){
        check("D2.mean",a.table.rows[i].cells[6].value,5);
        check("D2.var",a.table.rows[i].cells[12].value,i?12.5:.5);
    }
    {
        auto freq=s;freq.parameters=Descriptive{{},"x"};
        auto key=Data({"x"});
        key.columns[0].valueType=DatasetValueType::Textual;
        key.rows={{1,{C::Text("001")}},{2,{C::Text("1")}},{3,{C::Text("001")}},{4,{C::Missing()}}};
        auto counts=Run(freq,Snapshot(key));assert(counts.Ok()&&counts.table.rows.size()==2);
        assert(counts.table.rows[0].cells[0].textValue=="001"&&counts.table.rows[0].cells[1].IntegerValue()==2);
        check("D3.omitted",std::get<double>(counts.outputs.at("frequency.missing")),1);
        freq.algorithmVersion=3;
        auto identity=Run(freq,Snapshot(key));assert(identity.Ok()&&identity.outputs.empty());
        check("D3.repeated",identity.table.rows[0].cells[5].value,1);
        DatasetRegistry audit;assert(audit.Create({source,L"Anonymous counts",1,key,{}}).Succeeded());
        assert(Publish(audit,identity,12).Succeeded());RoundTrip(audit,freq,identity);
        freq.algorithmVersion=1;
        key.columns[0].valueType=DatasetValueType::Ordinal;
        key.columns[0].categories={{"1","First"},{"001","Second"}};
        for(size_t j=0;j<3;++j)key.rows[j].cells[0]=C::Category(j==1?"1":"001");
        counts=Run(freq,Snapshot(key));
        assert(counts.Ok()&&counts.table.rows[0].cells[0].textValue=="1"&&counts.table.rows[0].cells[1].IntegerValue()==1);
        key.columns[0].categories.clear();key.columns[0].valueType=DatasetValueType::Int64;
        for(size_t j=0;j<3;++j)key.rows[j].cells[0]=C::Integer(9007199254740992LL+(j%2));
        counts=Run(freq,Snapshot(key));assert(counts.Ok()&&counts.table.rows.size()==2);
        freq.parameters=Descriptive{{"x"}};assert(!Run(freq,Snapshot(key)).Ok());
        for(auto& rec:key.rows)rec.cells[0]=C::Missing();
        auto empty=Run(freq,Snapshot(key));assert(empty.Ok()&&empty.table.rows[0].cells[5].status==DatasetCellStatus::Missing);
        key.rows[0].cells[0]=C::Integer(7);
        auto one=Run(freq,Snapshot(key));assert(one.Ok()&&one.table.rows[0].cells[11].status==DatasetCellStatus::Missing);
        key.rows[1].cells[0]=C::Integer(7);
        auto flat=Run(freq,Snapshot(key));assert(flat.Ok());
        check("D3.flat.variance",flat.table.rows[0].cells[11].value,0);
    }
    auto z=Data({"x"});
    for(double v:{-2.,-1.,0.,-1.})z.rows.push_back({1+z.rows.size(),{C::Finite(v)}});
    s.method="mean.z.v1";
    for(unsigned tail:{1u,0u}){
        s.parameters=InferenceParameters{"x",0,1,.95,tail};
        a=Run(s,Snapshot(z));assert(a.Ok());
        check("T1.z",std::get<double>(a.outputs.at("Statistic")),-2);
        check("T1.p",std::get<double>(a.outputs.at("p")),tail?.022750131948179207:.045500263896358414);
    }
    auto pairs=Data({"x","y","z"});
    const int raw[][3]={{1,10,1},{2,8,2},{3,6,4},{4,4,0},{5,0,5},{0,1,0},{6,2,0}};
    for(auto& v:raw){
        DatasetRow row{pairs.rows.size()+1,{}};
        for(int k:v)row.cells.push_back(k?C::Finite(k):C::Missing());
        pairs.rows.push_back(row);
    }
    s.method="pearson.v1";s.algorithmVersion=2;
    for(bool list:{false,true}){
        Descriptive spec{{"x","y","z"}};spec.listwise=list;s.parameters=spec;
        a=Run(s,Snapshot(pairs));assert(a.Ok());
        auto& n=std::get<Matrix>(a.outputs.at("pair.n")).values;
        auto& obs=std::get<Matrix>(a.outputs.at("observed.0"));
        assert(obs.rows==n[1]&&obs.columns==4);
        for(size_t i=0;i<obs.rows;++i){
            auto id=i==4?7:i+1;
            assert(obs.values[i*4+1]==id&&obs.values[i*4+2]==raw[id-1][0]&&obs.values[i*4+3]==raw[id-1][1]);
        }
        check("C1.xy",n[1],list?3:5);check("C1.xz",n[2],list?3:4);check("C1.yz",n[5],3);
    }
    s.algorithmVersion=1;
    auto life=Data({"x","e"});
    for(int v:{1,2,-2,4})life.rows.push_back({1+life.rows.size(),{C::Finite(std::abs(v)),C::Finite(v>0)}});
    s.method="survival.km";s.parameters=Descriptive{{"x"},"e"};
    a=Run(s,Snapshot(life));assert(a.Ok());
    for(int i=0;i<3;++i){
        auto& c=a.table.rows[i].cells;
        check("S1.risk",c[2].value,i==0?4:i==1?3:1);check("S1.S",c[5].value,i==0?.75:i==1?.5:0);
        check("S1.censor",c[4].value,i==1?1:0);
    }
    auto diag=Data({"x","e"});
    for(double v:{.9,.8,.6,.3,.7,.4,.35,.25,.2,.1})diag.rows.push_back({1+diag.rows.size(),{C::Finite(v),C::Finite(diag.rows.size()<4)}});
    s.method="epi.diagnostic";
    for(double t:{.5,.75}){
        s.parameters=Descriptive{{"x"},"e",t};
        a=Run(s,Snapshot(diag));assert(a.Ok());
        auto& cells=std::get<Matrix>(a.outputs.at("2x2")).values;
        const int expected[][4]={{3,1,1,5},{2,0,2,6}};
        for(size_t i=0;i<4;++i)check("E1.cells",cells[i],expected[t>.5][i]);
    }
    auto points=Data({"x","y"});
    for(int i:{0,1,2,3})points.rows.push_back({1+points.rows.size(),{C::Finite(i/2*8),C::Finite(i/2*8+i%2*2)}});
    s.method="cluster.lloyd";s.parameters=Descriptive{{"x","y"}};s.seed=17;
    a=Run(s,Snapshot(points));assert(a.Ok());
    auto costs=std::get<std::vector<double>>(a.outputs.at("elbow.wcss"));
    assert(costs.size()==3);
    check("K1.one",costs[0],132);check("K1.two",costs[1],4);check("K1.three",costs[2],2);
    auto sv=std::get<std::vector<double>>(a.outputs.at("silhouette.rows"));
    check("K1.first",sv[0],1.-4./(std::sqrt(128.)+std::sqrt(164.)));
    auto pc=std::get<Matrix>(a.outputs.at("cluster.pc"));
    check("K1.PC.distance",std::hypot(pc.values[0]-pc.values[3],pc.values[1]-pc.values[4]),2);
    check("K1.loss",std::get<double>(a.outputs.at("WCSS")),4);
    const auto& m=std::get<Matrix>(a.outputs.at("centroids")).values;
    size_t j=m[0]>m[2]?2:0;
    check("K1.x",m[j],0);check("K1.y",m[j+1],1);check("K1.x",m[2-j],8);check("K1.y",m[3-j],9);
}

// Deterministic ordering: allow the old worker to finish only after the
// replacement has committed. Do not depend on scheduler timing or pool size.
static void CompletionOrderChecks(){
    auto d=Data({"x","y"});
    for(double x:{0.,1.,9.,10.})d.rows.push_back({1+d.rows.size(),{C::Finite(x),C::Finite(2*x)}});
    DatasetRegistry reg;
    assert(reg.Create({source,L"Versioned",1,d,{}}).Succeeded());
    auto input=*reg.Capture(source);
    Specification s{"tree.race","cluster.tree",source,1,12,Descriptive{{"x","y"}},Missing::Exclude};
    std::get<Descriptive>(s.parameters).clusters.k=2;
    std::latch started(1),release(1);
    Job old;
    std::jthread worker([&]{
        started.count_down();
        release.wait();
        old.completed.store(std::make_shared<const Result>(Run(s,input,&old)));
    });
    started.wait();
    auto edit=d;
    edit.rows[3].cells[0]=C::Finite(12);
    assert(reg.Replace(input,edit).Succeeded());
    auto next=s;next.revision=reg.Resolve(source)->revision;next.documentEpoch=13;
    auto job=Submit(next,*reg.Capture(source));
    auto result=Wait(job);
    assert(job->CanPublish(*result,next.id,reg,13));
    assert(!job->CanPublish(*result,"wrong.id",reg,13));
    assert(!job->CanPublish(*result,next.id,reg,14));
    EditorStateSession session;
    assert(session.CommitDatasetRegistry(reg,{}).Applied());
    assert(Publish(reg,*result,13).Succeeded());
    assert(session.CommitDatasetRegistry(reg,{}).Applied());
    auto snapshot=reg;
    const auto& payload=reg.Resolve({next.id})->analysis.Fields();
    assert(!payload.empty() && &snapshot.Resolve({next.id})->analysis.Fields()==&payload);
    assert(&session.Datasets().Resolve({next.id})->analysis.Fields()==&payload);
    release.count_down();worker.join();
    auto late=old.completed.load();
    assert(late&&late->Ok()&&late->table!=result->table);
    assert(!old.CanPublish(*late,next.id,reg,13));
    assert(!old.CanPublish(*late,next.id,reg,12)); // stale source, even at original epoch
    assert(!Publish(reg,*late,13).Succeeded());
    job->Cancel();
    assert(!job->CanPublish(*result,next.id,reg,13)); // cancellation after completion
    DatasetId id{next.id};
    assert(reg.Records().size()==2&&Restore(*reg.Resolve(id)).table==result->table);
    assert(session.Undo()&&!session.Datasets().Resolve(id));
    assert(session.Datasets().Resolve(source)->dataset==edit);
    assert(session.Redo()&&Restore(*session.Datasets().Resolve(id)).table==result->table);
    WorkflowDocumentController wf{Workflow::WorkflowId{"tree"}};
    auto document=CaptureBasicSDocument(session,wf);
    DashboardCard card;card.stableId="tree.card";card.chart=session.State();
    card.mapping.mode=DatasetChartMappingMode::Explicit;
    card.mapping.xColumnId="cluster";card.mapping.yColumnId="value.x";
    document.dashboard=DashboardState{};
    document.dashboard->cards.push_back(card);
    document.datasetBindings.dashboardCards[card.stableId]=id;
    SynchronizeDatasetDependencies(document.datasets,document.datasetBindings);
    std::vector<std::byte> bytes;
    assert(ProjectSerializer::Encode(document,bytes).IsSuccess());
    BasicSDocumentSnapshot reopened;
    assert(ProjectSerializer::Decode(bytes,reopened).IsSuccess());
    assert(reopened.dashboard&&reopened.dashboard->cards.size()==1);
    auto& restored=reopened.dashboard->cards.front();
    assert(reopened.datasetBindings.dashboardCards.at(restored.stableId)==id);
    auto study=Restore(*reopened.datasets.Resolve(id));
    assert(study.Ok()&&study.table==result->table&&study.provenance.revision==next.revision);
    auto chart=ResolveDatasetChartView(study.table,restored.mapping);
    assert(chart.IsReady()&&chart.series.at(0).alignedValues.size()==4);
    std::cout<<"tree.race,old-rejected,late-cancel,undo,redo,board-reopened,4\n";
}
