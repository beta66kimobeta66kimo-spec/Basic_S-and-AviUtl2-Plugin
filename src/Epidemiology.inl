// H8-EPI. Independent subject records. Study design is part of the method ID.
bool StandardRate(const std::string& id){return id=="epi.direct"||id=="epi.smr"||id=="epi.sir";}
void CheckEpi(const Descriptive& p,const std::string& id){
    if(StandardRate(id)){
        CheckGroup(p,false,true);
        Require(p.measures.size()==3,"Select count, person-time and standard");
    }else CheckGroup(p,id=="epi.mh"||id=="epi.mhcc"||id=="epi.rates");
    Require(std::isfinite(p.probability),"Invalid test threshold");
    const auto& t=p.terms;
    Require(t.factor.empty()&&t.event.empty()&&t.offset.empty()&&t.reference.empty()&&
        !t.quadratic&&!t.interaction&&!t.exposure&&!t.sumCoding&&!t.breslow,"Unsupported model terms");
}
void Epidemiology(Result& r,const Input& input,Check check){
    const auto& s=r.provenance;
    const auto& p=std::get<Descriptive>(s.parameters);
    CheckEpi(p,s.method);
    const bool compare=s.method=="epi.rates",strat=s.method=="epi.mh"||s.method=="epi.mhcc";
    const bool standard=StandardRate(s.method),low=s.method=="epi.low";
    const bool trial=s.method=="epi.trial",population=s.method=="epi.population";
    const bool rate=compare||s.method=="epi.incidence"||s.method=="epi.mortality";
    const bool diagnostic=low||s.method=="epi.diagnostic",cohort=trial||population||s.method=="epi.cohort"||s.method=="epi.mh";
    const auto& data=input.Dataset();
    const auto x=Index(data,p.measures[0]),y=Index(data,p.group,false);
    const bool binary=data.columns[y].valueType==DatasetValueType::Boolean;
    Require(standard||binary||IsMeasureCandidate(data.columns[y]),"Expected binary outcome (0/1)");
    const auto extra=p.measures.size()>1?Index(data,p.measures[1],!strat):x;
    struct Layer {double a{},b{},c{},d{};};
    std::map<std::string,Layer> layers;
    auto stratum=[&](const DatasetRow& row,size_t j){
        const auto type=data.columns[j].valueType;
        Require(type==DatasetValueType::Textual||type==DatasetValueType::Categorical||
            type==DatasetValueType::Ordinal,"Strata must be text or categorical IDs");
        auto key=row.cells[j].textValue;
        Require(!key.empty()&&key.size()<=512,"Invalid stratum ID");
        return key;
    };
    double a=0,b=0,c=0,d=0;
    Accumulator timeBy[2];double events[2]{};
    Accumulator duration;
    std::vector<std::pair<double,bool>> scores;
    for(size_t i=0;!standard&&i<data.rows.size();++i){
        if(i%1024==0)check(.5*i/data.rows.size());
        const auto& row=data.rows[i];
        if(Omit(row,{x,y,extra},s.missing))continue;
        double value=Read(row,x),event=binary?double(row.cells[y].BooleanValue().value()):Read(row,y);
        Require(event==0||event==1,"Outcome must be 0 or 1");
        if(rate){
            Require(value>0,"Require positive person-time per subject");
            if(compare){
                double group=Read(row,extra);
                Require(group==0||group==1,"Exposure must be binary");
                timeBy[int(group)].Add(value);events[int(group)]+=event;
            }
            duration.Add(value);
            ++(event?a:b);
        }else{
            if(diagnostic)scores.emplace_back(low?-value:value,event==1);
            else Require(value==0||value==1,"Exposure must be 0 or 1");
            bool positive=diagnostic?(low?value<=p.probability:value>=p.probability):value==1;
            if(strat){
                auto& l=layers[stratum(row,extra)];
                Require(layers.size()<=256,"Maximum 256 strata");
                ++(positive?(event?l.a:l.b):(event?l.c:l.d));
            }
            ++(positive?(event?a:b):(event?c:d));
        }
    }
    const double n=standard?double(data.rows.size()):a+b+c+d;
    Require(n>0,"No complete records");
    r.outputs["n"]=n;r.outputs["excluded"]=double(data.rows.size())-n;
    auto& t=r.table;
    t.columns.push_back({"measure","Measure",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"estimate","lower95","upper95"});
    using Bounds=std::pair<double,double>;
    auto emit=[&](std::string key,double v,std::optional<Bounds> interval={}){
        Require(std::isfinite(v),"Estimate overflow");
        r.outputs[key]=v;
        t.rows.push_back({t.rows.size()+1,{Cell::Text(key),Number(v),
            interval?Number(interval->first):Cell::Missing(),interval?Number(interval->second):Cell::Missing()}});
    };
    #include "EpiRates.inl"
    if(rate){
        const double pt=duration.Value();
        Require(std::isfinite(pt)&&pt>0,"Person-time overflow");
        emit("events",a);emit("person.time",pt);
        emit(s.method=="epi.incidence"?"incidence.rate":"mortality.rate",a/pt,
             poissonCI(a,pt));
        r.warnings.push_back("Per input time unit. Exact Poisson limits assume independent counts and common rate.");
        return;
    }
    r.outputs["2x2"]=Matrix{2,2,{a,b,c,d}};
    emit(diagnostic?"TP":"a",a);emit(diagnostic?"FP":"b",b);
    emit(diagnostic?"FN":"c",c);emit(diagnostic?"TN":"d",d);
    constexpr double z=1.959963984540054;
    auto proportion=[&](const char* key,double k,double m)->Bounds{
        if(!m){r.warnings.push_back(std::string(key)+" unavailable: empty denominator");return {};}
        double v=k/m,mid=k+z*z/2,h=z*std::sqrt(k*(1-v)+z*z/4);
        Bounds ci{k?(mid-h)/(m+z*z):0,k==m?1:(mid+h)/(m+z*z)};
        emit(key,v,ci);return ci;
    };
    auto ratio=[&](const char* key,double num,double den,double variance){
        if(!den){r.warnings.push_back(std::string(key)+" unavailable: zero denominator");return;}
        double v=num/den;
        if(variance>0){
            double factor=std::exp(z*std::sqrt(variance));
            emit(key,v,Bounds{v/factor,v*factor});
        }else{
            emit(key,v);
            r.warnings.push_back(std::string(key)+" log interval unavailable at boundary");
        }
    };
    const bool interior=a&&b&&c&&d;
    #include "EpiTables.inl"
    if(diagnostic){
        Require(a+c&&b+d,"ROC requires both reference classes");
        if((std::min)(a+c,b+d)<10)r.warnings.push_back("Few positive or negative subjects. AUC precision unreliable.");
        r.warnings.push_back(low?"Representative sample required. Positive if score <= threshold.":"Representative sample required. Positive if score >= threshold.");
        emit("threshold",p.probability);
        proportion("accuracy",a+d,n);
        emit("Youden",a/(a+c)-b/(b+d));
        proportion("sensitivity",a,a+c);proportion("specificity",d,b+d);
        proportion("PPV",a,a+b);proportion("NPV",d,c+d);
        ratio("LR+",a/(a+c),b/(b+d),interior?1/a-1/(a+c)+1/b-1/(b+d):0);
        ratio("LR-",c/(a+c),d/(b+d),interior?1/c-1/(a+c)+1/d-1/(b+d):0);
        size_t comparisons=0;
        std::sort(scores.begin(),scores.end(),[&](const auto& u,const auto& v){
            if((++comparisons&65535)==0)check(-1);
            return u.first>v.first;
        });
        Matrix roc{1,2,{0,0}};
        double tp=0,fp=0;
        Accumulator area,positiveSS,negativeSS;
        Matrix thresholds{0,4,{}};
        double best=-2,bestCut=0;
        for(size_t i=0;i<scores.size();){
            double threshold=scores[i].first,oldTP=tp,oldFP=fp;
            do{
                if(i%1024==0)check(.5+.5*i/n);
                ++(scores[i++].second?tp:fp);
            }while(i<scores.size()&&scores[i].first==threshold);
            area.Add((fp-oldFP)*(tp+oldTP)/2);
            double tpr=tp/(a+c),fpr=fp/(b+d),cut=low?-threshold:threshold;
            if(tpr-fpr>best){best=tpr-fpr;bestCut=cut;}
            thresholds.values.insert(thresholds.values.end(),{cut,tpr,1-fpr,tpr-fpr});++thresholds.rows;
            roc.values.push_back(fp/(b+d));roc.values.push_back(tp/(a+c));++roc.rows;
        }
        double pos=a+c,neg=b+d,auc=area.Value()/(pos*neg);
        // DeLong placements grouped by score, centered before accumulating.
        for(size_t i=1;i<roc.rows;++i){
            if(i%1024==0)check(-1);
            auto j=i*2;
            double f0=roc.values[j-2],f1=roc.values[j],t0=roc.values[j-1],t1=roc.values[j+1];
            double u=1-(f0+f1)/2-auc,v=(t0+t1)/2-auc;
            positiveSS.Add((t1-t0)*u*u);negativeSS.Add((f1-f0)*v*v);
        }
        const double variance=pos>1&&neg>1?positiveSS.Value()/(pos-1)+negativeSS.Value()/(neg-1):0;
        if(variance>1e-30){
            auto half=z*std::sqrt(variance);
            emit("AUC",auc,Bounds{(std::max)(0.,auc-half),(std::min)(1.,auc+half)});
            emit("AUC.SE",std::sqrt(variance));
        }else{emit("AUC",auc);r.warnings.push_back("No reliable AUC interval: degenerate placements or insufficient classes.");}
        emit("exploratory.cut",bestCut);emit("max.Youden",best);
        r.outputs["thresholds"]=std::move(thresholds);
        r.warnings.push_back("Exploratory cut on observed scores only. Validate independently. DeLong normal CI is approximate.");
        r.outputs["roc"]=std::move(roc);
        return;
    }
    r.warnings.push_back("Rows exposed/unexposed, columns outcome 1/0. Crude independent comparisons only. No causal attribution.");
    if(s.method=="epi.casecontrol"||s.method=="epi.mhcc"){
        Require(a+c&&b+d,"Require both cases and controls");
        r.warnings.push_back("Unmatched case-control sampling. Absolute risks unavailable.");
    }else{
        r.warnings.push_back(cohort?"Require initially at-risk subjects, same horizon and complete follow-up.":"Representative cross-section. Prevalence only.");
        if(trial)Require(a+b&&c+d,"Trial comparison requires both intervention and control observations");
        proportion(cohort?"cumulative.incidence":"prevalence",a+c,n);
        auto one=proportion(cohort?"risk.exposed":"prevalence.exposed",a,a+b);
        auto zero=proportion(cohort?"risk.unexposed":"prevalence.unexposed",c,c+d);
        if(a+b&&c+d){
            double u=a/(a+b),v=c/(c+d),diff=u-v;
            emit(cohort?"risk.difference":"prevalence.difference",diff,
                Bounds{diff-std::hypot(u-one.first,zero.second-v),diff+std::hypot(one.second-u,v-zero.first)});
            if(trial){
                r.warnings.insert(r.warnings.begin(),"Randomized intervention 1 vs control 0, adverse endpoint and fixed horizon required.");
                if(diff!=0){
                    double lo=diff-std::hypot(u-one.first,zero.second-v),hi=diff+std::hypot(one.second-u,v-zero.first);
                    std::optional<Bounds> limits;
                    if(lo*hi>0)limits=Bounds{1/std::abs(diff>0?hi:lo),1/std::abs(diff>0?lo:hi)};
                    else r.warnings.push_back("RD interval crosses zero. Reciprocal confidence set unbounded.");
                    emit(diff>0?"NNH":"NNT",1/std::abs(diff),limits);
                }else r.warnings.push_back("NNT undefined at zero difference.");
            }
            if(population){
                Require(s.missing==Missing::Fail,"Population fractions require a complete representative cohort");
                r.warnings.insert(r.warnings.begin(),"AF requires exchangeability, consistency, positivity and representative population. Negative values indicate prevention.");
                if(u){
                    if(interior){
                        double f=std::exp(z*std::sqrt(1/a-1/(a+b)+1/c-1/(c+d)));
                        emit("AF.exposed",diff/u,Bounds{1-v/u*f,1-v/u/f});
                    }else emit("AF.exposed",diff/u);
                }else r.warnings.push_back("AF unavailable: no exposed events.");
                if(a+c){
                    const double overall=(a+c)/n;
                    if(interior){
                        // Multinomial influence variance of log(reference risk / marginal risk).
                        double h=z*std::sqrt((1-v)/(v*(c+d))+(1-overall)/(overall*n)-2*(1-v)/(overall*n));
                        emit("PAF",1-v/overall,Bounds{1-v/overall*std::exp(h),1-v/overall*std::exp(-h)});
                    }else emit("PAF",1-v/overall);
                }else r.warnings.push_back("PAF unavailable: no events.");
            }
            ratio(cohort?"RR":"prevalence.ratio",u,v,interior?1/a-1/(a+b)+1/c-1/(c+d):0);
        }
    }
    if(a+b&&c+d&&a+c&&b+d)
        ratio("OR",a*d,b*c,interior?1/a+1/b+1/c+1/d:0);
    else r.warnings.push_back("OR unavailable: empty margin");
    if((std::min)({a,b,c,d})<5)r.warnings.push_back("Sparse cells. Log intervals may be unreliable.");
}
