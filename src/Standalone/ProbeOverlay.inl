// Main and dashboard raster endpoints use the chart's final numeric axes.
// Only resolved guide locations survive a draw, never an extra Dataset.
namespace ProbeOverlay {
struct Guide {Research::Hit hit;std::wstring text;};
struct Entry {uint64_t revision{};std::vector<Guide> points;};
std::map<Application::ProbeSource,Entry> cache;
uint64_t documentEpoch=UINT64_MAX;
using Viewport=MultiSeriesChart::NumericViewport;
std::map<std::string,Viewport> frames;
bool capturing=false;
void configure(Chart& chart,const EditorState& state,const DataModel::DatasetChartMapping& mapping,
               const Application::DashboardCard* card){
    auto* series=dynamic_cast<MultiSeriesChart*>(&chart);
    if(!series)return;
    std::optional<Rendering::VisibleRange> bounds;
    const auto& refs=g_app.session.DatasetBindings();
    auto id=refs.mainChart;
    if(card){
        auto binding=refs.dashboardCards.find(card->stableId);
        if(binding!=refs.dashboardCards.end())id=binding->second;else id.reset();
    }else if(id!=g_app.datasetBindingsCandidate.mainChart)id.reset();
    if(id&&!refs.probes.ranges.empty()&&mapping.source==DataModel::DatasetChartSource::Original&&
       mapping.groupColumnId.empty()&&mapping.seriesColumnId.empty()&&mapping.timeColumnId.empty()&&
       mapping.dataViewDimensionColumnId.empty()&&mapping.facetColumnId.empty()&&mapping.additionalValueColumnIds.empty()&&
       (!card||(!card->boardFilter&&!card->localFilter&&card->multiDatasetSources.empty()))){
        Application::ProbeSource source{card?"card:"+card->stableId:"main",id->value,mapping.xColumnId,
            mapping.yColumnId,state.chartType==int(ChartType::Line)?"line":"scatter"};
        for(auto& r:refs.probes.ranges)if(r.source==source){
            bounds=Rendering::VisibleRange{r.left,r.right,r.bottom,r.top};break;
        }
    }
    series->SetVisibleRange(bounds);
}
void draw(Chart& chart,StandaloneRenderBackend& surface,const EditorState& state,
          const DataModel::DatasetChartMapping& mapping,const Application::DashboardCard* card){
    auto* series=dynamic_cast<MultiSeriesChart*>(&chart);
    if(!series||mapping.xColumnId.empty()||mapping.yColumnId.empty()||
       !mapping.groupColumnId.empty()||!mapping.seriesColumnId.empty()||
       !mapping.timeColumnId.empty()||!mapping.dataViewDimensionColumnId.empty()||
       !mapping.facetColumnId.empty()||!mapping.additionalValueColumnIds.empty()||
       mapping.source!=DataModel::DatasetChartSource::Original||
       (card&&(card->boardFilter||card->localFilter||!card->multiDatasetSources.empty())))return;
    const auto& refs=g_app.session.DatasetBindings();
    auto id=refs.mainChart;
    if(card){
        auto ref=refs.dashboardCards.find(card->stableId);
        if(ref==refs.dashboardCards.end())return;
        id=ref->second;
    }else if(g_app.datasetBindingsCandidate.mainChart!=id)return;
    if(!id)return;
    const auto* record=g_app.session.Datasets().Resolve(*id);
    auto axes=series->ProbeAxes(mapping);
    if(!record||!axes)return;
    auto owner=card?"card:"+card->stableId:std::string("main");
    if(capturing)frames.insert_or_assign(owner,*axes);
    if(documentEpoch!=g_app.liveDocument.Revision()){
        documentEpoch=g_app.liveDocument.Revision();cache.clear();
    }
    if(series->visibleRange){
        TextStyle font;font.color=0xffffff;font.fontSize=12;
        auto caption=series->rangeCounts.caption(GetUILanguage()==UILanguage::TraditionalChinese);
        if(surface.MeasureText(caption,font).width+8>axes->plot.width)
            caption=caption.substr(0,caption.find(L')')+1);
        if(surface.MeasureText(caption,font).width+8>axes->plot.width)
            caption=caption.substr(caption.find(L"·")+2);
        float top=(std::max)(0.f,axes->plot.y-20);
        ChartRenderer band(&surface);
        band.DrawRectangle(axes->plot.x,top,axes->plot.x+axes->plot.width,top+18,Colors::FromInt(0x514060));
        surface.DrawFormalText({caption,{axes->plot.x+3,top+1},font});
    }
    if(refs.probes.items.empty())return;
    ChartRenderer ink(&surface);
    const auto& plot=axes->plot;
    float bottom=plot.y+plot.height;
    Color color=Colors::FromInt(0x9966da);
    TextStyle style;style.fontSize=12;style.color=0x9966da;
    std::set<Application::ProbeSource> drawn;
    for(const auto& probe:refs.probes.items){
        const auto& source=probe.source;
        if(!probe.visible||source.chart!=owner||source.dataset!=id->value||
           source.x!=mapping.xColumnId||source.y!=mapping.yColumnId)continue;
        bool line=state.chartType==int(ChartType::Line);
        if(line?(source.semantics!="line"&&source.semantics!="line.linear"&&source.semantics!="line.step"):
           source.semantics!="scatter")continue;
        // One entry per semantic source holds all guides, even if conditions have multiple roots.
        if(!drawn.insert(source).second)continue;
        auto& entry=cache[source];
        if(entry.revision!=record->revision){
            Entry next;next.revision=record->revision;
            std::optional<Research::ICIA::View> view;
            using Research::ICIA::Kind;
            try{
                for(const auto& p:refs.probes.items)if(p.source==source&&p.visible){
                    auto caption=p.tick.empty()?L"#"+std::to_wstring(p.id):p.tick;
                    if(p.anchor=="fixed"){next.points.push_back({{p.x,p.y,Research::Origin::Fixed},caption});continue;}
                    if(!view)view=Research::ICIA::samples(source,*record,source.semantics=="line.linear"?
                        Kind::Linear:source.semantics=="line.step"?Kind::Step:Kind::Discrete);
                    auto hits=view->locate(p);
                    if(hits.empty()||hits.size()>128){SetStatus(L"ICIA: unresolved condition. F8",true);continue;}
                    for(auto& hit:hits)next.points.push_back({hit,caption});
                }
            }catch(const std::exception&){SetStatus(L"ICIA: source unavailable. F8",true);}
            entry=std::move(next);
        }
        for(const auto& guide:entry.points){
            auto p=guide.hit;
            if(p.x<axes->lowX||p.x>axes->highX||float(p.y)<axes->y.GetMinimum()||
               float(p.y)>axes->y.GetMaximum())continue;
            float x=axes->MapX(p.x),y=axes->y.ValueToY(float(p.y));
            ink.DrawLine(plot.x,y,x,y,1,color);ink.DrawLine(x,y,x,bottom,1,color);
            if(p.throughX)ink.DrawLine(x,y,axes->MapX((std::min)(*p.throughX,axes->highX)),y,3,color);
            ink.DrawLine(x-4,y-4,x+4,y+4,2,color);ink.DrawLine(x-4,y+4,x+4,y-4,2,color);
            auto labelWidth=surface.MeasureText(guide.text,style).width;
            surface.DrawFormalText({guide.text,{(std::max)(plot.x,(std::min)(x+4,plot.x+plot.width-labelWidth)),bottom-18},style});
        }
    }
}
void hover(POINT point){
    if(!PtInRect(&g_app.preview,point)||g_dataMode)return;
    auto dashboard=PreviewDashboard();
    int w=g_app.preview.right-g_app.preview.left,h=g_app.preview.bottom-g_app.preview.top;
    auto x=point.x-g_app.preview.left,y=point.y-g_app.preview.top;
    std::string owner="main";
    if(dashboard){
        owner.clear();
        for(auto& l:Application::ResolveDashboardLayout(*dashboard,w,h))
            if(x>=l.x&&y>=l.y&&x<l.x+l.width&&y<l.y+l.height){
                x-=l.x;y-=l.y;owner="card:"+l.stableId;break;
            }
    }
    auto it=frames.find(owner);if(it==frames.end())return;
    auto& a=it->second;auto p=a.plot;
    double u=(x-p.x)/p.width,v=(y-p.y)/p.height;
    if(u<0||u>1||v<0||v>1)return;
    wchar_t tip[156]{};
    swprintf_s(tip,L"ICIA   X %.10g    Y %.10g    (cursor)    F8",std::lerp(a.lowX,a.highX,u),
        std::lerp(double(a.y.GetMaximum()),double(a.y.GetMinimum()),v));
    if(g_boardMode){
        auto hint=GetUILanguage()==UILanguage::TraditionalChinese?L"    Shift+點選連動 · Esc 清除":L"    Shift+click links rows · Esc clears";
        SetWindowTextW(g_app.status,(std::wstring(tip)+hint).c_str());
    }else SetWindowTextW(g_app.status,tip);
}
}
