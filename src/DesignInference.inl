// Internal statistical registry implementations. Roles use stable column IDs.
bool FactorialQR(const std::string& id){
    return id=="anova.seq"||id=="anova.marginal"||id=="anova.adjusted";
}
void ValidateDesign(const Descriptive& p,bool multi){
    Require(!p.group.empty() && (multi?(p.measures.size()>=2&&p.measures.size()<=17):p.measures.size()==2)
            &&!p.listwise&&!p.tail,"Expected two distinct targets and 1-16 controls, or response and two factors");
    std::set<std::string> used{p.group};
    for(auto& m:p.measures)Require(!m.empty()&&used.insert(m).second,"Duplicate design role");
}
void PartialMulti(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    ValidateDesign(p,true);
    const auto& d=input.Dataset();
    std::vector<size_t> ids{Index(d,p.group)};
    for(auto& name:p.measures)ids.push_back(Index(d,name));
    Design::Columns all(ids.size());
    for(size_t i=0;i<d.rows.size();++i){
        if(i%1024==0)check(-1);
        const auto& row=d.rows[i];
        bool skip=false;
        for(auto j:ids){
            if(Omit(row,{j},r.provenance.missing))skip=true;
            else (void)Read(row,j);
        }
        if(!skip)for(size_t j=0;j<ids.size();++j)all[j].push_back(Read(row,ids[j]));
    }
    const size_t n=all.front().size();
    Require(n>ids.size(),"Nonpositive residual test degrees of freedom");
    for(auto& col:all){
        check(-1);
        double scale=0;
        for(double v:col)scale=(std::max)(scale,std::abs(v));
        int e=0;std::frexp(scale,&e);
        const double origin=std::ldexp(col[0],-e);
        Accumulator sum,norm;
        for(auto& v:col){v=std::ldexp(v,-e)-origin;sum.Add(v);}
        for(auto& v:col){v-=sum.Value()/n;norm.Add(v*v);}
        Require(norm.Value()>0,"Constant or numerically unresolved measure");
        const double length=std::sqrt(norm.Value());
        if(length<1e-12)r.warnings.push_back("Near constant input. Check measurement precision.");
        for(double& v:col)v/=length;
    }
    auto x=std::move(all[0]),y=std::move(all[1]);
    all.erase(all.begin());all[0].assign(n,1.);
    Design::PivotQR qr(std::move(all),[&]{check(-1);});
    x=qr.transform(std::move(x));y=qr.transform(std::move(y));
    Accumulator sx,sy,xy;
    for(size_t i=qr.rank();i<n;++i){sx.Add(x[i]*x[i]);sy.Add(y[i]*y[i]);xy.Add(x[i]*y[i]);}
    Require((std::min)(sx.Value(),sy.Value())>64*std::numeric_limits<double>::epsilon(),"Target collinear with controls");
    double coeff=std::clamp(xy.Value()/std::sqrt(sx.Value()*sy.Value()),-1.,1.);
    double df=double(n-qr.rank()-1);
    Cell t=Cell::Missing(),prob=t;
    if(1-std::abs(coeff)>8*std::numeric_limits<double>::epsilon()){
        t=Number(coeff*std::sqrt(df/((1-coeff)*(1+coeff))));
        double pv=TestTail(t.value,0,df);
        if(pv>0)prob=Number(pv);else r.warnings.push_back("Tail below range");
    }else r.warnings.push_back("Boundary coefficient. Inference withheld.");
    Columns(r.table,{"n","Excluded","df","partialR","t","pTwoSided","rank","condR1"});
    r.table.rows.push_back({1,{Number(double(n)),Number(double(d.rows.size()-n)),Number(df),Number(coeff),
        t,prob,Number(double(qr.rank())),Number(qr.conditionR1())}});
    r.warnings.push_back("Complete cases. Independent multivariate normal observations. Condition of scaled R.");
}

void Factorial(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    ValidateDesign(p,false);
    const auto& d=input.Dataset();
    auto a=Index(d,p.group,false),b=Index(d,p.measures[1],false),y=Index(d,p.measures[0]);
    for(auto j:{a,b}){
        const auto& c=d.columns[j];
        Require(c.valueType!=DatasetValueType::Temporal && c.role!=DatasetColumnRole::RelationId &&
                c.role!=DatasetColumnRole::BranchId,"Expected two categorical factors");
    }
    struct Group {size_t n=0;double origin=0;Accumulator sum;};
    std::map<Cell,size_t> A,B;
    std::map<std::pair<size_t,size_t>,Group> groups;
    size_t n=0;double scale=0;
    auto visit=[&](auto action){
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(-1);
            const auto& row=d.rows[i];
            if(!Omit(row,{a,b,y},r.provenance.missing))action(row.cells[a],row.cells[b],Read(row,y));
        }
    };
    visit([&](const Cell& x,const Cell& z,double value){
        A.try_emplace(x,A.size());B.try_emplace(z,B.size());
        Require(A.size()*B.size()<=128,"Maximum 128 factorial cells");
        scale=(std::max)(scale,std::abs(value));
    });
    Require(A.size()>=2&&B.size()>=2,"Both factors require observed levels");
    int e=0;std::frexp(scale,&e);
    double base=0;
    visit([&](const Cell& x,const Cell& z,double value){
        auto& g=groups[{A.at(x),B.at(z)}];
        double v=std::ldexp(value,-e);
        if(!n++)base=v;
        if(!g.n++)g.origin=v;
        g.sum.Add(v-g.origin);
    });
    Require(groups.size()==A.size()*B.size(),"Empty cell. Full interaction not estimable.");
    Require(n>groups.size(),"No residual degrees of freedom");
    Accumulator residual;
    visit([&](const Cell& x,const Cell& z,double value){
        auto& g=groups.at({A.at(x),B.at(z)});
        double delta=(std::ldexp(value,-e)-g.origin)-g.sum.Value()/g.n;
        residual.Add(delta*delta);
    });
    double err=residual.Value(),de=double(n-groups.size()),mse=err/de;
    Require(mse>0,"Zero or unresolved residual variation");
    if(A.size()<=12&&B.size()<=6){
        Matrix means{A.size(),B.size(),std::vector<double>(groups.size())};
        for(auto& [key,g]:groups)means.values[key.first*B.size()+key.second]=std::ldexp(g.origin+g.sum.Value()/g.n,e);
        r.outputs["cell.means"]=std::move(means);
        for(auto& [value,i]:A)r.warnings.push_back("A"+std::to_string(i+1)+" = "+FormatDatasetCell(d.columns[a],value));
        for(auto& [value,i]:B)r.warnings.push_back("B"+std::to_string(i+1)+" = "+FormatDatasetCell(d.columns[b],value));
    }
    double condition=0;
    // Exact reduction to weighted cell means for full factorial fixed effects.
    auto fit=[&](bool mainA,bool mainB,bool interaction){
        Design::Column response;
        Design::Columns design(1+(mainA?A.size()-1:0)+(mainB?B.size()-1:0)+
            (interaction?(A.size()-1)*(B.size()-1):0));
        for(auto& [key,g]:groups){
            const double w=std::sqrt(double(g.n));
            response.push_back(w*((g.origin-base)+g.sum.Value()/g.n));
            size_t j=0;design[j++].push_back(w);
            auto ca=[&](size_t i){return key.first==A.size()-1?-1.:double(key.first==i);};
            auto cb=[&](size_t i){return key.second==B.size()-1?-1.:double(key.second==i);};
            if(mainA)for(size_t i=0;i<A.size()-1;++i)design[j++].push_back(w*ca(i));
            if(mainB)for(size_t i=0;i<B.size()-1;++i)design[j++].push_back(w*cb(i));
            if(interaction)for(size_t i=0;i<A.size()-1;++i)for(size_t h=0;h<B.size()-1;++h)
                design[j++].push_back(w*ca(i)*cb(h));
        }
        Design::PivotQR qr(std::move(design),[&]{check(-1);});
        condition=(std::max)(condition,qr.conditionR1());
        auto t=qr.transform(std::move(response));
        Accumulator s;
        for(size_t j=qr.rank();j<t.size();++j)s.Add(t[j]*t[j]);
        return s.Value();
    };
    const double total=fit(false,false,false),ab=fit(true,true,false);
    const bool seq=r.provenance.method=="anova.seq",adjusted=r.provenance.method=="anova.adjusted";
    double onlyA=fit(true,false,adjusted);
    double sa=seq?total-onlyA:fit(false,true,adjusted)-(adjusted?0:ab);
    double sb=onlyA-(adjusted?0:ab);
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"df","F","p","SS","MS","partialEta2"});
    auto scaled=[&](double s){
        double value=std::ldexp(s,2*e);
        Require(!s||value!=0,"SS outside scale");
        return Number(value);
    };
    const auto na=Cell::Missing();
    auto term=[&](const char* id,double ss,double df){
        Require(ss>=-128*std::numeric_limits<double>::epsilon()*total,"Unstable nested sum of squares");
        ss=(std::max)(0.,ss);
        double f=ss/df/mse;
        DistributionParameters law{DistributionKind::FisherF};
        law.numeratorDegreesOfFreedom=df;law.denominatorDegreesOfFreedom=de;
        auto tail=SurvivalProbability(law,f);
        Require(tail.valid&&tail.value>=0&&tail.value<=1,"Invalid F tail");
        if(!tail.value)r.warnings.push_back("Tail below range");
        t.rows.push_back({t.rows.size()+1,{Cell::Text(id),Number(df),Number(f),tail.value?Number(tail.value):na,
            scaled(ss),scaled(ss/df),Number(ss/(ss+err))}});
    };
    double da=double(A.size()-1),db=double(B.size()-1);
    term("A",sa,da);term("B",sb,db);term("A x B",ab,da*db);
    t.rows.push_back({4,{Cell::Text("Residual"),Number(de),na,na,scaled(err),scaled(mse),na}});
    t.rows.push_back({5,{Cell::Text("Total"),Number(double(n-1)),na,na,scaled(total+err),na,na}});
    r.outputs["excluded"]=double(d.rows.size()-n);
    r.outputs["rank"]=double(groups.size());r.outputs["maxCondR1"]=condition;
    r.warnings.push_back(seq?"Type I: sequential A then B. Order matters.":adjusted?
        "Type III: sum contrasts, equally weighted marginal means.":"Type II: main effects adjusted without interaction.");
    r.warnings.push_back("Observed levels. Independent normal errors with equal variance. Inspect interaction first.");
}

void CheckLinear(const Descriptive& p){
    Require(!p.group.empty()&&!p.measures.empty()&&p.measures.size()<=16&&!p.tail&&!p.listwise,
            "Select one response and 1-16 quantitative predictors");
    std::set<std::string> roles{p.group};
    for(auto& id:p.measures)Require(!id.empty()&&roles.insert(id).second,"Duplicate model role");
}
void Linear(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    CheckLinear(p);
    Index(input.Dataset(),p.group);
    for(auto& id:p.measures)Index(input.Dataset(),id);
    auto m=FitLinearModelChecked(input.Dataset(),p.group,p.measures,.95,
        r.provenance.missing==Missing::Exclude,[&]{check(-1);});
    Require(m.IsReady(),m.diagnostics.empty()?"Model fit failed":m.diagnostics.front());
    r.warnings=m.warnings;
    r.warnings.insert(r.warnings.end(),m.assumptions.begin(),m.assumptions.end());
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"estimate","SE","t","p","lower95","upper95"});
    const auto na=Cell::Missing();
    for(auto& c:m.coefficients){
        bool test=std::isfinite(c.tStatistic);
        t.rows.push_back({t.rows.size()+1,{Cell::Text(c.columnId),Number(c.estimate),test?Number(c.standardError):na,
            test?Number(c.tStatistic):na,std::isfinite(c.pValue)?Number(c.pValue):na,
            test?Number(c.confidenceInterval.lower):na,test?Number(c.confidenceInterval.upper):na}});
    }
    r.outputs["n"]=double(m.observationCount);r.outputs["excluded"]=double(m.excludedObservationCount);
    r.outputs["rank"]=double(m.rank);r.outputs["condR1"]=m.scaledConditionR1;
    r.outputs["R2"]=m.rSquared;r.outputs["adjustedR2"]=m.adjustedRSquared;
    r.outputs["residualSE"]=m.residualStandardError;
    double df=double(p.measures.size()),ss=(std::max)(0.,m.totalSumOfSquares-m.residualSumOfSquares);
    r.outputs["anova.dfSS"]=Matrix{3,2,{df,ss,m.degreesOfFreedom,m.residualSumOfSquares,
        double(m.observationCount-1),m.totalSumOfSquares}};
    if(std::isfinite(m.coefficients.front().tStatistic)){
        double f=(ss/df)/(m.residualSumOfSquares/m.degreesOfFreedom);
        DistributionParameters law{DistributionKind::FisherF};
        law.numeratorDegreesOfFreedom=df;law.denominatorDegreesOfFreedom=m.degreesOfFreedom;
        auto tail=SurvivalProbability(law,f);
        Require(std::isfinite(f)&&tail.valid,"Model F not representable");
        r.outputs["F"]=f;
        if(tail.value>0)r.outputs["modelP"]=tail.value;
        else r.warnings.push_back("Model tail below range");
    }
    // Preserve stable uint64 row identities exactly across the numeric matrix codec.
    Matrix rows{m.observationCount,4,{}};rows.values.reserve(4*m.observationCount);
    for(size_t i=0;i<m.observationCount;++i){
        if(i%1024==0)check(-1);
        rows.values.insert(rows.values.end(),{double(m.rowIds[i]>>32),double(uint32_t(m.rowIds[i])),
            m.fittedValues[i],m.residuals[i]});
    }
    r.outputs["row.hi.lo.fit.residual"]=std::move(rows);
    const size_t dim=m.rank;
    r.outputs["prediction.map"]=Matrix{dim,dim,m.coordinateMap};
    r.outputs["prediction.center"]=m.centers;
    r.outputs["prediction.beta"]=m.centeredBeta;
    if(!m.robustSE.empty())r.outputs["HC.SE"]=Matrix{4,dim,std::move(m.robustSE)};
    r.outputs["vif"]=m.vif;
    std::vector<double> tolerance;
    for(double v:m.vif)tolerance.push_back(1/v);
    r.outputs["tolerance"]=std::move(tolerance);
    Matrix diagnostics{m.observationCount,6,{}};
    diagnostics.values.reserve(m.observationCount*6);
    for(size_t i=0;i<m.observationCount;++i){
        if(i%1024==0)check(-1);
        double h=m.leverage[i],s=0,deleted=0,cook=0;
        bool valid=std::isfinite(m.coefficients[0].tStatistic)&&1-h>1e-10,external=false;
        if(valid){
            s=m.residuals[i]/m.residualStandardError/std::sqrt(1-h);
            cook=s*s*h/(dim*(1-h));
            external=m.degreesOfFreedom>1&&m.degreesOfFreedom-s*s>1e-10*m.degreesOfFreedom;
            if(external)deleted=s*std::sqrt((m.degreesOfFreedom-1)/(m.degreesOfFreedom-s*s));
        }
        diagnostics.values.insert(diagnostics.values.end(),{h,s,deleted,cook,double(valid),double(external)});
    }
    std::vector<double> residuals;
    for(size_t i=0;i<diagnostics.rows;++i)if(diagnostics.values[i*6+4])residuals.push_back(diagnostics.values[i*6+1]);
    if(residuals.size()>1){
        check(-1);
        std::sort(residuals.begin(),residuals.end());
        Matrix qq{(std::min)(size_t(512),residuals.size()),2,{}};
        DistributionParameters normal{DistributionKind::Normal};
        for(size_t i=0;i<qq.rows;++i){
            size_t j=i*(residuals.size()-1)/(qq.rows-1);
            auto q=Quantile(normal,(j+.5)/residuals.size());
            Require(q.valid,"Normal quantile unavailable");
            qq.values.insert(qq.values.end(),{q.value,residuals[j]});
        }
        r.outputs["qq"]=std::move(qq);
    }
    r.outputs["influence"]=std::move(diagnostics);
}
