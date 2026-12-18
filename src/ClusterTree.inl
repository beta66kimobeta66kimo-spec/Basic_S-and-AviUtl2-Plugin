// Shared complete-case sample and ordinary Euclidean dissimilarities.
// A count cut follows merge order. A height cut includes all ties at the boundary.
void CheckTree(const Descriptive& d){
    Require(d.linkage<4&&d.group.empty()&&d.measures.size()>=2&&d.measures.size()<=32&&
        std::set<std::string>(d.measures.begin(),d.measures.end()).size()==d.measures.size()&&
        (d.cutHeight?std::isfinite(*d.cutHeight)&&*d.cutHeight>=0:d.clusters.k>=1&&d.clusters.k<=512),
        "Expected 2-32 distinct columns, a supported linkage and a valid cut");
}
size_t TreeCount(const Descriptive& d,const Matrix& merges){
    size_t k=merges.rows+1;
    if(!d.cutHeight)return d.clusters.k;
    for(size_t j=0;j<merges.rows&&merges.values[4*j+2]<=*d.cutHeight;++j)--k;
    return k;
}
void TreeCluster(Result& r,const Input& input,Check poll){
    namespace mv=Multivariate;
    auto& spec=r.provenance;
    auto& d=std::get<Descriptive>(spec.parameters);
    CheckTree(d);
    Require(input.Dataset().rows.size()<=512,"Hierarchy supports at most 512 source rows. Choose an explicit smaller dataset.");
    auto a=mv::Prepare(input.Dataset(),d.measures,spec.missing,d.clusters.standardize,poll);
    const auto n=a.ids.size(),p=a.x.size();
    auto tree=mv::Agglomerate(a,mv::Linkage(d.linkage),[&](double t){poll(.2+.7*t);});
    Matrix merges{n-1,4,{}},labels{n,3,{}},marks{n,3,{}};
    for(auto& m:tree.merges)merges.values.insert(merges.values.end(),{double(m.left),double(m.right),m.height,double(m.count)});
    const auto k=TreeCount(d,merges);
    auto ids=tree.Cut(k);
    std::map<size_t,size_t> groups;
    std::vector<double> counts(k);
    r.table.columns={{"source","Source row ID",DatasetColumnRole::Value,DatasetValueType::Textual},
        {"cluster","Cluster",DatasetColumnRole::Value,DatasetValueType::Int64}};
    for(auto& id:d.measures)r.table.columns.push_back({"value."+id,input.Dataset().columns[Index(input.Dataset(),id)].displayName,
        DatasetColumnRole::Value,DatasetValueType::Numeric});
    size_t source=0;
    for(size_t i=0;i<n;++i){
        auto g=groups.emplace(ids[i],groups.size()+1).first->second;
        ++counts[g-1];
        labels.values.insert(labels.values.end(),{double(a.ids[i]>>32),double(uint32_t(a.ids[i])),double(g)});
        DatasetRow row;row.stableId=i+1;
        row.cells={Cell::Text(std::to_string(a.ids[i])),Cell::Integer(g)};
        while(source<input.Dataset().rows.size()&&input.Dataset().rows[source].stableId!=a.ids[i])++source;
        Require(source<input.Dataset().rows.size(),"Missing source row");
        for(auto& id:d.measures)row.cells.push_back(Number(Read(input.Dataset().rows[source],Index(input.Dataset(),id))));
        marks.values.insert(marks.values.end(),{row.cells[2].value,row.cells[3].value,double(i)});
        r.table.rows.push_back(std::move(row));
    }
    r.warnings=std::move(a.warnings);
    r.outputs["excluded"]=double(input.Dataset().rows.size()-n);
    r.outputs["tree.merges"]=std::move(merges);
    r.outputs["tree.counts"]=std::move(counts);
    r.outputs["row.hi.lo.cluster"]=std::move(labels);
    r.outputs["cluster.marks"]=std::move(marks);
}
void ValidateTree(const Result& r){
    auto& d=std::get<Descriptive>(r.provenance.parameters);
    auto& m=std::get<Matrix>(r.outputs.at("tree.merges"));
    auto& ids=std::get<Matrix>(r.outputs.at("row.hi.lo.cluster"));
    auto& marks=std::get<Matrix>(r.outputs.at("cluster.marks"));
    size_t n=ids.rows;
    Require(n>=2&&n<=512&&m.rows==n-1&&m.columns==4&&ids.columns==3&&marks.rows==n&&marks.columns==3&&
        r.table.columns.size()==d.measures.size()+2&&r.table.rows.size()==n,"Invalid tree dimensions");
    auto k=TreeCount(d,m);
    auto& sizes=std::get<std::vector<double>>(r.outputs.at("tree.counts"));
    Require(k>=1&&k<=n&&sizes.size()==k,"Invalid cut");
    std::vector<size_t> leaves(n,1),membership(n);
    std::iota(membership.begin(),membership.end(),size_t{0});
    for(size_t i=0;i<n-1;++i){
        auto a=m.values[4*i],b=m.values[4*i+1],h=m.values[4*i+2];
        Require(a>=0&&b>=0&&a!=b&&a<n+i&&b<n+i&&a==std::floor(a)&&b==std::floor(b)&&
            leaves[size_t(a)]&&leaves[size_t(b)]&&std::isfinite(h)&&h>=0,"Invalid merge");
        leaves.push_back(leaves[size_t(a)]+leaves[size_t(b)]);
        Require(leaves.back()==m.values[4*i+3],"Invalid subtree");
        leaves[size_t(a)]=leaves[size_t(b)]=0;
        if(i<n-k)for(auto& g:membership)if(g==a||g==b)g=n+i;
    }
    std::map<size_t,size_t> groups;
    std::set<uint64_t> seen;
    std::vector<double> counts(k);
    for(size_t i=0;i<n;++i){
        auto g=groups.emplace(membership[i],groups.size()+1).first->second;
        auto& cells=r.table.rows[i].cells;
        for(size_t j=0;j<2;++j){
            double v=ids.values[i*3+j];
            Require(v>=0&&v<=4294967295.&&v==std::floor(v),"Invalid source row ID");
        }
        uint64_t id=(uint64_t(ids.values[i*3])<<32)|uint32_t(ids.values[i*3+1]);
        Require(seen.insert(id).second&&cells[0].textValue==std::to_string(id)&&cells[1].IntegerValue()==g&&
            ids.values[i*3+2]==g&&marks.values[i*3+2]==i&&marks.values[i*3]==cells[2].value&&
            marks.values[i*3+1]==cells[3].value,"Inconsistent cluster membership");
        ++counts.at(g-1);
    }
    Require(counts==sizes,"Invalid cluster sizes");
}
