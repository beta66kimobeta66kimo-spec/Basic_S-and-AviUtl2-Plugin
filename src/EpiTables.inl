// Conditional fixed-margin tests. Included in Epidemiology after output helpers.
auto chiTest=[&](std::string name,double statistic,double df){
    DistributionParameters law{DistributionKind::ChiSquare};law.degreesOfFreedom=df;
    auto tail=SurvivalProbability(law,statistic);
    Require(tail.valid,"Chi-square tail unavailable");
    emit(name,statistic);
    if(tail.value>0)emit(name+".p",tail.value);
    else r.warnings.push_back(name+" tail below numeric range");
};
if(!diagnostic&&a+b&&c+d&&a+c&&b+d){
    double m=a+b,k=a+c;
    Matrix expected{2,2,{m*k/n,m*(n-k)/n,(n-m)*k/n,(n-m)*(n-k)/n}};
    if(*std::min_element(expected.values.begin(),expected.values.end())<5)
        r.warnings.push_back("Small expected count. Prefer fixed-margin Fisher over Pearson.");
    r.outputs["expected"]=std::move(expected);
    double delta=a*d-b*c;
    chiTest("Pearson.crude",n*delta*delta/(m*(n-m)*k*(n-k)),1);
    // log mass relative to observed. Sum numerator and denominator around mode.
    auto mass=[&](double i){
        return -std::lgamma(i+1)-std::lgamma(m-i+1)-std::lgamma(k-i+1)-std::lgamma(n-m-k+i+1);
    };
    double mode=std::floor((m+1)*(k+1)/(n+2)),anchor=mass(mode),observed=mass(a);
    Accumulator all,tails;
    for(size_t i=size_t((std::max)(0.,m+k-n));i<=(std::min)(m,k);++i){
        if(i%1024==0)check(-1);
        double logw=mass(double(i)),v=std::exp(logw-anchor);
        all.Add(v);if(logw<=observed+1e-7)tails.Add(v);
    }
    if(tails.Value()>0)emit("Fisher.crude.p",tails.Value()/all.Value());
    else r.warnings.push_back("Fisher tail below numeric range");
}
if(strat){
    Require(layers.size()>=2,"At least two strata required");
    Accumulator num,den,rrNum,rrDen,oe,var,P,Q,R;
    bool sparse=false;
    for(auto& [key,l]:layers){
        const auto [i,j,k,h]=l;
        double m=i+j,referenceN=k+h,total=m+referenceN,cases=i+k;
        Require(m&&referenceN&&cases&&cases<total,"Empty exposure or outcome margin in stratum "+key);
        std::string prefix="stratum."+key+".";
        r.outputs[prefix+"counts"]=Matrix{2,2,{i,j,k,h}};
        emit(prefix+"n",total);
        bool ok=i&&j&&k&&h;
        sparse|=(std::min)({i,j,k,h})<5;
        ratio((prefix+"OR").c_str(),i*h,j*k,ok?1/i+1/j+1/k+1/h:0);
        if(cohort)ratio((prefix+"RR").c_str(),i/m,k/referenceN,ok?1/i-1/m+1/k-1/referenceN:0);
        double u=i*h/total,v=j*k/total,w=(i+h)/total;
        num.Add(u);den.Add(v);P.Add(w*u);Q.Add(w*v+(1-w)*u);R.Add((1-w)*v);
        rrNum.Add(i*referenceN/total);rrDen.Add(k*m/total);
        oe.Add(i-m*cases/total);var.Add(m*referenceN*cases*(total-cases)/(total*total*(total-1)));
    }
    if(sparse)r.warnings.push_back("Sparse strata. Interpret CMH and homogeneity tests cautiously.");
    chiTest("CMH",oe.Value()*oe.Value()/var.Value(),1);
    if(cohort){
        double u=rrNum.Value(),v=rrDen.Value();
        Accumulator info;
        for(auto& [key,l]:layers){
            auto [i,j,k,h]=l;
            double m=i+j,referenceN=k+h,total=m+referenceN;
            info.Add((m*referenceN*(i+k)-i*k*total)/(total*total));
        }
        ratio("MH.RR",u,v,u&&v?info.Value()/(u*v):0);
    }
    double u=num.Value(),v=den.Value();
    ratio("MH.OR",u,v,u&&v?.5*(P.Value()/(u*u)+Q.Value()/(u*v)+R.Value()/(v*v)):0);
    if(u&&v){
        Accumulator bd,score,information;
        bool reliable=true;
        for(auto& [key,l]:layers){
            const auto [i,j,k,h]=l;
            double m=i+j,cases=i+k,res=h-i;
            double lo=(std::max)(0.,-res),hi=(std::min)(m,cases);
            for(int step=0;step<80;++step){
                double t=std::midpoint(lo,hi);
                if(t*(res+t)*v<(m-t)*(cases-t)*u)lo=t;else hi=t;
            }
            double t=std::midpoint(lo,hi);
            if((std::min)({t,m-t,cases-t,res+t})<1e-9){reliable=false;break;}
            double variance=1/(1/t+1/(m-t)+1/(cases-t)+1/(res+t));
            bd.Add((i-t)*(i-t)/variance);score.Add(i-t);information.Add(variance);
        }
        if(reliable){
            chiTest("BD.Tarone",(std::max)(0.,bd.Value()-score.Value()*score.Value()/information.Value()),double(layers.size()-1));
            if(!r.outputs.contains("BD.Tarone.p")||std::get<double>(r.outputs.at("BD.Tarone.p"))<.05)
                r.warnings.insert(r.warnings.begin(),"Heterogeneous odds. Inspect each stratum before interpreting pooled estimates.");
        }else r.warnings.push_back("Homogeneity test unstable at boundary.");
    }
    r.warnings.push_back("Compare crude and stratum-specific effects. Differences alone do not establish confounding.");
}
