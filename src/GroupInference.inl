// H5-PART and H5-ONE. Included inside the statistical engine's internal namespace.
bool GroupMethod(const std::string& id){
    return id=="model.ols"||id=="anova.tukey"||id=="anova.games"||id=="partial.multi"||id=="anova.seq"||id=="anova.marginal"||id=="anova.adjusted"||id=="partial.r1" || id=="anova.one" || id=="anova.welch" || id=="anova.levene" || id=="anova.bf" || id=="anova.two" || id=="rank.kw" || id=="rank.friedman";
}
void CheckGroup(const Descriptive& p,bool partial,bool repeated=false){
    Require(!p.group.empty() && (repeated?(p.measures.size()>=3&&p.measures.size()<=32):p.measures.size()==(partial?2:1)) && !p.listwise && !p.tail,
            "Select a distinct factor/control and the required measurements");
    std::set<std::string> ids{p.group};
    for(auto& m:p.measures)Require(!m.empty()&&ids.insert(m).second,"Roles must use distinct columns");
}
bool Omit(const DatasetRow& row,std::initializer_list<size_t> cols,Missing missing){
    bool skip=false;
    for(auto j:cols){
        const auto& c=row.cells.at(j);
        if(c.status==DatasetCellStatus::Missing && missing==Missing::Exclude)skip=true;
        else Require(c.status==DatasetCellStatus::Finite,"Missing or invalid observation in selected columns");
    }
    return skip;
}
void Partial(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    CheckGroup(p,true);
    const auto& d=input.Dataset();
    auto x=Index(d,p.measures[0]),y=Index(d,p.measures[1]),z=Index(d,p.group);
    std::vector<double> a,b,c;
    for(size_t i=0;i<d.rows.size();++i){
        if(i%1024==0)check(-1);
        const auto& row=d.rows[i];
        if(Omit(row,{x,y,z},r.provenance.missing))continue;
        a.push_back(Read(row,x));b.push_back(Read(row,y));c.push_back(Read(row,z));
    }
    const auto n=a.size();
    Require(n>=4,"Partial correlation needs at least four complete triples");
    auto dot=[](const auto& u,const auto& v){
        Accumulator sum;
        for(size_t i=0;i<u.size();++i)sum.Add(u[i]*v[i]);
        return sum.Value();
    };
    auto normalize=[&](auto& v){
        double scale=0;
        for(double u:v)scale=(std::max)(scale,std::abs(u));
        int e=0;std::frexp(scale,&e);
        double origin=std::ldexp(v.front(),-e);
        Accumulator sum;
        for(double& u:v){u=std::ldexp(u,-e)-origin;sum.Add(u);}
        for(double& u:v)u-=sum.Value()/n;
        const auto length=std::sqrt(dot(v,v));
        Require(length>0,"Constant variable or control");
        for(double& u:v)u/=length;
    };
    normalize(c);
    for(auto* v:{&a,&b}){
        check(-1);normalize(*v);
        for(int pass=0;pass<2;++pass){
            const auto coef=dot(*v,c);
            for(size_t i=0;i<n;++i)(*v)[i]-=coef*c[i];
        }
        Require(dot(*v,*v)>64*std::numeric_limits<double>::epsilon(),"Nearly collinear with control");
        normalize(*v);
    }
    const double corr=std::clamp(dot(a,b),-1.,1.),df=double(n-3);
    Columns(r.table,{"n","Excluded","df","partialR","t","pTwoSided"});
    Cell t=Cell::Missing(),prob=t;
    if(1-std::abs(corr)>8*std::numeric_limits<double>::epsilon()){
        t=Number(corr*std::sqrt(df/((1-corr)*(1+corr))));
        auto pv=TestTail(t.value,0,df);
        if(pv>0)prob=Number(pv);else r.warnings.push_back("Tail below numeric range");
    }else r.warnings.push_back("Boundary coefficient. Inference withheld.");
    r.table.rows.push_back({1,{Number(double(n)),Number(double(d.rows.size()-n)),Number(df),Number(corr),t,prob}});
    r.warnings.push_back("Complete triples. Linear control, independent multivariate normal observations.");
}
void OneWay(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    CheckGroup(p,false);
    const bool games=r.provenance.method=="anova.games";
    const bool post=games||r.provenance.method=="anova.tukey";
    const bool welch=games||r.provenance.method=="anova.welch";
    const auto& d=input.Dataset();
    const bool median=r.provenance.method=="anova.bf";
    const bool diagnostic=median || r.provenance.method=="anova.levene";
    const auto y=Index(d,p.measures[0]),g=Index(d,p.group,false);
    const auto& factor=d.columns[g];
    Require(factor.role!=DatasetColumnRole::RelationId && factor.role!=DatasetColumnRole::BranchId &&
            factor.valueType!=DatasetValueType::Temporal,"Expected a categorical factor, not an ID or time");
    struct Group {size_t n=0;double origin=0,mean=0,ss=0,w=0;Accumulator sum,sq;};
    std::map<Cell,Group> groups;
    size_t n=0;
    double scale=0;
    auto visit=[&](auto action){
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(-1);
            const auto& row=d.rows[i];
            if(!Omit(row,{g,y},r.provenance.missing))action(row.cells[g],Read(row,y));
        }
    };
    visit([&](const Cell&,double v){++n;scale=(std::max)(scale,std::abs(v));});
    int e=0;std::frexp(scale,&e);
    struct Center { double origin=0,offset=0;std::vector<double> values;Accumulator total;size_t count=0; };
    std::map<Cell,Center> centers;
    if(diagnostic){
        visit([&](const Cell& key,double v){
            auto& center=centers[key];
            Require(centers.size()<=10000,"Too many factor levels");
            double scaled=std::ldexp(v,-e);
            if(!center.count++)center.origin=scaled;
            double diff=scaled-center.origin;
            if(median)center.values.push_back(diff);
            else center.total.Add(diff);
        });
        for(auto& [key,c]:centers){
            check(-1);
            Require(c.count>=2,"Each level needs two observations for a dispersion test");
            if(median){
                auto& x=c.values;
                std::sort(x.begin(),x.end());
                c.offset=(x[(c.count-1)/2]+x[c.count/2])/2;
            }else c.offset=c.total.Value()/c.count;
        }
    }
    auto transform=[&](const Cell& key,double v){
        double scaled=std::ldexp(v,-e);
        if(!diagnostic)return scaled;
        const auto& c=centers.at(key);
        return std::abs((scaled-c.origin)-c.offset);
    };
    Accumulator all;
    double base=0;
    visit([&](const Cell& key,double v){
        if(groups.empty())base=transform(key,v);
        auto& a=groups[key];
        Require(groups.size()<=10000,"Too many factor levels");
        double t=transform(key,v);
        if(!a.n++)a.origin=t;
        a.sum.Add(t-a.origin);all.Add(t-base);
    });
    const size_t k=groups.size();
    Require(k>=2&&n>k,"Need at least two observed levels and positive residual df");
    if(factor.categories.size()>k)r.warnings.push_back("Unused levels excluded");
    const double grand=all.Value()/n;
    Accumulator between,within;
    for(auto& [key,a]:groups){
        a.mean=(a.origin-base)+a.sum.Value()/a.n;
        between.Add(a.n*(a.mean-grand)*(a.mean-grand));
    }
    visit([&](const Cell& key,double v){
        auto& a=groups.at(key);
        const double delta=(transform(key,v)-a.origin)-a.sum.Value()/a.n;
        a.sq.Add(delta*delta);
    });
    double minRatio=std::numeric_limits<double>::infinity();
    for(auto& [key,a]:groups){
        within.Add(a.ss=a.sq.Value());
        if(welch){
            Require(a.n>=2 && a.ss>0,"Welch needs n >= 2 and positive variance in every group");
            a.w=a.ss/(a.n-1)/a.n;
            Require(a.w>0,"Group variance outside range");
            minRatio=(std::min)(minRatio,a.w);
        }else if(a.n==1||a.ss==0){
            if(r.warnings.size()<2)r.warnings.push_back("Singleton or constant group. Check variance assumption.");
        }
    }
    const double B=between.Value(),W=within.Value(),df1=double(k-1),dfE=double(n-k),mse=W/dfE;
    Require(mse>0,"No residual variance");
    if(post){
        Require(k<=12,"Post-hoc analysis supports up to 12 observed levels");
        auto& table=r.table;
        for(auto id:{"A","B"}){
            auto col=factor;col.id=id;col.displayName=id;table.columns.push_back(col);
        }
        Columns(table,{"diff","pAdjusted","lower95","upper95","q","df","SEdiff","nA","nB"});
        std::vector<decltype(groups.cbegin())> levels;
        if(factor.valueType==DatasetValueType::Ordinal){
            for(const auto& c:factor.categories){
                auto it=groups.find(Cell::Category(c.id));
                if(it!=groups.end())levels.push_back(it);
            }
        }else for(auto it=groups.cbegin();it!=groups.cend();++it)levels.push_back(it);
        Require(levels.size()==k,"Unresolved factor levels");
        auto poll=[&]{check(-1);};
        double critical=games?0:Range::critical95(int(k),dfE,poll);
        bool balanced=true;
        for(size_t i=0;i<k;++i)for(size_t j=i+1;j<k;++j){
            check(double(table.rows.size())/(k*(k-1)/2));
            auto& x=levels[i]->second;auto& z=levels[j]->second;
            balanced&=x.n==z.n;
            const double va=games?x.w:mse/x.n,vb=games?z.w:mse/z.n;
            const double sum=va+vb,ratio=va/sum,other=vb/sum;
            const double df=games?1/(ratio*ratio/(x.n-1)+other*other/(z.n-1)):dfE;
            const double diff=(x.origin-z.origin)+(x.sum.Value()/x.n-z.sum.Value()/z.n);
            const double se=std::sqrt(sum*.5),q=std::abs(diff)/se;
            if(games)critical=Range::critical95(int(k),df,poll);
            auto pv=Range::survival(q,int(k),df);
            if(pv<1e-14)r.warnings.push_back("Adjusted tail below validated range. Probability withheld.");
            auto physical=[&](double v){
                auto value=std::ldexp(v,e);
                Require(v==0||value!=0,"Comparison below numeric range");
                return Number(value);
            };
            table.rows.push_back({table.rows.size()+1,{levels[i]->first,levels[j]->first,
                physical(diff),pv>=1e-14?Number(pv):Cell::Missing(),physical(diff-critical*se),
                physical(diff+critical*se),Number(q),Number(df),physical(std::sqrt(sum)),
                Number(double(x.n)),Number(double(z.n))}});
        }
        r.outputs["excluded"]=double(d.rows.size()-n);
        r.warnings.push_back(games?"Games-Howell. Independent normal groups. Approximate simultaneous 95% intervals.":
            balanced?"Tukey HSD. Common variance, simultaneous 95% intervals.":"Tukey-Kramer. Common variance, simultaneous 95% intervals.");
        return;
    }
    double F=B/df1/mse,df2=dfE;
    if(welch){
        Accumulator weights,total;
        for(auto& [key,a]:groups){
            a.w=minRatio/a.w;
            Require(a.w>0,"Relative precision outside range");
            weights.Add(a.w);total.Add(a.w*a.mean);
        }
        const auto mean=total.Value()/weights.Value();
        Accumulator q,u;
        for(const auto& [key,a]:groups){
            const double h=1-a.w/weights.Value();
            u.Add(h*h/(a.n-1));
            q.Add(a.w*(a.mean-mean)*(a.mean-mean));
        }
        double b=u.Value()/(double(k)*k-1);
        df2=1/(3*b);
        F=(q.Value()/df1/minRatio)/(1+2*(k-2)*b);
    }
    Require(std::isfinite(F)&&std::isfinite(df2)&&df2>0,"F or df outside range");
    DistributionParameters law{DistributionKind::FisherF};
    law.numeratorDegreesOfFreedom=df1;law.denominatorDegreesOfFreedom=df2;
    auto tail=SurvivalProbability(law,F);
    Require(tail.valid && tail.value>=0 && tail.value<=1,"Invalid F tail");
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    auto level=factor;level.id="level";t.columns.push_back(level);
    Columns(t,{"n","mean","SD","SS","df","MS","F","p","eta2","omega2"});
    const auto na=Cell::Missing();
    auto ss=[&](double v){
        auto value=std::ldexp(v,2*e);
        Require(!v||value!=0,"Sum of squares underflow");
        return Number(value);
    };
    auto pv=tail.value?Number(tail.value):na;
    if(!tail.value)r.warnings.push_back("Tail below numeric range");
    t.rows.push_back({1,{Cell::Text(welch?"Welch":median?"Brown-Forsythe":diagnostic?"Levene":"Between"),na,Number(double(n)),na,na,welch?na:ss(B),
        Number(df1),welch?na:ss(B/df1),Number(F),pv,welch||diagnostic?na:Number(B/(B+W)),welch||diagnostic?na:Number((B-df1*mse)/(B+W+mse))}});
    t.rows.push_back({2,{Cell::Text(welch?"Denominator":"Within"),na,na,na,na,welch?na:ss(W),Number(df2),welch?na:ss(mse),na,na,na,na}});
    if(!welch)t.rows.push_back({3,{Cell::Text("Total"),na,na,na,na,ss(B+W),Number(double(n-1)),na,na,na,na,na}});
    const bool show=!diagnostic&&k<=32;
    Matrix summaries{0,9,{}};
    std::map<Cell,std::vector<double>> samples;
    if(show)visit([&](const Cell& key,double v){samples[key].push_back(v);});
    auto append=[&](const auto& key,const auto& a){
        auto sd=a.n>1?Number(std::ldexp(std::sqrt(a.ss/(a.n-1)),e)):na;
        if(show){
            check(-1);
            auto& values=samples.at(key);
            std::sort(values.begin(),values.end());
            double mean=std::ldexp(a.origin+a.sum.Value()/a.n,e);
            double half=0;
            if(a.n>1){
                DistributionParameters dist{DistributionKind::StudentT};dist.degreesOfFreedom=double(a.n-1);
                auto crit=Quantile(dist,.975);
                if(crit.valid)half=crit.value*sd.value/std::sqrt(double(a.n));
            }
            bool ci=a.n>1&&a.ss>0&&half>0&&std::isfinite(std::abs(mean)+half);
            summaries.values.insert(summaries.values.end(),{values.front(),QuantileType7(values,.25),
                QuantileType7(values,.5),QuantileType7(values,.75),values.back(),mean,
                ci?mean-half:mean,ci?mean+half:mean,double(ci)});
            ++summaries.rows;
        }
        t.rows.push_back({t.rows.size()+1,{Cell::Text("Group"),key,Number(double(a.n)),
            Number(std::ldexp(a.origin+a.sum.Value()/a.n,e)),sd,na,na,na,na,na,na,na}});
    };
    if(factor.valueType==DatasetValueType::Ordinal){
        for(const auto& category:factor.categories){
            auto found=groups.find(Cell::Category(category.id));
            if(found!=groups.end())append(found->first,found->second);
        }
    }else for(const auto& [key,a]:groups)append(key,a);
    r.outputs["excluded"]=double(d.rows.size()-n);
    if(show&&summaries.rows==k)r.outputs["groups.display"]=std::move(summaries);
    if(diagnostic){
        r.warnings.push_back(median?"Absolute deviations from group medians. Independent groups. Do not auto-select a model.":
            "Absolute deviations from group means. Independent groups. Sensitive to outliers. Do not auto-select a model.");
        return;
    }
    r.warnings.push_back(welch?"Independent normal groups. Unequal variances allowed.":
        "Independent normal groups with common variance. Omega squared is untruncated.");
}

void TwoWay(Result& r,const Input& input,Check check){
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    CheckGroup(p,true); // ordered roles: response, factor B; group is factor A
    const auto& d=input.Dataset();
    auto y=Index(d,p.measures[0]),a=Index(d,p.group,false),b=Index(d,p.measures[1],false);
    for(auto i:{a,b}){
        const auto& c=d.columns[i];
        Require(c.valueType!=DatasetValueType::Temporal && c.role!=DatasetColumnRole::RelationId &&
                c.role!=DatasetColumnRole::BranchId,"Expected two categorical factors");
    }
    auto visit=[&](auto action){
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(-1);
            const auto& row=d.rows[i];
            if(!Omit(row,{a,b,y},r.provenance.missing))action(row.cells[a],row.cells[b],Read(row,y));
        }
    };
    double scale=0;
    visit([&](const Cell&,const Cell&,double v){scale=(std::max)(scale,std::abs(v));});
    int e=0;std::frexp(scale,&e);
    struct Level { size_t n=0;Accumulator sum;double mean()const{return sum.Value()/n;} };
    using Key=std::pair<Cell,Cell>;
    std::map<Key,Level> groups;
    std::map<Cell,Level> A,B;
    Level total;
    double base=0;
    visit([&](const Cell& x,const Cell& z,double v){
        const double t=std::ldexp(v,-e);
        if(!total.n)base=t;
        for(auto ptr:{&groups[{x,z}],&A[x],&B[z],&total}){
            ++ptr->n;ptr->sum.Add(t-base);
        }
        Require(groups.size()<=10000,"Factorial cell limit exceeded");
    });
    Require(A.size()>1&&B.size()>1&&A.size()*B.size()==groups.size(),"Missing combinations or rank deficient factors");
    size_t reps=groups.begin()->second.n;
    Require(reps>=2,"Replicated cells required");
    Accumulator interaction,residual;
    const double grand=total.mean();
    for(auto& [key,c]:groups){
        Require(c.n==reps,"Unequal cell sizes. Use a validated unbalanced model.");
        double t=(c.mean()-A.at(key.first).mean())-(B.at(key.second).mean()-grand);
        interaction.Add(reps*t*t);
    }
    visit([&](const Cell& x,const Cell& z,double v){
        auto delta=(std::ldexp(v,-e)-base)-groups.at({x,z}).mean();
        residual.Add(delta*delta);
    });
    auto marginal=[&](auto& levels){
        Accumulator ss;
        for(auto& [key,l]:levels){double t=l.mean()-grand;ss.Add(l.n*t*t);}
        return ss.Value();
    };
    double da=double(A.size()-1),db=double(B.size()-1),de=double(total.n-groups.size());
    double err=residual.Value(),mse=err/de;
    Require(mse>0,"No residual variance");
    auto& t=r.table;
    t.columns.push_back({"term","Term",DatasetColumnRole::Value,DatasetValueType::Textual});
    Columns(t,{"df","F","p","SS","MS","partialEta2"});
    auto ss=[&](double v){
        auto out=std::ldexp(v,2*e);
        Require(v==0||out!=0,"Sum of squares underflow");
        return Number(out);
    };
    const auto na=Cell::Missing();
    auto emit=[&](const char* label,double value,double df){
        double f=value/df/mse;
        DistributionParameters law{DistributionKind::FisherF};
        law.numeratorDegreesOfFreedom=df;law.denominatorDegreesOfFreedom=de;
        auto prob=SurvivalProbability(law,f);
        Require(prob.valid&&prob.value>=0&&prob.value<=1,"Invalid F tail");
        if(!prob.value)r.warnings.push_back("Tail below numeric range");
        t.rows.push_back({t.rows.size()+1,{Cell::Text(label),Number(df),Number(f),prob.value?Number(prob.value):na,
            ss(value),ss(value/df),Number(value/(value+err))}});
    };
    double sa=marginal(A),sb=marginal(B);
    emit("A",sa,da);emit("B",sb,db);emit("A x B",interaction.Value(),da*db);
    t.rows.push_back({4,{Cell::Text("Residual"),Number(de),na,na,ss(err),ss(mse),na}});
    t.rows.push_back({5,{Cell::Text("Total"),Number(double(total.n-1)),na,na,ss(sa+sb+interaction.Value()+err),na,na}});
    r.outputs["excluded"]=double(d.rows.size()-total.n);
    r.outputs["replicates"]=double(reps);
    r.warnings.push_back("Balanced observed levels only. Independent normal errors of equal variance. Inspect interaction first.");
}


void RankGroups(Result& r,const Input& input,Check check){
    bool repeated=r.provenance.method=="rank.friedman";
    const auto& p=std::get<Descriptive>(r.provenance.parameters);
    const auto& d=input.Dataset();
    CheckGroup(p,false,repeated);
    auto g=Index(d,p.group,false);
    size_t n=0,k=0;
    double corrected=0,effect=0,correction=0;
    bool small=false;
    if(repeated){
        std::vector<size_t> indices;
        for(auto& id:p.measures)indices.push_back(Index(d,id));
        k=indices.size();
        std::set<Cell> blocks;
        std::vector<double> sums(k),row(k);
        Accumulator observed;
        for(size_t i=0;i<d.rows.size();++i){
            if(i%256==0)check(-1);
            const auto& rec=d.rows[i];
            auto& key=rec.cells[g];
            Require(key.status==DatasetCellStatus::Finite && blocks.insert(key).second,
                    "Block IDs must be present and unique. Use one row per subject.");
            bool skip=false;
            for(size_t j=0;j<k;++j){
                if(Omit(rec,{indices[j]},r.provenance.missing))skip=true;
                else row[j]=Read(rec,indices[j]);
            }
            if(skip)continue;
            ++n;
            auto ranks=AverageRanks(row);
            for(size_t j=0;j<k;++j){
                double delta=ranks[j]-(k+1)*.5;
                sums[j]+=delta;
                observed.Add(delta*delta);
            }
        }
        Require(n>=2&&observed.Value()>0,"Need two complete blocks with within-block variation");
        double ss=0;
        for(double sum:sums)ss+=sum*sum;
        correction=12*observed.Value()/(double(n)*k*(k-1)*(k+1));
        corrected=(k-1)*ss/observed.Value();
        effect=corrected/(double(n)*(k-1));
        small=n<=10||k<=6;
        r.warnings.push_back("Wide repeated measurements. Complete blocks only. Same scale and independent subjects required.");
    }else{
        auto y=Index(d,p.measures.front());
        const auto& factor=d.columns[g];
        Require(factor.role!=DatasetColumnRole::RelationId && factor.role!=DatasetColumnRole::BranchId &&
                factor.valueType!=DatasetValueType::Temporal,"Expected categorical groups");
        std::vector<double> values;
        std::map<Cell,std::pair<size_t,double>> groups;
        std::vector<std::pair<size_t,double>*> keys;
        for(size_t i=0;i<d.rows.size();++i){
            if(i%1024==0)check(-1);
            const auto& row=d.rows[i];
            if(Omit(row,{g,y},r.provenance.missing))continue;
            values.push_back(Read(row,y));keys.push_back(&groups[row.cells[g]]);
            Require(groups.size()<=10000,"Too many levels");
        }
        n=values.size();k=groups.size();
        Require(k>=2&&n>k,"Need multiple independent groups and residual df");
        auto ranks=AverageRanks(values);
        Accumulator observed,between;
        for(size_t i=0;i<n;++i){
            if(i%1024==0)check(-1);
            double delta=ranks[i]-(n+1)*.5;
            ++keys[i]->first;keys[i]->second+=delta;
            observed.Add(delta*delta);
        }
        Require(observed.Value()>0,"All observations tied");
        for(auto& [id,pair]:groups){
            small|=pair.first<5;
            between.Add(pair.second*pair.second/pair.first);
        }
        correction=12*observed.Value()/(double(n)*(n-1)*(n+1));
        effect=between.Value()/observed.Value();
        corrected=(n-1)*effect;
        r.warnings.push_back("Independent groups. Interpret a location shift only under comparable distribution shapes.");
    }
    DistributionParameters law{DistributionKind::ChiSquare};law.degreesOfFreedom=double(k-1);
    Cell prob=Cell::Missing();
    if(small)r.warnings.push_back("Chi-square approximation unreliable for this design. Inference withheld.");
    else{
        auto tail=SurvivalProbability(law,corrected);
        Require(tail.valid&&tail.value>=0&&tail.value<=1,"Invalid chi-square tail");
        if(tail.value)prob=Number(tail.value);else r.warnings.push_back("Tail below numeric range");
    }
    Columns(r.table,{repeated?"Blocks":"n","k","df",repeated?"Q":"H","pApprox",repeated?"KendallW":"epsilon2","tieCorrection","Excluded"});
    r.table.rows.push_back({1,{Number(double(n)),Number(double(k)),Number(double(k-1)),Number(corrected),
        prob,Number(effect),Number(correction),Number(double(d.rows.size()-n))}});
}
