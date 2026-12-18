// Shared numeric design for expanded OLS, Bernoulli/logit and Poisson/log.
bool ExtendedModel(const std::string& id){
    return id=="model.cox"||id=="model.linear"||id=="model.logit"||id=="model.poisson";
}
void ValidateModel(const Descriptive& p,const std::string& method){
    auto& t=p.terms;
    Require(!p.group.empty()&&(!p.measures.empty()||!t.factor.empty())&&p.measures.size()<=16&&
            !p.listwise&&!p.tail,"Select an outcome and predictors");
    std::set<std::string> seen{p.group};
    for(auto& id:p.measures)Require(!id.empty()&&seen.insert(id).second,"Duplicate predictor");
    if(!t.factor.empty())Require(seen.insert(t.factor).second&&!t.reference.empty(),"Specify a distinct factor and reference level");
    else Require(!t.sumCoding&&t.reference.empty(),"Coding requires a factor");
    if(t.interaction)Require(p.measures.size()>=(t.factor.empty()?2:1),"Interaction needs two predictors");
    if(t.quadratic)Require(!p.measures.empty(),"Quadratic term requires numeric predictor");
    if(method=="model.cox")Require(!t.event.empty()&&seen.insert(t.event).second,"Select a distinct event indicator");
    else Require(t.event.empty()&&!t.breslow,"Unexpected survival options");
    if(!t.offset.empty())Require(method=="model.poisson"&&seen.insert(t.offset).second,"Invalid offset role");
    else Require(!t.exposure,"Missing exposure column");
}
struct ModelData {
    Design::Columns x;
    Design::Column y,offset,event;
    std::vector<std::string> names;
    std::vector<uint64_t> ids;
};
ModelData MakeDesign(const Input& input,const Specification& spec,Check check){
    auto& p=std::get<Descriptive>(spec.parameters);
    ValidateModel(p,spec.method);
    auto& t=p.terms;
    auto& d=input.Dataset();
    const bool binary=spec.method=="model.logit",count=spec.method=="model.poisson";
    auto response=Index(d,p.group,false);
    const bool boolean=d.columns[response].valueType==DatasetValueType::Boolean;
    Require((binary&&boolean)||IsMeasureCandidate(d.columns[response]),"Expected numeric response or binary Boolean");
    std::vector<size_t> numeric;
    for(auto& id:p.measures)numeric.push_back(Index(d,id));
    size_t factor=0,offset=0;
    if(!t.factor.empty()){
        factor=Index(d,t.factor,false);
        auto& c=d.columns[factor];
        Require((c.valueType==DatasetValueType::Textual||c.valueType==DatasetValueType::Categorical||
            c.valueType==DatasetValueType::Ordinal)&&c.role!=DatasetColumnRole::RelationId&&
            c.role!=DatasetColumnRole::BranchId,"Use a text or declared factor, not an identifier");
    }
    if(!t.offset.empty())offset=Index(d,t.offset);
    size_t event=0;
    bool eventBool=false;
    if(!t.event.empty()){
        event=Index(d,t.event,false);
        eventBool=d.columns[event].valueType==DatasetValueType::Boolean;
        Require(eventBool||IsMeasureCandidate(d.columns[event]),"Expected Boolean or 0/1 event");
    }
    ModelData m;
    m.names={"(intercept)"};
    m.names.insert(m.names.end(),p.measures.begin(),p.measures.end());
    m.x.resize(m.names.size());
    std::set<std::string> levels;
    std::vector<size_t> retained;
    for(size_t i=0;i<d.rows.size();++i){
        if(i%512==0)check(-1);
        auto& row=d.rows[i];
        bool omit=false;
        auto read=[&](size_t j){
            if(Omit(row,{j},spec.missing)){omit=true;return 0.;}
            return Read(row,j);
        };
        double y=0;
        if(boolean){
            if(Omit(row,{response},spec.missing))omit=true;
            else y=row.cells[response].BooleanValue().value()?1:0;
        }else y=read(response);
        Require(!binary||y==0||y==1,"Logit requires 0/1 or Boolean");
        Require(!count||(y>=0&&y==std::floor(y)&&y<=1e9),"Count must be an integer in [0, 1e9]");
        double off=0;
        if(!t.offset.empty()){
            if(Omit(row,{offset},spec.missing))omit=true;
            else{
                off=Read(row,offset);
                if(t.exposure){Require(off>0,"Exposure must be positive");off=std::log(off);}
                Require(std::abs(off)<=600,"Offset outside supported range");
            }
        }
        if(!t.factor.empty()&&Omit(row,{factor},spec.missing))omit=true;
        double values[16]{};
        for(size_t j=0;j<numeric.size();++j)values[j]=read(numeric[j]);
        double status=0;
        if(!t.event.empty()){
            if(Omit(row,{event},spec.missing))omit=true;
            else status=eventBool?double(row.cells[event].BooleanValue().value()):Read(row,event);
            Require(y>=0&&(status==0||status==1),"Time must be nonnegative and event must be 0/1");
        }
        if(omit)continue;
        if(!t.event.empty())m.event.push_back(status);
        if(!t.factor.empty()){
            auto& key=row.cells[factor].textValue;
            Require(!key.empty(),"Empty factor identity");
            levels.insert(key);Require(levels.size()<=16,"Factor supports up to 16 observed levels");
            retained.push_back(i);
        }
        m.ids.push_back(row.stableId);m.y.push_back(y);m.offset.push_back(off);
        m.x[0].push_back(1);
        for(size_t j=0;j<numeric.size();++j)m.x[j+1].push_back(values[j]);
    }
    auto add=[&](std::string name,auto value){
        Require(m.x.size()<=16&&std::find(m.names.begin(),m.names.end(),name)==m.names.end(),"Too many or duplicate design terms");
        Design::Column col;col.reserve(m.y.size());
        for(size_t i=0;i<m.y.size();++i){
            if(i%2048==0)check(-1);
            double v=value(i);Require(std::isfinite(v),"Nonfinite design term");col.push_back(v);
        }
        m.names.push_back(std::move(name));m.x.push_back(std::move(col));
    };
    if(!t.factor.empty()){
        Require(levels.size()>1&&levels.contains(t.reference),"Reference not found in complete rows or only one level");
        for(auto& level:levels)if(level!=t.reference){
            add(t.factor+"["+level+"]",[&](size_t i){
                const auto& key=d.rows[retained[i]].cells[factor].textValue;
                return key==level?1.:t.sumCoding&&key==t.reference?-1.:0.;
            });
        }
    }
    if(t.interaction){
        size_t first=t.factor.empty()?2:1+numeric.size(),end=t.factor.empty()?3:m.x.size();
        for(size_t j=first;j<end;++j)add(m.names[1]+"*"+m.names[j],[&](size_t i){return m.x[1][i]*m.x[j][i];});
    }
    if(t.quadratic)add(m.names[1]+"^2",[&](size_t i){return m.x[1][i]*m.x[1][i];});
    Require(m.y.size()>m.x.size(),"Insufficient model residual degrees of freedom");
    return m;
}
void ExpandedLinear(Result& r,const Input& input,Check check){
    auto m=MakeDesign(input,r.provenance,check);
    auto& p=std::get<Descriptive>(r.provenance.parameters);
    TypedDataset d;d.sourceId=input.Dataset().sourceId;
    Descriptive roles;roles.group=p.group;
    d.columns.push_back({p.group,p.group,DatasetColumnRole::Value,DatasetValueType::Numeric});
    for(size_t j=1;j<m.x.size();++j){
        roles.measures.push_back(m.names[j]);
        d.columns.push_back({m.names[j],m.names[j],DatasetColumnRole::Value,DatasetValueType::Numeric});
    }
    for(size_t i=0;i<m.y.size();++i){
        if(i%512==0)check(-1);
        DatasetRow row;row.stableId=m.ids[i];row.cells.reserve(m.x.size());
        row.cells.push_back(Number(m.y[i]));
        for(size_t j=1;j<m.x.size();++j)row.cells.push_back(Number(m.x[j][i]));
        d.rows.push_back(std::move(row));
    }
    auto original=r.provenance;
    r.provenance.parameters=roles;
    Linear(r,Input({input.Id(),L"Model design",input.Revision(),std::move(d),{}}),check);
    r.provenance=std::move(original);
    r.outputs["excluded"]=double(input.Dataset().rows.size()-m.y.size());
}


void Generalized(Result& r,const Input& input,Check check){
    auto m=MakeDesign(input,r.provenance,check);
    bool binary=r.provenance.method=="model.logit";
    const size_t n=m.y.size(),p=m.x.size();
    Accumulator events,exposure;
    for(size_t i=0;i<n;++i){events.Add(m.y[i]);exposure.Add(std::exp(m.offset[i]));}
    Require(events.Value()>0&&(!binary||events.Value()<n),"No event variation or zero total count");
    Design::Column beta(p),center(p);
    for(size_t j=1;j<p;++j){
        Accumulator sum;
        for(double v:m.x[j])sum.Add(v/n);
        center[j]=sum.Value();
        for(double& v:m.x[j])v-=center[j];
    }
    beta[0]=binary?std::log(events.Value()/(n-events.Value())):std::log(events.Value())-std::log(exposure.Value());
    Design::Column fitted(n),score(n),weights(n);
    auto evaluate=[&](const Design::Column& b,bool store){
        Accumulator likelihood;
        for(size_t i=0;i<n;++i){
            if(i%1024==0)check(-1);
            double eta=m.offset[i];
            for(size_t j=0;j<p;++j)eta=std::fma(m.x[j][i],b[j],eta);
            if(!std::isfinite(eta)||std::abs(eta)>(binary?500:600))return -std::numeric_limits<double>::infinity();
            const double y=m.y[i];
            double mu=0,w=0,u=0;
            if(binary){
                double z=std::exp(-std::abs(eta));
                mu=eta>=0?1/(1+z):z/(1+z);
                w=z/((1+z)*(1+z));
                u=y?(eta>=0?z:1)/(1+z):-mu;
                likelihood.Add((y? (std::min)(eta,0.):-(std::max)(eta,0.))-std::log1p(z));
            }else{
                w=mu=std::exp(eta);u=y-mu;
                likelihood.Add(y*eta-mu-std::lgamma(y+1));
            }
            if(store){fitted[i]=mu;weights[i]=std::sqrt(w);score[i]=u/weights[i];}
        }
        return likelihood.Value();
    };
    double nullLL=evaluate(beta,true),ll=nullLL;
    Require(std::isfinite(ll),"Invalid null likelihood or exposure range");
    std::optional<Design::PivotQR> info;
    unsigned iter=0;
    for(;iter<80;++iter){
        check(double(iter)/80);
        auto wx=m.x;
        for(auto& col:wx)for(size_t i=0;i<n;++i)col[i]*=weights[i];
        info.emplace(std::move(wx),[&]{check(-1);});
        auto delta=info->coefficients(score);
        double etaStep=0,wrong=0;
        for(size_t i=0;i<n;++i){
            double v=0;
            for(size_t j=0;j<p;++j)v=std::fma(m.x[j][i],delta[j],v);
            Require(std::isfinite(v),"Nonfinite Fisher step");
            etaStep=(std::max)(etaStep,std::abs(v));
            if(binary)wrong=(std::max)(wrong,m.y[i]?-v:v);
        }
        if(binary&&etaStep>1e-6&&wrong<=1e-11*etaStep)
            throw std::invalid_argument("Complete or quasi separation. No finite logistic estimate.");
        if(etaStep<1e-9)break;
        bool accepted=false;
        for(double scale=1;scale>=1./65536;scale*=.5){
            auto trial=beta;
            for(size_t j=0;j<p;++j)trial[j]+=scale*delta[j];
            double next=evaluate(trial,false);
            if(std::isfinite(next)&&next>=ll-1e-13*(1+std::abs(ll))){
                beta=std::move(trial);ll=evaluate(beta,true);accepted=true;break;
            }
        }
        Require(accepted,"IRLS line search failed. Check predictor scaling or separation.");
    }
    Require(iter<80,"No convergence. Check separation and scaling.");
    auto se=info->standardFactors();
    auto origin=center;origin[0]=1;
    for(size_t j=1;j<p;++j){
        beta[0]=std::fma(-center[j],beta[j],beta[0]);origin[j]=-center[j];
    }
    se[0]=0;
    for(double v:info->coordinates(origin))se[0]=std::hypot(se[0],v);
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"estimate","SE","z","p","lower95","upper95",binary?"OR":"IRR","ratioLower","ratioUpper"});
    auto ratio=[&](double v){
        double z=std::exp(v);
        if(std::isfinite(z)&&z>0)return Number(z);
        r.warnings.push_back("Exponentiated coefficient outside range");return Cell::Missing();
    };
    for(size_t j=0;j<p;++j){
        Require(se[j]>0&&std::isfinite(se[j]),"Unresolved information matrix");
        double z=beta[j]/se[j],prob=TestTail(z,0),h=1.959963984540054*se[j];
        if(!prob)r.warnings.push_back("Wald probability below numeric range");
        t.rows.push_back({j+1,{Cell::Text(m.names[j]),Number(beta[j]),Number(se[j]),Number(z),
            prob?Number(prob):Cell::Missing(),Number(beta[j]-h),Number(beta[j]+h),ratio(beta[j]),
            ratio(beta[j]-h),ratio(beta[j]+h)}});
    }
    Matrix rows{n,4,{}};rows.values.reserve(n*4);
    Accumulator dev,pearson;
    for(size_t i=0;i<n;++i){
        if(i%1024==0)check(-1);
        auto y=m.y[i],mu=fitted[i];
        if(!binary){
            double d=y?(y*std::log(y/mu)-(y-mu)):mu;
            dev.Add(2*(std::max)(0.,d));
        }
        pearson.Add(score[i]*score[i]);
        rows.values.insert(rows.values.end(),{double(m.ids[i]>>32),double(uint32_t(m.ids[i])),mu,y-mu});
    }
    double lr=(std::max)(0.,2*(ll-nullLL));
    DistributionParameters chi{DistributionKind::ChiSquare};chi.degreesOfFreedom=double(p-1);
    auto test=SurvivalProbability(chi,lr);
    Require(test.valid&&std::isfinite(pearson.Value()),"Likelihood or dispersion outside range");
    r.outputs["LR"]=lr;
    if(test.value>0)r.outputs["lrP"]=test.value;else r.warnings.push_back("LR tail below range");
    r.outputs["n"]=double(n);r.outputs["df"]=double(n-p);
    r.outputs["rank"]=double(p);r.outputs["condR1"]=info->conditionR1();
    r.outputs["excluded"]=double(input.Dataset().rows.size()-n);
    r.outputs["logLik"]=ll;r.outputs["nullLogLik"]=nullLL;
    r.outputs["AIC"]=2*p-2*ll;r.outputs["BIC"]=p*std::log(double(n))-2*ll;
    r.outputs["deviance"]=binary?-2*ll:dev.Value();
    r.outputs["pearsonDispersion"]=pearson.Value()/(n-p);
    r.outputs["iterations"]=double(iter);r.outputs["converged"]=1.;
    r.outputs["row.hi.lo.fit.residual"]=std::move(rows);
    r.warnings.push_back(binary?"IRLS converged. Event = 1. Wald intervals assume independent Bernoulli observations.":
        "IRLS converged. Inspect dispersion and excess zeros. Poisson SE assumes conditional variance equals mean.");
}
