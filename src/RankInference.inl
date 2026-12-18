// Included inside Statistics' internal engine namespace.
using Observations=std::vector<std::pair<double,double>>;
struct TieTotals {
    double pairs=0,triples=0,weighted=0;
    void add(double t){
        pairs+=t*(t-1)/2;
        triples+=t*(t-1)*(t-2);
        weighted+=t*(t-1)*(2*t+5);
    }
};
double KendallVariance(double n,const TieTotals& x,const TieTotals& y){
    const double m=n*(n-1);
    return (m*(2*n+5)-x.weighted-y.weighted)/18+
           2*x.pairs*y.pairs/m+x.triples*y.triples/(9*m*(n-2));
}
double TestTail(double statistic,unsigned side,double df=0){
    DistributionParameters law{df>0?DistributionKind::StudentT:DistributionKind::Normal};
    if(df>0)law.degreesOfFreedom=df;
    const auto sf=SurvivalProbability(law,std::abs(statistic));
    Require(sf.valid && sf.value>=0 && sf.value<=.5,"Distribution tail unavailable");
    if(!side)return 2*sf.value;
    return ((side==1)==(statistic<0))?sf.value:1-sf.value;
}
// Exchanging Y labels conditions on both margins. Twice the midrank is integral.
double PermutationP(const Observations& pairs,bool tau,unsigned side,uint64_t seed,const Check& check){
    std::vector<double> x,y;
    for(auto [a,b]:pairs){x.push_back(a);y.push_back(b);}
    const auto n=x.size();
    if(!tau){
        x=AverageRanks(x);y=AverageRanks(y);
        for(auto& a:x)a=2*a-double(n+1);
        for(auto& b:y)b=2*b-double(n+1);
    }
    auto metric=[&](){
        double value=0;
        if(!tau)return std::inner_product(x.begin(),x.end(),y.begin(),0.);
        for(size_t i=0;i<n;++i)for(size_t j=0;j<i;++j)
            value+=((x[i]>x[j])-(x[i]<x[j]))*((y[i]>y[j])-(y[i]<y[j]));
        return value;
    };
    const auto obs=metric();
    uint64_t total=0,hits=0;
    auto visit=[&]{
        if(total%128==0)check(-1);
        ++total;
        double t=metric();
        hits+=side==1?t<=obs:side==2?t>=obs:std::abs(t)>=std::abs(obs);
    };
    if(n<=8){
        std::sort(y.begin(),y.end());
        do{visit();}while(std::next_permutation(y.begin(),y.end()));
    }else{
        std::mt19937_64 rng(seed);
        for(int b=0;b<1999;++b){
            for(size_t j=n;j>1;--j){
                const uint64_t bound=j,threshold=(uint64_t(0)-bound)%bound;
                uint64_t v;
                do{v=rng();}while(v<threshold);
                std::swap(y[j-1],y[v%bound]);
            }
            visit();
        }
        ++hits;++total;
    }
    return double(hits)/total;
}
void PublishMatrices(Result& r,const Descriptive& p,const std::vector<size_t>& counts,
                     const std::vector<bool>& varying){
    const size_t k=p.measures.size();
    auto create=[&](std::string id)->Matrix&{
        return std::get<Matrix>(r.outputs.emplace(id,Matrix{k,k,std::vector<double>(k*k)}).first->second);
    };
    auto& coefficients=create("correlation");
    auto& valid=create("correlation.valid");
    auto& samples=create("pair.n");
    auto& raw=create("pair.p");
    auto& tested=create("pair.tested");
    std::vector<double> family;
    std::vector<size_t> positions;
    size_t index=0;
    for(size_t i=0;i<k;++i){
        samples.values[i*k+i]=double(counts[i]);
        valid.values[i*k+i]=coefficients.values[i*k+i]=varying[i]?1:0;
        for(size_t j=i+1;j<k;++j){
            auto& row=r.table.rows[index++];
            for(auto offset:{i*k+j,j*k+i}){
                samples.values[offset]=row.cells[2].value;
                if(row.cells[4].HasFiniteValue()){
                    coefficients.values[offset]=row.cells[4].value;valid.values[offset]=1;
                }
                if(row.cells[5].HasFiniteValue()){
                    raw.values[offset]=row.cells[5].value;tested.values[offset]=1;
                }
            }
            if(row.cells[5].HasFiniteValue()){
                family.push_back(row.cells[5].value);positions.push_back(index-1);
            }
            for(int c=0;c<3;++c)row.cells.push_back(Cell::Missing());
        }
    }
    Columns(r.table,{"Bonferroni","Holm","BH"});
    // Retain the planned family size even when some pairs have no usable tail.
    // The padding is internal only. Undefined tests remain missing in every output.
    if(family.size()!=index){
        r.warnings.push_back("Untestable pairs retained in adjustment family. Missing p values are not reported as tests.");
        family.resize(index,1.);
    }
    const auto adjusted=AdjustFamily(family);
    for(size_t i=0;i<positions.size();++i){
        auto& cells=r.table.rows[positions[i]].cells;
        cells[cells.size()-3]=Number(adjusted[i].bonferroni);
        cells[cells.size()-2]=Number(adjusted[i].holm);
        cells.back()=Number(adjusted[i].bh);
    }
    r.outputs["family.size"]=double(family.size());
}
