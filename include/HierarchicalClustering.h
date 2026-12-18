#pragma once
#include "ResearchDistance.h"
#include <numeric>

namespace Statistics::Multivariate {
enum class Linkage { Single, Complete, Average, Ward };
struct Merge { size_t left,right; double height; size_t count; };
struct Dendrogram {
    std::vector<uint64_t> rows;
    std::vector<Merge> merges;

    // Values are stable tree node IDs (leaves first), not ordinal group labels.
    std::vector<size_t> Cut(size_t k) const {
        const auto n=rows.size();
        Check(k>0 && k<=n && merges.size()==n-1,"Invalid cut or incomplete tree");
        std::vector<size_t> out(n);
        std::iota(out.begin(),out.end(),size_t{0});
        for(size_t step=0;step<n-k;++step){
            const auto& m=merges[step];
            for(auto& id:out) if(id==m.left||id==m.right) id=n+step;
        }
        return out;
    }
};

// Bounded reference kernel. Input is the shared complete-case sample, never
// a pairwise correlation matrix or a viewport. Each slot holds one active node.
inline Dendrogram Agglomerate(const Sample& s,Linkage method,const Poll& progress={}){
    const auto n=s.ids.size(),p=s.x.size();
    Check(n>=2 && n<=512 && p>=2 && p<=32,"Hierarchy budget: 2-512 rows, 2-32 columns");
    Check(method>=Linkage::Single && method<=Linkage::Ward,"Unknown linkage");
    Check(std::set<uint64_t>(s.ids.begin(),s.ids.end()).size()==n,"Duplicate row ID");
    if(progress) progress(0);
    std::vector<Column> centers(n,Column(p));
    for(size_t j=0;j<p;++j){
        Check(s.x[j].size()==n,"Incomplete column");
        for(size_t i=0;i<n;++i) centers[i][j]=Finite(s.x[j][i]);
    }
    std::vector<size_t> count(n,1),node(n);
    std::iota(node.begin(),node.end(),size_t{0});
    Column dist(n*n);
    auto at=[&](size_t i,size_t j)->double&{return dist[i*n+j];};
    for(size_t i=0;i<n;++i){
        if(progress && i%8==0) progress(.25*i/n);
        for(size_t j=0;j<i;++j)
            at(i,j)=at(j,i)=Finite(Distance(centers[i],centers[j],Metric::Euclidean));
    }
    Dendrogram tree{s.ids,{}};
    tree.merges.reserve(n-1);
    for(size_t step=0;step<n-1;++step){
        size_t a=n,b=n;
        // Equal distances keep the first pair in original slot order.
        for(size_t i=0;i<n;++i) if(count[i])
            for(size_t j=i+1;j<n;++j) if(count[j] && (a==n || at(i,j)<at(a,b))){
                a=i;b=j;
            }
        const auto size=count[a]+count[b];
        const double w=double(count[b])/size;
        tree.merges.push_back({node[a],node[b],at(a,b),size});
        if(method==Linkage::Ward)
            for(size_t j=0;j<p;++j)
                centers[a][j]=Finite(std::lerp(centers[a][j],centers[b][j],w));
        for(size_t i=0;i<n;++i) if(count[i] && i!=a && i!=b){
            const double u=at(a,i),v=at(b,i);
            double h=0;
            switch(method){
            case Linkage::Single: h=(std::min)(u,v);break;
            case Linkage::Complete: h=(std::max)(u,v);break;
            case Linkage::Average: h=std::lerp(u,v,w);break;
            case Linkage::Ward:
                // Height is sqrt(2 * increase in within-cluster SSE).
                h=std::sqrt(2.*size*count[i]/(size+count[i]))*
                    Distance(centers[a],centers[i],Metric::Euclidean);
                break;
            }
            at(a,i)=at(i,a)=Finite(h);
        }
        node[a]=n+step;count[a]=size;count[b]=0;
        if(progress) progress(.25+.75*(step+1)/(n-1));
    }
    return tree;
}
}
