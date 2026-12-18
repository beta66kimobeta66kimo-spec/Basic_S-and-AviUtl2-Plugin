// Aggregate rates use one already matched row per stratum.
auto poissonCI=[&](double count,double pt)->Bounds{
    auto limit=[&](double k,double prob){
        DistributionParameters law{DistributionKind::ChiSquare};law.degreesOfFreedom=2*k;
        auto q=Quantile(law,prob);
        Require(q.valid,"Poisson interval outside supported count range");
        return (q.value*.5)/pt;
    };
    return {count?limit(count,.025):0,limit(count+1,.975)};
};
if(standard){
    const bool direct=s.method=="epi.direct";
    auto target=Index(data,p.measures[2]);
    Accumulator populationTotal,person,observed,total;
    std::set<std::string> keys;
    Require(n<=1024,"Maximum 1024 standardization strata");
    for(auto& row:data.rows){
        check(-1);
        Omit(row,{x,y,extra,target},Missing::Fail);
        auto key=stratum(row,y);
        Require(keys.insert(key).second,"Duplicated standardization stratum");
        double cases=Read(row,x),pt=Read(row,extra),ref=Read(row,target);
        Require(cases>=0&&cases==std::floor(cases)&&pt>0&&ref>=0,"Require integer count, positive person-time and nonnegative standard");
        populationTotal.Add(ref);person.Add(pt);observed.Add(cases);
        if(!direct)total.Add(ref*pt);
        emit("rate."+key,cases/pt);
    }
    const auto pt=person.Value(),k=observed.Value(),pop=populationTotal.Value();
    Require(pop>0&&std::isfinite(pop)&&std::isfinite(pt)&&k<9e15,"Invalid standard or person-time totals");
    const auto& levels=data.columns[y].categories;
    for(auto& level:levels)Require(keys.contains(level.id),"Declared stratum missing from standardization");
    emit("person.time",pt);emit("events",k);emit("crude.rate",k/pt,poissonCI(k,pt));
    if(direct){
        Accumulator variance;
        for(auto& row:data.rows){
            double weight=Read(row,target)/pop,coef=weight/Read(row,extra);
            emit("weight."+stratum(row,y),weight);
            total.Add(coef*Read(row,x));variance.Add(coef*coef*Read(row,x));
        }
        double v=total.Value(),se=std::sqrt(variance.Value());
        if(k>=25&&se>0&&v>=4*se){
            double h=1.959963984540054*se;
            emit("standardized.rate",v,Bounds{v-h,v+h});
        }else{emit("standardized.rate",v);r.warnings.push_back("Sparse or imprecise direct rate. Normal limits withheld.");}
        r.warnings.push_back("Fixed standard weights. Independent Poisson variance, approximate normal limits.");
    }else{
        double expected=total.Value();
        Require(expected>0&&std::isfinite(expected),"Zero or invalid expected count");
        emit("expected.events",expected);
        emit(s.method=="epi.smr"?"SMR":"SIR",k/expected,poissonCI(k,expected));
        r.warnings.push_back("Expected events use fixed standard rates per matching person-time unit.");
    }
    r.warnings.push_back("One pre-aligned row per stratum. Verify full standard coverage and common units.");
    return;
}
if(compare){
    double t0=timeBy[0].Value(),t1=timeBy[1].Value(),k0=events[0],k1=events[1];
    Require(t0>0&&t1>0&&std::isfinite(t0+t1),"Both exposure groups require finite person-time");
    double u=k1/t1,v=k0/t0;
    emit("time.exposed",t1);emit("time.reference",t0);
    emit("rate.exposed",u,poissonCI(k1,t1));emit("rate.reference",v,poissonCI(k0,t0));
    std::optional<Bounds> rd,rr;
    if(k0>=10&&k1>=10){
        double h=1.959963984540054*std::hypot(std::sqrt(k1)/t1,std::sqrt(k0)/t0);
        rd=Bounds{u-v-h,u-v+h};
        double f=std::exp(1.959963984540054*std::sqrt(1/k0+1/k1));
        rr=Bounds{u/v/f,u/v*f};
    }else r.warnings.push_back("Sparse rate comparison. Approximate contrast intervals withheld.");
    emit("rate.difference",u-v,rd);
    if(v)emit("IRR",u/v,rr);else r.warnings.push_back("IRR unavailable: zero reference rate.");
    r.warnings.push_back("Exposed vs reference. Independent Poisson counts. Common person-time unit.");
    return;
}
