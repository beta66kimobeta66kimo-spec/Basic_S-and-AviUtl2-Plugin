// Included inside Pane. View state is local to the result, never a new analysis.
enum class Presentation { Existing, Overview, Histogram, Box, QQ, ECDF, Summary, Compare, Frequency, Interval, PairN, RawP, Holm, Tail, Reject, ResidualEnergy, LloydHistory, Tree, ClusterPC, Silhouette, Elbow, Quality, CoxMartingale, CoxDeviance, Cook, VIF, Effect, Deaths, PersonYears };
std::optional<double> threshold;
size_t focusRow{};
int exportWidth{},exportHeight{};
Presentation Mode(){
    auto i=Sel(Views);
    return i<2?Presentation::Existing:Presentation(Msg(Views,CB_GETITEMDATA,i));
}
void Offer(Presentation m,const std::wstring& title){
    auto i=Msg(Views,CB_ADDSTRING,0,LPARAM(title.c_str()));
    if(i>=0)Msg(Views,CB_SETITEMDATA,i,LPARAM(m));
}
void OfferSummaries(){
    using P=Presentation;
    if(!output.Ok()||output.table.rows.empty())return;
    if(output.outputs.contains("correlation")){
        if(output.outputs.contains("pair.n"))Offer(P::PairN,Tr(L"Pair sizes",L"有效配對數"));
        if(output.outputs.contains("pair.tested")){
            Offer(P::RawP,Tr(L"Unadjusted p",L"原始 p 值"));
            for(const auto& col:output.table.columns)if(col.id=="Holm")Offer(P::Holm,Tr(L"Holm adjusted p",L"Holm 校正 p 值"));
        }
        return;
    }
    if(output.provenance.method=="describe"){
        if(output.provenance.algorithmVersion==3){Offer(P::Summary,Tr(L"Identifier integrity",L"識別碼完整性"));return;}
        if(output.table.columns.size()==2){
            Offer(P::Frequency,Tr(L"Frequency and valid %",L"次數與有效百分比"));return;
        }
        {
            Offer(P::Overview,Tr(L"Overview",L"綜合圖示"));
            if(output.table.rows.size()>1)Offer(P::Compare,Tr(L"Compare measures and groups",L"變數及組別比較"));
            Offer(P::Histogram,Tr(L"Histogram",L"直方圖"));
            Offer(P::Box,Tr(L"Box and whiskers",L"盒鬚圖"));
            Offer(P::QQ,Tr(L"Normal Q-Q",L"常態 Q-Q"));
            Offer(P::ECDF,Tr(L"Empirical CDF",L"經驗累積分布"));
            Offer(P::Quality,Tr(L"Missing and valid",L"缺失與有效資料"));
        }
    }
    if(output.outputs.contains("CI lower")&&output.outputs.contains("Null"))
        Offer(P::Interval,Tr(L"Estimate and null",L"估計與虛無值"));
    if((output.provenance.method=="mean.z.v1"||output.provenance.method=="proportion.score.v1")&&output.outputs.contains("Statistic")){
        Offer(P::Tail,Tr(L"Normal · p-value area",L"常態 · p 值區域"));
        Offer(P::Reject,Tr(L"Normal · rejection region",L"常態 · 拒絕域"));
    }
    if(output.provenance.method.starts_with("pca."))Offer(P::ResidualEnergy,Tr(L"Reconstruction · relative squared error",L"重建 · 相對平方誤差"));
    if(output.provenance.method=="cluster.tree")Offer(P::Tree,Tr(L"Dendrogram",L"樹狀圖"));
    if(output.outputs.contains("run.iteration.wcss.repairs"))Offer(P::LloydHistory,Tr(L"Convergence · WCSS",L"收斂軌跡 · 群內平方和"));
    if(output.outputs.contains("cluster.pc"))Offer(P::ClusterPC,Tr(L"Cluster projection · PCA",L"分群投影 · 主成分"));
    if(output.outputs.contains("silhouette.rows"))Offer(P::Silhouette,Tr(L"Silhouette · by observation",L"輪廓係數 · 各筆觀測"));
    if(output.outputs.contains("elbow.wcss"))Offer(P::Elbow,Tr(L"Elbow · WCSS",L"手肘圖 · 群內平方和"));
    if(output.provenance.method=="life"){
        Offer(P::Deaths,Tr(L"Interval deaths",L"區間死亡人數"));
        Offer(P::PersonYears,Tr(L"Interval person-years",L"區間存活人年"));
    }
    if(output.outputs.contains("martingale.deviance")){
        Offer(P::CoxMartingale,Tr(L"Martingale residuals",L"鞅殘差"));
        Offer(P::CoxDeviance,Tr(L"Deviance residuals",L"離差殘差"));
    }
    if(output.outputs.contains("influence")&&output.outputs.contains("row.hi.lo.fit.residual"))
        Offer(P::Cook,Tr(L"Cook distance vs leverage",L"Cook 距離與槓桿值"));
    if(output.outputs.contains("vif")&&std::get<std::vector<double>>(output.outputs.at("vif")).size()+1==output.table.rows.size()&&output.table.rows.size()>1)
        Offer(P::VIF,Tr(L"Variance inflation",L"變異數膨脹因子"));
    for(size_t i=0;i<output.table.columns.size();++i){
        auto& id=output.table.columns[i].id;
        if(id!="partialR"&&id!="eta2"&&id!="partialEta2"&&id!="KendallW"&&id!="epsilon2")continue;
        if(std::any_of(output.table.rows.begin(),output.table.rows.end(),[i](auto& row){return row.cells[i].HasFiniteValue();})){
            Offer(P::Effect,Tr(L"Effect size",L"效果量"));break;
        }
    }
    Offer(P::Summary,Tr(L"Read this result",L"本次結果怎麼讀"));
}
void SwitchTo(Presentation m){
    for(int i=2;i<Msg(Views,CB_GETCOUNT);++i)if(Msg(Views,CB_GETITEMDATA,i)==LPARAM(m)){
        Msg(Views,CB_SETCURSEL,i);InvalidateRect(W(Plot),nullptr,FALSE);return;
    }
}
