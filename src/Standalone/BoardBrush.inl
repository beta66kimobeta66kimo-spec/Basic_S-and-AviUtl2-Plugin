// Transient linked observations. Blit after the cached raster, never into exports.
namespace BoardBrush {
struct Mark {std::string card;double x,y;};
struct BrushState {
    uint64_t epoch{};
    std::string origin;
    Research::Selection selection;
    std::vector<Mark> points;
    bool limited=false;
};
std::optional<BrushState> current;
bool inside(const ProbeOverlay::Viewport& axes,double x,double y){
    return x>=axes.lowX&&x<=axes.highX&&y>=axes.y.GetMinimum()&&y<=axes.y.GetMaximum();
}
void pick(POINT point){
    current.reset();
    const auto* board=PreviewDashboard();
    if(!board||ProbeOverlay::documentEpoch!=g_app.liveDocument.Revision())return;
    const auto id=DashboardCardAtPoint(point);
    const auto& links=g_app.session.DatasetBindings().dashboardCards;
    auto link=links.find(id);
    auto frame=ProbeOverlay::frames.find("card:"+id);
    if(link==links.end()||frame==ProbeOverlay::frames.end())return;
    auto snapshot=g_app.session.Datasets().Capture(link->second);
    if(!snapshot)return;
    const auto& a=frame->second;
    auto r=g_app.preview;
    auto layout=Application::ResolveDashboardLayout(*board,r.right-r.left,r.bottom-r.top);
    auto target=std::find_if(layout.begin(),layout.end(),[&](auto& l){return l.stableId==id;});
    auto source=std::find_if(board->cards.begin(),board->cards.end(),[&](auto& c){return c.stableId==id;});
    if(target==layout.end()||source==board->cards.end())return;
    double x=point.x-r.left-target->x,y=point.y-r.top-target->y;
    double radius=Scale(6)/Board::panel.zoom;
    BrushState next;
    next.epoch=g_app.liveDocument.Revision();next.origin=id;
    auto pair=[&](const auto& c){
        return Research::Candidate{snapshot->Id(),snapshot->Revision(),c.mapping.xColumnId,c.mapping.yColumnId,c.stableId};
    };
    next.selection=Research::Brush(pair(*source),*snapshot,[&](double u,double v){
        if(!inside(a,u,v))return false;
        double dx=a.MapX(u)-x,dy=a.y.ValueToY(float(v))-y;
        return dx*dx+dy*dy<=radius*radius;
    });
    if(next.selection.members.empty())return;
    auto rows=Research::ResolveSelection(next.selection,*snapshot);
    for(const auto& c:board->cards){
        auto dst=links.find(c.stableId);
        if(!c.visible||dst==links.end()||dst->second!=link->second||
           !ProbeOverlay::frames.contains("card:"+c.stableId))continue;
        auto [i,j]=Research::PairIndices(pair(c),*snapshot);
        size_t count=0;
        for(auto index:rows){
            auto& row=snapshot->Dataset().rows[index];
            auto u=DataModel::ExactNumericProjection(row.cells.at(i));
            auto v=DataModel::ExactNumericProjection(row.cells.at(j));
            if(!u||!v)continue;
            if(++count>2048){next.limited=true;break;}
            next.points.push_back({c.stableId,*u,*v});
        }
    }
    current=std::move(next);
}
void overlay(HDC dc,int width,int height){
    if(!current||!g_boardMode)return;
    if(current->epoch!=g_app.liveDocument.Revision()){current.reset();return;}
    const auto* board=PreviewDashboard();if(!board)return;
    auto r=g_app.preview;
    auto layout=Application::ResolveDashboardLayout(*board,width,height);
    int saved=SaveDC(dc);if(!saved)return;
    IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
    SelectObject(dc,GetStockObject(DC_PEN));SelectObject(dc,GetStockObject(NULL_BRUSH));
    SetDCPenColor(dc,RGB(240,155,58));
    const int radius=Scale(5);
    for(const auto& l:layout){
        auto f=ProbeOverlay::frames.find("card:"+l.stableId);
        if(f==ProbeOverlay::frames.end())continue;
        auto& a=f->second;
        for(auto& p:current->points)if(p.card==l.stableId&&inside(a,p.x,p.y)){
            int px=r.left+int((l.x+a.MapX(p.x)-Board::panel.panX*width)*Board::panel.zoom);
            int py=r.top+int((l.y+a.y.ValueToY(float(p.y))-Board::panel.panY*height)*Board::panel.zoom);
            Ellipse(dc,px-radius,py-radius,px+radius+1,py+radius+1);
        }
    }
    RestoreDC(dc,saved);
}
}
