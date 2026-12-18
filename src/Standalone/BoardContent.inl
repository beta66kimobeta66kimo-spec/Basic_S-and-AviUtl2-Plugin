// Rendering reads only the visible rows and referenced columns.
bool DrawBoardContent(const Application::DashboardCard& card,int width,int height,
        Rendering::RgbaSurface& surface,std::wstring& diagnostic){
    using Application::BoardContent;
    auto& refs=g_app.session.DatasetBindings().dashboardCards;
    auto binding=refs.find(card.stableId);
    auto record=binding==refs.end()?nullptr:g_app.session.Datasets().Resolve(binding->second);
    if(!record){diagnostic=L"Unresolved board source";return false;}
    auto& d=record->dataset;
    StandaloneRenderBackend target(width,height);
    auto rgb=[](auto value){return Workflow::WorkspaceUI::TypedRgbFromColorRef(value);};
    target.Clear(rgb(Panel));
    float gap=float(Scale(10)),size=float(Scale(13)),step=size+gap*.65f;
    auto draw=[&](std::wstring value,float x,float y,float end,float pt,auto color){
        if(end<=x||y>=height)return;
        TextStyle style;style.color=rgb(color);style.fontSize=pt;
        style.clipRect=TextRect{x,y,end,float(height)};
        target.DrawFormalText({value,{x,y},style});
    };
    draw(record->displayName+L"   r"+std::to_wstring(record->revision),gap,gap,width-gap,size,SecondaryText);
    float y=gap+step*1.3f;
    if(card.content==BoardContent::Math||card.content==BoardContent::Note){
        float pt=card.content==BoardContent::Math?size*1.3f:size;
        auto note=card.annotation.empty()?card.title:card.annotation;
        TextStyle measure;measure.fontSize=pt;
        std::wstring line;
        for(size_t i=0;i<note.size()&&y<height;++i){
            auto c=note[i];
            auto next=line+c;
            if(c==L'\n'||(!line.empty()&&target.MeasureText(next,measure).width>width-2*gap)){
                draw(line,gap,y,width-gap,pt,Text);y+=pt+gap*.6f;line.clear();
            }
            if(c!=L'\n')line+=c;
        }
        draw(line,gap,y,width-gap,pt,Text);
    }else{
        auto find=[&](auto& id){
            size_t i=0;while(i<d.columns.size()&&d.columns[i].id!=id)++i;return i;
        };
        auto x=find(card.mapping.xColumnId),v=find(card.mapping.yColumnId);
        if(v>=d.columns.size()||(card.content==BoardContent::Table&&x>=d.columns.size())){
            diagnostic=L"Board column unavailable";return false;
        }
        auto field=[&](size_t col){return Utf8AxisLabel(d.columns[col].displayName);};
        auto value=[&](size_t row,size_t col){
            return Utf8AxisLabel(DataModel::FormatDatasetCell(d.columns[col],d.rows[row].cells[col]));
        };
        if(card.content==BoardContent::Table){
            float mid=width*.5f;
            draw(field(x),gap,y,mid-gap,size,Accent);draw(field(v),mid,y,width-gap,size,Accent);
            for(size_t i=0;i<d.rows.size()&&(y+=step)+size<height;++i){
                draw(value(i,x),gap,y,mid-gap,size,Text);draw(value(i,v),mid,y,width-gap,size,Text);
            }
        }else{
            draw(field(v)+L"   #"+std::to_wstring(*card.valueRow),gap,y,width-gap,size,Accent);
            size_t i=0;
            while(i<d.rows.size()&&d.rows[i].stableId!=*card.valueRow)++i;
            draw(i==d.rows.size()?L"Missing row":value(i,v),gap,y+step*1.3f,width-gap,size*1.8f,Text);
        }
    }
    return surface.ImportOpaqueRgb(target.Pixels(),width,height);
}
