// Statistics::Run supplies a single immutable snapshot and the cancellation poll.
void CheckClusters(const Specification& s,const Descriptive& d){
    Require(s.seed.has_value()&&d.measures.size()>=2&&d.measures.size()<=32&&d.group.empty()&&
        std::set<std::string>(d.measures.begin(),d.measures.end()).size()==d.measures.size()&&
        d.clusters.k>=1&&d.clusters.k<=32&&d.clusters.starts>=1&&d.clusters.starts<=32&&
        d.clusters.limit>=1&&d.clusters.limit<=1000&&d.clusters.tolerance>=0&&d.clusters.tolerance<=.01,
        "Expected seed, 2-32 variables, k and starts 1-32, iterations 1-1000 and tolerance 0-0.01");
}

void LloydFit(Result& r,const Input& input,Check poll,bool quality){
    namespace mv=Multivariate;
    const auto& spec=r.provenance;
    const auto& d=std::get<Descriptive>(spec.parameters);
    CheckClusters(spec,d);
    auto opt=d.clusters;
    auto a=mv::Prepare(input.Dataset(),d.measures,spec.missing,opt.standardize,poll);
    const size_t n=a.ids.size(),p=a.x.size(),k=opt.k;
    Require(n>=k&&n<=500000,"Need k or more complete rows, at most 500000");
    r.warnings=std::move(a.warnings);
    // Repack once. Translation preserves Euclidean distance.
    std::vector<double> rows(n*p);
    mv::Sum ss;
    for(size_t j=0;j<p;++j){
        for(size_t i=0;i<n;++i){
            const double x=a.x[j][i];
            rows[i*p+j]=x;
            Require(x==0||x*x>0,"Squared deviations underflow. Standardize variables.");
            ss.add(x*x);
        }
    }
    a.x.clear();
    auto point=[&](size_t i){return std::span<const double>(rows.data()+i*p,p);};
    auto squared=[](auto x,auto y){return mv::Distance(x,y,mv::Metric::SquaredEuclidean);};
    const double tss=ss.get();
    Require(tss>0,"No variation for clustering");
    std::mt19937_64 rng(*spec.seed);
    auto uniform=[&](){return double(rng()>>11)*0x1p-53;};
    double best=std::numeric_limits<double>::infinity();
    std::vector<size_t> labels,counts;
    mv::Columns centers;
    Matrix history{0,4,{}};
    unsigned selected=0,failures=0;
    for(unsigned run=0;run<opt.starts;++run){
        auto progress=[&](double step){poll(.2+.72*(run+step)/opt.starts);};
        mv::Columns c;
        mv::Column nearest(n,std::numeric_limits<double>::infinity());
        size_t next=size_t(uniform()*n);
        for(size_t g=0;g<k;++g){
            c.emplace_back(point(next).begin(),point(next).end());
            if(g+1==k)break;
            mv::Sum sum;
            for(size_t i=0;i<n;++i){
                if(i%1024==0)progress(0);
                nearest[i]=(std::min)(nearest[i],squared(point(i),std::span<const double>(c.back())));
                sum.add(nearest[i]);
            }
            double mass=sum.get();
            Require(mass>0,"Fewer distinct complete observations than requested clusters");
            double target=uniform()*mass;
            mv::Sum cumulative;
            for(size_t i=0;i<n;++i)if(nearest[i]>0){
                next=i;cumulative.add(nearest[i]);if(cumulative.get()>target)break;
            }
        }
        std::vector<size_t> current(n,k),size(k);
        for(unsigned iteration=0;iteration<opt.limit;++iteration){
            bool stable=true;
            std::fill(size.begin(),size.end(),0);
            std::vector<mv::Sum> sums(k*p);
            auto tick=[&]{progress(double(iteration)/opt.limit);};
            for(size_t i=0;i<n;++i){
                if(i%512==0)tick();
                auto x=point(i);
                size_t chosen=0;double cost=std::numeric_limits<double>::infinity();
                for(size_t g=0;g<k;++g){
                    auto value=squared(x,std::span<const double>(c[g]));
                    if(value<cost){chosen=g;cost=value;}
                }
                nearest[i]=cost;
                stable&=current[i]==chosen;current[i]=chosen;++size[chosen];
                for(size_t j=0;j<p;++j)sums[chosen*p+j].add(x[j]);
            }
            size_t repairs=0;
            for(size_t g=0;g<k;++g)if(!size[g]){
                size_t donor=n;
                for(size_t i=0;i<n;++i)if(size[current[i]]>1&&(donor==n||nearest[i]>nearest[donor]))donor=i;
                Require(donor<n&&nearest[donor]>0,"Empty cluster cannot be repaired safely");
                size_t prev=current[donor];--size[prev];++size[g];current[donor]=g;
                for(size_t j=0;j<p;++j){
                    sums[prev*p+j].add(-point(donor)[j]);sums[g*p+j].add(point(donor)[j]);
                }
                ++repairs;stable=false;
            }
            double shift=0;
            for(size_t g=0;g<k;++g){
                mv::Column mean(p);
                for(size_t j=0;j<p;++j)mean[j]=sums[g*p+j].get()/size[g];
                shift=(std::max)(shift,mv::Distance(c[g],mean,mv::Metric::Euclidean));
                c[g]=std::move(mean);
            }
            mv::Sum loss;
            bool verify=!stable&&!repairs&&shift<=opt.tolerance*std::sqrt(tss/n);
            for(size_t i=0;i<n;++i){
                if(i%512==0)tick();
                auto x=point(i);auto cost=squared(x,std::span<const double>(c[current[i]]));
                loss.add(cost);
                if(verify)for(size_t g=0;g<k;++g){
                    auto other=squared(x,std::span<const double>(c[g]));
                    if(other<cost||(other==cost&&g<current[i])){verify=false;break;}
                }
            }
            const double value=loss.get();
            history.values.insert(history.values.end(),{double(run+1),double(iteration+1),value,double(repairs)});
            ++history.rows;
            if(stable||verify){
                if(value<best){best=value;centers=c;labels=current;counts=size;selected=run+1;}
                break;
            }
            if(iteration+1==opt.limit)++failures;
        }
    }
    Require(!labels.empty(),"No Lloyd start converged within the iteration limit");
    if(failures)r.warnings.push_back(std::to_string(failures)+" starts reached iteration limit");
    Matrix centroids{k,p,{}},membership{n,3,{}};
    r.table.columns.push_back({"cluster","Cluster",DatasetColumnRole::Value,DatasetValueType::Int64});
    r.table.columns.push_back({"size","Count",DatasetColumnRole::Value,DatasetValueType::Int64});
    for(size_t j=0;j<p;++j)r.table.columns.push_back({"mean."+d.measures[j],
        input.Dataset().columns[Index(input.Dataset(),d.measures[j])].displayName,DatasetColumnRole::Value,DatasetValueType::Numeric});
    for(size_t g=0;g<k;++g){
        DatasetRow row;row.stableId=g+1;row.cells={Cell::Integer(g+1),Cell::Integer(counts[g])};
        for(size_t j=0;j<p;++j){
            double value=mv::Finite(a.center[j]+centers[g][j]*a.scale[j]);
            centroids.values.push_back(value);row.cells.push_back(Number(value));
        }
        r.table.rows.push_back(std::move(row));
    }
    for(size_t i=0;i<n;++i)membership.values.insert(membership.values.end(),
        {double(a.ids[i]>>32),double(uint32_t(a.ids[i])),double(labels[i]+1)});
    if(quality&&k>1&&k<n&&n<=1500){
        std::vector<double> coefficients(n);
        mv::Sum silhouette;
        for(size_t i=0;i<n;++i){
            if(i%8==0)poll(.92+.07*i/n);
            if(counts[labels[i]]==1)continue;
            std::vector<mv::Sum> distances(k);
            for(size_t j=0;j<n;++j)distances[labels[j]].add(mv::Distance(point(i),point(j),mv::Metric::Euclidean));
            double within=distances[labels[i]].get()/(counts[labels[i]]-1);
            double between=std::numeric_limits<double>::infinity();
            for(size_t g=0;g<k;++g)if(g!=labels[i])between=(std::min)(between,distances[g].get()/counts[g]);
            if(between||within)coefficients[i]=(between-within)/(std::max)(within,between);
            silhouette.add(coefficients[i]);
        }
        r.outputs["silhouette"]=silhouette.get()/n;
        r.outputs["silhouette.rows"]=std::move(coefficients);
    }else r.warnings.push_back("Silhouette omitted. Requires 2 <= k < n and n <= 1500");
    // Bounded scatter preview. Full labels remain authoritative.
    Matrix marks{0,3,{}};
    const size_t stride=(n+1999)/2000;
    for(size_t i=0;i<n;i+=stride){
        marks.values.push_back(mv::Finite(a.center[0]+point(i)[0]*a.scale[0]));
        marks.values.push_back(mv::Finite(a.center[1]+point(i)[1]*a.scale[1]));
        marks.values.push_back(double(i));++marks.rows;
    }
    r.outputs["cluster.marks"]=std::move(marks);
    r.outputs["centroids"]=std::move(centroids);r.outputs["row.hi.lo.cluster"]=std::move(membership);
    r.outputs["run.iteration.wcss.repairs"]=std::move(history);
    r.outputs["WCSS"]=best;r.outputs["TSS"]=tss;r.outputs["BSS"]=tss-best;
    r.outputs["best.start"]=double(selected);r.outputs["converged.starts"]=double(opt.starts-failures);
    r.outputs["excluded"]=double(input.Dataset().rows.size()-n);
    r.outputs["center"]=std::move(a.center);r.outputs["scale"]=std::move(a.scale);
}

// Only small, complete-case fits receive exploratory refits. Never refit during paint.
void Lloyd(Result& r,const Input& input,Check poll){
    auto& opt=std::get<Descriptive>(r.provenance.parameters).clusters;
    bool explore=input.Dataset().rows.size()<=512&&opt.starts<=8&&opt.limit<=200;
    LloydFit(r,input,[&](double t){poll(explore?t*.6:t);},true);
    if(!explore)return;
    auto n=std::get<Matrix>(r.outputs.at("row.hi.lo.cluster")).rows;
    auto end=std::min<size_t>(8,n-1);
    std::vector<double> costs;
    for(unsigned k=1;k<=end;++k){
        if(k==opt.k){costs.push_back(std::get<double>(r.outputs.at("WCSS")));continue;}
        Result trial;trial.provenance=r.provenance;
        std::get<Descriptive>(trial.provenance.parameters).clusters.k=k;
        try{
            LloydFit(trial,input,[&](double t){poll(t<0?-1:.6+.38*(k-1+t)/end);},false);
            costs.push_back(std::get<double>(trial.outputs.at("WCSS")));
        }catch(const std::invalid_argument& ex){
            r.warnings.push_back("Elbow stopped at k="+std::to_string(k)+": "+ex.what());
            break;
        }
    }
    if(costs.size()>=2)r.outputs["elbow.wcss"]=std::move(costs);
}

void ClusterProjection(Result& r,const Input& input,Check poll){
    namespace mv=Multivariate;
    const auto& d=std::get<Descriptive>(r.provenance.parameters);
    if(input.Dataset().rows.size()>512)return;
    auto refresh=[&](double){poll(-1);};
    auto a=mv::Prepare(input.Dataset(),d.measures,r.provenance.missing,d.clusters.standardize,refresh);
    const size_t n=a.ids.size();
    if(n<3)return;
    try{
        auto svd=mv::Decompose(a.x,refresh);
        const auto& s=svd.values;
        if(s[1]<=std::numeric_limits<double>::epsilon()*std::max(n,s.size())*s[0])return;
        Matrix marks{n,3,{}};
        for(size_t i=0;i<n;++i)marks.values.insert(marks.values.end(),{a.x[0][i],a.x[1][i],double(i)});
        r.outputs["cluster.pc"]=std::move(marks);
    }catch(const std::invalid_argument& e){r.warnings.push_back(std::string("PCA preview unavailable: ")+e.what());}
}
