// Included by StatisticalEngineTests.cpp. Uses the production packet and serializer.
static void ClusterChecks(bool large){
    Specification req{"cluster.stress","cluster.lloyd",source,1,12,Descriptive{{"x","y"}},Missing::Exclude};
    req.seed=17;
    auto& opt=std::get<Descriptive>(req.parameters).clusters;
    auto d=Data({"x","y"});
    constexpr uint64_t first=9007199254740993ULL;
    for(int i=0;i<(large?100000:240);++i){
        const double x=(i%11)-5+(i==0?10000:0);
        d.rows.push_back({first+uint64_t(i)*7,{C::Finite(x),i==7?C::Missing():C::Finite(4)}});
    }
    auto snap=Snapshot(d);
    auto begin=std::chrono::steady_clock::now();
    auto fit=Wait(Submit(req,snap));assert(fit->Ok());
    if(large)std::cout<<"submit_wait_ms,"<<std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now()-begin).count()<<std::endl;
    auto& labels=std::get<Matrix>(fit->outputs.at("row.hi.lo.cluster"));
    auto& centers=std::get<Matrix>(fit->outputs.at("centroids"));
    assert(labels.rows==d.rows.size()-1&&std::get<double>(fit->outputs.at("excluded"))==1);
    assert(centers.values[1]==4&&centers.values[3]==4);
    assert(std::get<double>(fit->outputs.at("converged.starts"))==4);
    for(size_t i=0;i<labels.rows;++i){
        const auto id=(uint64_t(labels.values[3*i])<<32)|uint64_t(labels.values[3*i+1]);
        assert(id==first+(i+(i>=7))*7);
        assert((labels.values[3*i+2]==labels.values[2])==(i==0));
    }
    auto replay=Run(req,snap);
    assert(replay.Ok()&&labels.values==std::get<Matrix>(replay.outputs.at("row.hi.lo.cluster")).values);
    DatasetRegistry reg;assert(reg.Create({source,L"Cluster",1,d,{}}).Succeeded());
    assert(Publish(reg,*fit,12).Succeeded());RoundTrip(reg,req,*fit);
    if(large){
        assert(!fit->outputs.contains("silhouette"));
        std::cout<<std::setprecision(17)<<"large,"<<labels.rows;
        for(auto key:{"WCSS","TSS","BSS"})std::cout<<","<<std::get<double>(fit->outputs.at(key));
        for(auto x:centers.values)std::cout<<","<<x;
        std::cout<<std::endl;return;
    }
    req.missing=Missing::Fail;assert(!Run(req,snap).Ok());req.missing=Missing::Exclude;
    opt.standardize=true;assert(!Run(req,snap).Ok());opt.standardize=false;
    opt.limit=1;opt.tolerance=0;auto failed=Run(req,snap);
    assert(!failed.Ok()&&failed.outputs.empty()&&failed.error.find("converged")!=std::string::npos);
    opt.limit=100;
    auto constant=d;
    for(auto& row:constant.rows)row.cells[0]=C::Finite(1);
    assert(!Run(req,Snapshot(constant)).Ok());
    auto scaled=d;
    for(auto& row:scaled.rows)row.cells[0]=C::Finite(row.cells[0].value*1e130);
    auto high=Run(req,Snapshot(scaled));assert(high.Ok());
    Near(std::get<double>(high.outputs.at("WCSS"))/1e260,std::get<double>(fit->outputs.at("WCSS")));
}
static void RepairFixture(bool dump){
    // Deterministic 18-point sample causing an empty assignment on a later Lloyd pass.
    uint32_t state=3980791681u;
    auto number=[&](){state=state*1664525u+1013904223u;return int(state>>28);};
    auto d=Data({"x","y"});
    for(int j=0;j<18;++j)d.rows.push_back({uint64_t(j+1),{C::Finite(number()),C::Finite(number())}});
    Specification r{"repair","cluster.lloyd",source,1,12,Descriptive{{"x","y"}},Missing::Fail};
    r.seed=17;
    auto& o=std::get<Descriptive>(r.parameters).clusters;o.k=5;o.starts=1;
    auto fit=Run(r,Snapshot(d));assert(fit.Ok());
    auto& h=std::get<Matrix>(fit.outputs.at("run.iteration.wcss.repairs"));
    auto& labels=std::get<Matrix>(fit.outputs.at("row.hi.lo.cluster"));
    int repairs=0;
    for(size_t j=3;j<h.values.size();j+=4)repairs+=int(h.values[j]);
    assert(repairs>0&&h.values.back()==0);
    auto& c=std::get<Matrix>(fit.outputs.at("centroids"));
    std::vector<unsigned> sizes(5);
    if(dump)std::cout<<"repair,"<<repairs<<","<<std::get<double>(fit.outputs.at("WCSS"));
    for(size_t i=0;i<labels.rows;++i){
        size_t group=size_t(labels.values[3*i+2])-1;
        ++sizes.at(group);
        auto loss=[&](size_t g){
            double x=d.rows[i].cells[0].value-c.values[g*2];
            double y=d.rows[i].cells[1].value-c.values[g*2+1];
            return x*x+y*y;
        };
        for(size_t j=0;j<5;++j)assert(loss(group)<=loss(j)+1e-12);
        if(dump)std::cout<<","<<group;
    }
    for(auto count:sizes)assert(count>0);
    if(dump){
        for(double x:c.values)std::cout<<","<<x;
        std::cout<<std::endl;
    }
}

static void TreeChecks(bool dump){
    using namespace Statistics::Multivariate;
    auto d=Data({"x","y"});
    const double x[]={0,1,5,12,22},y[]={1,1,0,2,1};
    for(size_t i=0;i<5;++i)d.rows.push_back({10+i,{C::Finite(x[i]),C::Finite(y[i])}});
    d.rows.push_back({15,{C::Missing(),C::Finite(3)}});
    auto s=Prepare(d,{"x","y"},Missing::Exclude,false,[](double){});
    const double heights[][4]={{1,4.123105625617661,7.280109889280518,10.04987562112089},
        {1,5.0990195135927845,10.04987562112089,22},
        {1,4.611062569605222,10.04987562112089,15.066075308531081},
        {1,5.32290647422377,10.04987562112089,23.27373340628157}};
    for(auto m:{Linkage::Single,Linkage::Complete,Linkage::Average,Linkage::Ward}){
        auto t=Agglomerate(s,m);
        assert(t.rows==s.ids&&t.rows.size()==5&&t.merges.size()==4);
        for(size_t i=0;i<4;++i){
            const auto& a=t.merges[i];
            assert(std::abs(a.height-heights[int(m)][i])<1e-12);
            if(dump)std::cout<<a.count<<","<<std::setprecision(17)<<a.height<<"\n";
        }
        auto labels=t.Cut(2);
        assert(labels[0]==labels[1]&&labels[1]==labels[2]&&labels[2]!=labels[4]);
        assert(labels[3]==(m==Linkage::Single?labels[0]:labels[4]));
        try{t.Cut(0);assert(false);}catch(const std::invalid_argument&){}
    }
    try{Agglomerate(s,Linkage::Ward,[](double p){if(p>.4)throw 1;});assert(false);}catch(int){}
    s.ids.resize(513);
    try{Agglomerate(s,Linkage::Average);assert(false);}catch(const std::invalid_argument&){}
}
