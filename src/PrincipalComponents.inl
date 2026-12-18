// Included inside Statistics. X is always complete-case observation data.
bool IsPca(const std::string& method){return method=="pca.cov"||method=="pca.cor";}
void CheckPca(const Descriptive& d){
    auto p=d.measures.size();
    Require(p>=2&&p<=32&&d.group.empty()&&d.components<=p&&
            std::set<std::string>(d.measures.begin(),d.measures.end()).size()==p,
            "PCA requires 2-32 distinct measures, no grouping, and a valid component count");
}
void PrincipalComponents(Result& r,const Input& input,Check check){
    const auto& spec=r.provenance;
    const auto& d=std::get<Descriptive>(spec.parameters);
    CheckPca(d);
    auto a=Multivariate::Prepare(input.Dataset(),d.measures,spec.missing,spec.method=="pca.cor",check);
    const auto n=a.ids.size(),p=a.x.size();
    r.warnings=std::move(a.warnings);
    auto svd=Multivariate::Decompose(a.x,check);
    const auto& s=svd.values;
    const double tol=std::numeric_limits<double>::epsilon()*(std::max)(n,p)*s.front();
    size_t rank=0;
    double total=0;
    for(auto v:s){
        if(v>tol)++rank;
        total+=(v/s.front())*(v/s.front());
    }
    Require(rank>0&&rank<=n-1,"Unresolved centered rank");
    const auto k=d.components?d.components:rank;
    Require(k<=rank,"Requested components exceed numerical rank");
    if(rank<p)r.warnings.push_back("Rank deficient. Null directions excluded from scores");
    if(s.front()/s[rank-1]>1e8)r.warnings.push_back("Ill-conditioned retained subspace");
    Columns(r.table,{"PC","Eigenvalue","Singular","Ratio","Cumulative","Retained"});
    double cumulative=0;
    for(size_t j=0;j<p;++j){
        double ratio=(s[j]/s.front())*(s[j]/s.front());
        ratio/=total;cumulative+=ratio;
        const double root=s[j]/std::sqrt(double(n-1));
        Require(j>=rank||root*root>0,"Eigenvalue underflow");
        r.table.rows.push_back({j+1,{Number(double(j+1)),Number(root*root),Number(s[j]),
            Number(ratio),Number(cumulative),Number(j<k?1.:0.)}});
        if(j&&j<rank&&s[j-1]-s[j]<=tol*8)
            r.warnings.push_back("Tied spectrum. Individual axes are not unique at PC"+std::to_string(j+1));
    }
    Matrix scores{n,k,{}},loadings{p,k,{}},rows{n,2,{}};
    double extent=0;
    rows.values.reserve(2*n);scores.values.reserve(n*k);
    for(size_t i=0;i<n;++i){
        if(!(i%1024))check(.75+.24*i/n);
        rows.values.push_back(double(a.ids[i]>>32));rows.values.push_back(double(uint32_t(a.ids[i])));
        for(size_t j=0;j<k;++j){
            if(j<2)extent=(std::max)(extent,std::abs(a.x[j][i]));
            scores.values.push_back(a.x[j][i]);
        }
    }
    for(size_t i=0;i<p;++i)for(size_t j=0;j<k;++j)loadings.values.push_back(svd.vectors[j][i]);
    r.outputs["score.extent"]=extent;
    r.outputs["scores"]=std::move(scores);r.outputs["loadings"]=std::move(loadings);
    r.outputs["row.hi.lo"]=std::move(rows);r.outputs["center"]=std::move(a.center);
    r.outputs["scale"]=std::move(a.scale);r.outputs["rank"]=double(rank);
    r.outputs["condition.effective"]=s.front()/s[rank-1];
    r.outputs["n"]=double(n);r.outputs["excluded"]=double(input.Dataset().rows.size()-n);
}
void ValidatePcaResult(const Result& r){
    const auto& d=std::get<Descriptive>(r.provenance.parameters);
    CheckPca(d);
    auto p=d.measures.size();
    auto& x=std::get<Matrix>(r.outputs.at("scores"));
    auto& v=std::get<Matrix>(r.outputs.at("loadings"));
    auto& ids=std::get<Matrix>(r.outputs.at("row.hi.lo"));
    auto rank=std::get<double>(r.outputs.at("rank"));
    Require(std::get<double>(r.outputs.at("score.extent"))>0,"Invalid score extent");
    Require(rank>=1&&rank<=p&&rank<x.rows&&rank==std::floor(rank)&&
        x.rows<=4000000/p&&x.rows==std::get<double>(r.outputs.at("n"))&&
        x.columns==(d.components?d.components:rank)&&x.columns<=rank&&
        v.rows==p&&v.columns==x.columns&&ids.rows==x.rows&&ids.columns==2&&
        r.table.rows.size()==p&&r.table.columns.size()==6,"Invalid PCA shape");
    for(auto key:{"center","scale"})Require(std::get<std::vector<double>>(r.outputs.at(key)).size()==p,"Invalid PCA transform");
    for(auto z:std::get<std::vector<double>>(r.outputs.at("scale")))Require(z>0,"Invalid PCA scale");
    for(auto part:ids.values)Require(part>=0&&part<=4294967295.&&std::floor(part)==part,"Invalid PCA row ID");
    for(auto& row:r.table.rows)for(auto& cell:row.cells)Require(cell.HasFiniteValue(),"Invalid PCA spectrum");
}
