// H7-KM. One observation per subject, common origin and independent right censoring.
void CheckSurvival(const Descriptive& p){
    Require(p.measures.size()==1||p.measures.size()==2,"Select time, event and optionally a two-level group");
    CheckGroup(p,p.measures.size()==2);
    Require(p.terms.factor.empty()&&p.terms.reference.empty()&&p.terms.offset.empty()&&
        !p.terms.quadratic&&!p.terms.interaction&&!p.terms.sumCoding&&!p.terms.exposure,"Unsupported survival options");
}
void KaplanMeier(Result& r,const Input& input,Check check){
    const auto& spec=r.provenance;
    const auto& p=std::get<Descriptive>(spec.parameters);
    CheckSurvival(p);
    const auto& d=input.Dataset();
    auto time=Index(d,p.measures[0]),event=Index(d,p.group,false);
    bool binary=d.columns[event].valueType==DatasetValueType::Boolean;
    Require(binary||IsMeasureCandidate(d.columns[event]),"Event must be Boolean or numeric 0/1");
    bool grouped=p.measures.size()==2;
    size_t group=grouped?Index(d,p.measures[1],false):0;
    if(grouped){
        const auto& c=d.columns[group];
        Require((c.valueType==DatasetValueType::Textual||c.valueType==DatasetValueType::Categorical||
            c.valueType==DatasetValueType::Ordinal)&&c.role!=DatasetColumnRole::RelationId&&
            c.role!=DatasetColumnRole::BranchId,"Group must be text or declared category");
    }
    struct Counts {size_t deaths[2]{},censored[2]{};};
    std::map<double,Counts> times;
    std::vector<std::string> names;
    size_t risk[2]{};
    for(size_t i=0;i<d.rows.size();++i){
        if(i%1024==0)check(-1);
        const auto& row=d.rows[i];
        bool skip=Omit(row,{time,event},spec.missing);
        if(grouped&&Omit(row,{group},spec.missing))skip=true;
        if(skip)continue;
        double t=Read(row,time),e=binary?double(row.cells[event].BooleanValue().value()):Read(row,event);
        Require(t>=0&&(e==0||e==1),"Require time >= 0 and event 1 or censored 0");
        const auto& key=grouped?row.cells[group].textValue:std::string("All");
        Require(!key.empty(),"Empty stratum");
        auto a=size_t(std::find(names.begin(),names.end(),key)-names.begin());
        Require(a<2,"Only two-group log-rank supported");
        if(a==names.size())names.push_back(key);
        auto& c=times[t];
        if(e)++c.deaths[a];else ++c.censored[a];
        ++risk[a];
    }
    Require(names.size()==(grouped?2:1),"No complete observations or missing group");
    r.outputs["n"]=double(risk[0]+risk[1]);
    r.outputs["excluded"]=double(d.rows.size()-risk[0]-risk[1]);
    auto labels=names;
    if(grouped){
        for(const auto& level:d.columns[group].categories)
            for(size_t i=0;i<names.size();++i)
                if(names[i]==level.id&&!level.displayName.empty())labels[i]=level.displayName;
        if(labels[0]==labels[1])labels=names;
    }
    auto& table=r.table;
    table.columns.push_back({"stratum","Stratum",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(table,{"time","risk","events","censored","survival","variance","lower95","upper95"});
    Accumulator oe,var,green[2];
    double survival[]{1,1};
    bool reached[2]{};
    size_t pos=0;
    for(const auto& [t,c]:times){
        if(pos++%512==0)check(double(pos)/times.size());
        double n=double(risk[0]+risk[1]),events=double(c.deaths[0]+c.deaths[1]);
        if(grouped&&n>1){
            double a=risk[0]/n,b=risk[1]/n;
            oe.Add(c.deaths[0]-events*a);
            var.Add(events*a*b*(n-events)/(n-1));
        }
        for(size_t g=0;g<names.size();++g){
            double y=double(risk[g]),k=double(c.deaths[g]),z=double(c.censored[g]);
            if(k+z==0)continue;
            auto& s=survival[g];
            s*=(y-k)/y;
            if(k<y)green[g].Add(k/(y*(y-k)));
            Cell lo=Cell::Missing(),hi=Cell::Missing();
            if(s>0&&s<1){
                double h=-std::log(s),delta=1.959963984540054*std::sqrt(green[g].Value())/h;
                lo=Number(std::exp(-h*std::exp(delta)));
                hi=Number(std::exp(-h*std::exp(-delta)));
            }
            table.rows.push_back({table.rows.size()+1,{Cell::Text(labels[g]),Number(t),Number(y),Number(k),
                Number(z),Number(s),s>0?Number(s*s*green[g].Value()):Cell::Missing(),lo,hi}});
            if(!reached[g]&&s<=.5){
                r.outputs["median."+std::to_string(g+1)]=t;
                reached[g]=true;
            }
            risk[g]-=c.deaths[g]+c.censored[g];
        }
    }
    for(size_t g=0;g<names.size();++g){
        r.warnings.push_back("Stratum "+std::to_string(g+1)+" = "+labels[g]+(labels[g]==names[g]?"":" ["+names[g]+"]")+(reached[g]?"":" (median not reached)"));
    }
    if(grouped){
        if(var.Value()>0){
            double q=oe.Value()*oe.Value()/var.Value();
            r.outputs["logRankChi2"]=q;
            r.outputs["logRankP"]=std::erfc(std::sqrt(q/2));
            r.outputs["df"]=1.;
            r.warnings.push_back("Asymptotic log-rank test. Sparse events can invalidate the approximation.");
        }else r.warnings.push_back("Log-rank unavailable: no informative event contrast.");
    }
    r.warnings.push_back("Independent right censoring. Events before tied censoring. Pointwise log-log CI unavailable at 0 and 1.");
}
