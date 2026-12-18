// H7-COX. Single terminal event, common entry at zero, independent right censoring.
// One descending order per fit. Each evaluation adds a subject to the risk set once.
void Cox(Result& r,const Input& input,Check check){
    auto m=MakeDesign(input,r.provenance,check);
    const bool breslow=std::get<Descriptive>(r.provenance.parameters).terms.breslow;
    using Vec=Design::Column;
    using Mat=Design::Columns;
    const size_t n=m.y.size(),p=m.x.size()-1;
    const double events=std::accumulate(m.event.begin(),m.event.end(),0.);
    Require(events>p,"Too few observed events for Cox inference");
    // The unspecified baseline hazard absorbs a constant and any centering shift.
    m.x.erase(m.x.begin());
    Vec scales(p),centeredAt(p);
    for(size_t j=0;j<p;++j){
        auto& x=m.x[j];
        auto [lo,hi]=std::minmax_element(x.begin(),x.end());
        const double center=std::midpoint(*lo,*hi);
        centeredAt[j]=center;
        scales[j]=(std::max)(*hi-center,center-*lo);
        Require(scales[j]>0,"Constant Cox predictor");
        for(double& v:x)v=(v-center)/scales[j];
    }
    std::vector<size_t> order(n);
    std::iota(order.begin(),order.end(),0);
    size_t comparisons=0;
    std::sort(order.begin(),order.end(),[&](size_t i,size_t j){
        if(++comparisons%8192==0)check(-1);
        return m.y[i]!=m.y[j]?m.y[i]>m.y[j]:i<j;
    });
    struct Moments{
        double w=0;
        Vec x;
        Mat xx;
        explicit Moments(size_t k):x(k),xx(k,Vec(k)){}
        void clear(){
            w=0;
            std::fill(x.begin(),x.end(),0.);
            for(auto& v:xx)std::fill(v.begin(),v.end(),0.);
        }
    };
    Mat information(p,Vec(p));
    Vec score(p),beta(p);
    Matrix curve{0,3,{}},sch{0,3+2*p,{}},res{n,4,{}};
    Mat cross(p,Vec(p)),second=cross,cov=cross;
    Vec trend(p),expected(n),correction(n);
    bool diagnostics=false;
    auto evaluate=[&](const Vec& b,bool derivatives){
        Moments risk(p),deaths(p);
        Accumulator ll;
        if(derivatives){
            std::fill(score.begin(),score.end(),0.);
            for(auto& v:information)std::fill(v.begin(),v.end(),0.);
        }
        Vec mean(p),average(p);
        size_t later=0;
        for(size_t i=0;i<n;){
            const size_t first=i;
            const auto time=m.y[order[i]];
            double inc=0,adjust=0;
            std::fill(average.begin(),average.end(),0.);
            deaths.clear();
            size_t d=0;
            do{
                if(i%512==0)check(-1);
                const size_t row=order[i++];
                double eta=0;
                for(size_t j=0;j<p;++j)eta=std::fma(m.x[j][row],b[j],eta);
                if(!std::isfinite(eta)||std::abs(eta)>40)return -std::numeric_limits<double>::infinity();
                const double weight=std::exp(eta);
                if(diagnostics)expected[row]=weight;
                auto add=[&](Moments& s){
                    s.w+=weight;
                    if(!derivatives)return;
                    for(size_t j=0;j<p;++j){
                        const double v=weight*m.x[j][row];
                        s.x[j]+=v;
                        for(size_t k=0;k<=j;++k)s.xx[j][k]+=v*m.x[k][row];
                    }
                };
                add(risk);
                if(m.event[row]){
                    ++d;ll.Add(eta);add(deaths);
                    if(derivatives)for(size_t j=0;j<p;++j)score[j]+=m.x[j][row];
                }
            }while(i<n&&m.y[order[i]]==time);
            // Centered midrank of failure time, invariant under monotone time changes.
            const double g=.5-(later+.5*d)/events;
            later+=d;
            for(size_t l=0;l<d;++l){
                if(l%1024==0)check(-1);
                double a=breslow?0.:double(l)/d;
                double den=risk.w-a*deaths.w;
                Require(den>0,"Unresolved risk weight");
                ll.Add(-std::log(den));
                if(!derivatives)continue;
                if(diagnostics){inc+=1/den;adjust+=a/den;}
                for(size_t j=0;j<p;++j){
                    mean[j]=(risk.x[j]-a*deaths.x[j])/den;
                    score[j]-=mean[j];
                    if(diagnostics)average[j]+=mean[j]/d;
                    for(size_t k=0;k<=j;++k){
                        double v=(risk.xx[j][k]-a*deaths.xx[j][k])/den-mean[j]*mean[k];
                        information[j][k]+=v;
                        if(diagnostics){
                            cross[j][k]+=g*v;second[j][k]+=g*g*v;
                            cross[k][j]=cross[j][k];second[k][j]=second[j][k];
                        }
                    }
                }
            }
            if(diagnostics&&d){
                ++curve.rows;
                curve.values.insert(curve.values.end(),{time,inc,0.});
                Vec diff(p);
                for(size_t a=first;a<i;++a){
                    if(a%512==0)check(-1);
                    auto row=order[a];
                    if(!m.event[row])continue;
                    correction[row]=adjust;
                    ++sch.rows;
                    sch.values.insert(sch.values.end(),{time,double(m.ids[row]>>32),double(uint32_t(m.ids[row]))});
                    for(size_t j=0;j<p;++j){
                        diff[j]=m.x[j][row]-average[j];
                        trend[j]+=g*diff[j];
                        sch.values.push_back(diff[j]*scales[j]);
                    }
                    for(size_t j=0;j<p;++j)
                        sch.values.push_back(events*std::inner_product(diff.begin(),diff.end(),cov[j].begin(),0.)/scales[j]);
                }
            }
        }
        if(derivatives)for(size_t j=0;j<p;++j)
            for(size_t k=0;k<j;++k)information[k][j]=information[j][k];
        return ll.Value();
    };
    double nullLL=0,ll=0;
    std::optional<Design::PivotQR> qr;
    unsigned iter=0;
    for(;iter<60;++iter){
        check(double(iter)/60);
        ll=evaluate(beta,true);
        if(!iter)nullLL=ll;
        for(size_t j=0;j<p;++j)
            Require(information[j][j]>1e-12*events,"Weak Cox information or monotone likelihood");
        qr.emplace(information,[&]{check(-1);});
        auto step=qr->coefficients(score);
        double norm=0;
        for(double v:step)norm=std::hypot(norm,v);
        Require(std::isfinite(norm),"Invalid Cox step");
        if(norm<1e-9)break;
        bool accepted=false;
        for(double scale=1;scale>=1e-8;scale*=.5){
            Vec trial=beta;
            for(size_t j=0;j<p;++j)trial[j]+=scale*step[j];
            if(evaluate(trial,false)>=ll-1e-14*(1+std::abs(ll))){
                beta=std::move(trial);accepted=true;break;
            }
        }
        Require(accepted,"Cox step failed. Check separation and scaling");
    }
    Require(iter<60,"Cox did not converge. Check monotone likelihood");
    Require(events*(3+2*p)+7*n<=12000000,"Cox diagnostics exceed saved result budget");
    for(size_t j=0;j<p;++j){
        Vec unit(p);unit[j]=1;
        cov[j]=qr->coefficients(unit);
    }
    diagnostics=true;
    evaluate(beta,true);
    // Walk ascending follow-up time. Tied deaths get the Efron risk-weight correction.
    double cumulative=0;
    size_t next=curve.rows;
    Matrix baseline{curve.rows,3,{}};
    baseline.values.reserve(3*curve.rows);
    for(size_t k=n;k-->0;){
        if(k%512==0)check(-1);
        const auto i=order[k];
        if(next&&curve.values[3*(next-1)]==m.y[i]){
            --next;
            cumulative+=curve.values[3*next+1];
            baseline.values.insert(baseline.values.end(),{m.y[i],cumulative,std::exp(-cumulative)});
        }
        expected[i]*=cumulative-correction[i];
    }
    res.values.reserve(n*4);
    for(size_t i=0;i<n;++i){
        const double h=expected[i],mart=m.event[i]-h;
        Require(h>=0&&std::isfinite(h)&&(!m.event[i]||h>0),"Invalid fitted event count");
        double v=m.event[i]?h-1-std::log(h):h;
        res.values.insert(res.values.end(),{double(m.ids[i]>>32),double(uint32_t(m.ids[i])),mart,
            std::copysign(std::sqrt(2*(std::max)(0.,v)),mart)});
    }
    r.outputs["baseline"]=std::move(baseline);
    r.outputs["baseline.center"]=centeredAt;
    r.outputs["followup.max"]=m.y[order.front()];
    r.outputs["schoenfeld"]=std::move(sch);
    r.outputs["martingale.deviance"]=std::move(res);
    r.outputs["maxStep"]=0.;
    for(auto v:qr->coefficients(score))std::get<double>(r.outputs.at("maxStep"))=(std::max)(std::get<double>(r.outputs.at("maxStep")),std::abs(v));
    // Efficient score test for beta(t)=beta+gamma*g(t), conditional on fitted beta.
    if(curve.rows>1){
        for(size_t j=0;j<p;++j){
            auto projection=qr->coefficients(cross[j]);
            trend[j]-=std::inner_product(projection.begin(),projection.end(),score.begin(),0.);
            for(size_t k=0;k<p;++k)
                second[j][k]-=std::inner_product(projection.begin(),projection.end(),cross[k].begin(),0.);
            if(second[j][j]>1e-12*events){
                const double z=trend[j]/std::sqrt(second[j][j]);
                const double tail=std::erfc(std::abs(z)/std::sqrt(2.));
                if(tail>0)r.outputs["PH.p."+std::to_string(j+1)]=tail;
                else r.warnings.push_back("PH score tail below numeric range");
            }
        }
        try{
            for(size_t j=0;j<p;++j)if(second[j][j]<=1e-12*events)throw std::invalid_argument("Weak time contrast");
            Design::PivotQR efficient(second,[&]{check(-1);});
            auto delta=efficient.coefficients(trend);
            double stat=std::inner_product(delta.begin(),delta.end(),trend.begin(),0.);
            DistributionParameters law{DistributionKind::ChiSquare};law.degreesOfFreedom=double(p);
            auto tail=SurvivalProbability(law,stat);
            if(!tail.valid||stat<0)throw std::invalid_argument("Invalid PH score");
            r.outputs["PH.chi2"]=stat;
            if(tail.value>0)r.outputs["PH.globalP"]=tail.value;
            else r.warnings.push_back("Global PH tail below numeric range");
        }catch(const std::invalid_argument&){r.warnings.push_back("Global PH score unavailable: singular time contrast");}
    }else r.warnings.push_back("PH score unavailable: only one failure time");
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"estimate","SE","z","p","lower95","upper95","HR","ratioLower","ratioUpper"});
    auto ratio=[&](double x){
        double v=std::exp(x);
        if(v>0&&std::isfinite(v))return Number(v);
        r.warnings.push_back("Hazard ratio outside numeric range");
        return Cell::Missing();
    };
    for(size_t j=0;j<p;++j){
        Vec unit(p);unit[j]=1;
        double b=beta[j]/scales[j],se=std::sqrt(qr->coefficients(unit)[j])/scales[j];
        Require(se>0&&std::isfinite(se),"Invalid Cox information");
        double z=b/se,prob=std::erfc(std::abs(z)/std::sqrt(2.));
        double low=b-1.959963984540054*se,high=b+1.959963984540054*se;
        if(!prob)r.warnings.push_back("Wald tail below range");
        t.rows.push_back({j+1,{Cell::Text(m.names[j+1]),Number(b),Number(se),Number(z),
            prob?Number(prob):Cell::Missing(),Number(low),Number(high),ratio(b),ratio(low),ratio(high)}});
    }
    const double lr=(std::max)(0.,2*(ll-nullLL));
    DistributionParameters chi{DistributionKind::ChiSquare};chi.degreesOfFreedom=double(p);
    auto test=SurvivalProbability(chi,lr);
    Require(test.valid,"Invalid Cox LR");
    r.outputs["LR"]=lr;
    if(test.value>0)r.outputs["lrP"]=test.value;else r.warnings.push_back("LR tail below range");
    r.outputs["n"]=double(n);r.outputs["excluded"]=double(input.Dataset().rows.size()-n);
    r.outputs["rank"]=double(p);r.outputs["events"]=events;r.outputs["partialLogLik"]=ll;
    r.outputs["nullPartialLogLik"]=nullLL;r.outputs["iterations"]=double(iter);
    r.outputs["converged"]=1.;r.outputs["condR1"]=qr->conditionR1();
    r.warnings.push_back(breslow?"Breslow ties":"Efron ties");
    r.warnings.push_back("PH midrank score: inspect residual trends and study assumptions. Unadjusted term p-values. Independent right censoring required.");
    if(events<10*p)r.warnings.push_back("Sparse events. Interpret asymptotic inference cautiously.");
}
