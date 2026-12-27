namespace Board {
using namespace Application;
enum Id { Source=40500,Lock,Pairs,Previous,Next,Create,ClearPairs,Title,Page,Inspector,Cards,Details,Style,Tools,Auto,DeleteCard,Presentation,Change,Back,Global,Local,Caption,SaveText,ToLine,ToScatter,ToTable,ToValue,ToNote,ToMath,AlignLeft,AlignTop,AlignWidth,AlignHeight,Last };
struct Panel {
    std::vector<HWND> restore;
    std::vector<DatasetId> sources;
    PairPlan plan;
    std::vector<std::pair<size_t,size_t>> page;
    std::set<std::pair<size_t,size_t>> selected;
    uint64_t epoch=UINT64_MAX;
    size_t offset=0;
    bool presenting=false;
    double zoom=1,panX=0,panY=0;
    bool panning=false;
    POINT lastPan{};
    void constrain(){
        panX=std::clamp(panX,0.,1.-1./zoom);
        panY=std::clamp(panY,0.,1.-1./zoom);
    }
    POINT inverse(POINT p)const{
        auto r=g_app.preview;
        return {r.left+LONG(panX*(r.right-r.left)+(p.x-r.left)/zoom),
                r.top+LONG(panY*(r.bottom-r.top)+(p.y-r.top)/zoom)};
    }
    void zoomAt(POINT p,double factor){
        auto r=g_app.preview;
        double old=zoom;
        zoom=std::clamp(old*factor,1.,4.);
        panX+=(p.x-r.left)*(1./old-1./zoom)/std::max(1L,r.right-r.left);
        panY+=(p.y-r.top)*(1./old-1./zoom)/std::max(1L,r.bottom-r.top);
        constrain();
    }
    HWND W(int id){return GetDlgItem(g_app.window,id);}
    LRESULT Msg(int id,UINT msg,WPARAM a=0,LPARAM b=0){return SendMessageW(W(id),msg,a,b);}
    const wchar_t* Ls(const wchar_t* en,const wchar_t* zh){return GetUILanguage()==UILanguage::TraditionalChinese?zh:en;}
    // Keep programmatic focus moves within the list viewport. Native
    // LB_SETSEL can synchronously scroll a partially visible bottom item.
    static LRESULT CALLBACK ListProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
        if(m==LB_SETSEL && w && l>=0 && IsWindowVisible(h)){
            RECT client{},item{};GetClientRect(h,&client);
            if(SendMessageW(h,LB_GETITEMRECT,l,LPARAM(&item))!=LB_ERR &&
               (item.top<0||item.bottom>client.bottom)){
                const int rows=std::max(1L,client.bottom/std::max(1L,item.bottom-item.top));
                SendMessageW(h,LB_SETTOPINDEX,std::max(0,int(l)-rows/2),0);
            }
        }
        return DefSubclassProc(h,m,w,l);
    }
    void Init(){
        if(W(Source))return;
        for(int id:{Source,Lock})AddControl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,id);
        for(int id:{Pairs,Cards})AddControl(L"LISTBOX",L"",WS_HSCROLL|LBS_MULTIPLESEL|LBS_NOINTEGRALHEIGHT|LBS_NOTIFY|WS_VSCROLL|WS_TABSTOP,id);
        AddControl(L"EDIT",L"",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,Caption);
        SetWindowSubclass(W(Cards),ListProc,1,0);
        Msg(Caption,EM_SETLIMITTEXT,2048);
        AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,SaveText);
        for(int id:{Title,Inspector,Page,Details})AddControl(L"STATIC",L"",SS_NOPREFIX,id);
        for(int id:{Previous,Next,Create,ClearPairs,Style,Tools,Auto,DeleteCard,Presentation,Change,Back,Global,Local})
            AddControl(L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,id);
    }
    void Text(int id,std::wstring s){SetWindowTextW(W(id),s.c_str());}
    void Add(int id,const std::wstring& s){if(id==Pairs||id==Cards)Msg(id,LB_SETHORIZONTALEXTENT,Scale(320));Msg(id,id==Pairs||id==Cards?LB_ADDSTRING:CB_ADDSTRING,0,LPARAM(s.c_str()));}
    const DatasetRecord* Record(){
        auto i=size_t(Msg(Source,CB_GETCURSEL));
        return i<sources.size()?g_app.session.Datasets().Resolve(sources[i]):nullptr;
    }
    void Candidates(bool reset){
        const bool redraw=IsWindowVisible(W(Pairs))!=FALSE;
        if(redraw)Msg(Pairs,WM_SETREDRAW,FALSE);
        auto record=Record();Msg(Pairs,LB_RESETCONTENT);page.clear();
        if(reset){
            Msg(Lock,CB_RESETCONTENT);selected.clear();offset=0;
            Add(Lock,Ls(L"Explore all pairs",L"自動探索"));
            if(record){
                plan=PlanPairs(record->dataset);
                for(auto index:plan.eligible)Add(Lock,L"X = "+Utf8AxisLabel(record->dataset.columns[index].displayName));
            }else plan={};
            Msg(Lock,CB_SETCURSEL,0);
        }
        page=plan.Page(offset,12);
        if(record)for(auto pair:page){
            auto& cols=record->dataset.columns;
            Add(Pairs,Utf8AxisLabel(cols[pair.first].displayName)+L" × "+Utf8AxisLabel(cols[pair.second].displayName));
            if(selected.contains(pair))Msg(Pairs,LB_SETSEL,TRUE,Msg(Pairs,LB_GETCOUNT)-1);
        }
        if(redraw){Msg(Pairs,WM_SETREDRAW,TRUE);InvalidateRect(W(Pairs),nullptr,TRUE);}
        Text(Page,std::to_wstring(page.empty()?0:offset+1)+L"–"+std::to_wstring(offset+page.size())+L" / "+std::to_wstring(plan.count)+
            L"   ·   "+std::to_wstring(selected.size())+Ls(L" selected",L" 已選"));
        EnableWindow(W(Previous),offset>0);EnableWindow(W(Next),offset+page.size()<plan.count);
        EnableWindow(W(Create),!selected.empty());
    }
    bool Chosen(const DashboardCard& c){
        return std::find(g_app.selectedDashboardCards.begin(),g_app.selectedDashboardCards.end(),c.stableId)!=g_app.selectedDashboardCards.end();
    }
    void Inspect(bool rebuild=true){
        if(rebuild)Msg(Cards,LB_RESETCONTENT);
        size_t count=0;std::wstring info,caption;bool note=false,chart=false;
        if(auto board=PreviewDashboard())for(auto& c:board->cards){
            auto title=c.title.empty()?Utf8AxisLabel(c.stableId):c.title;
            static constexpr const wchar_t* tags[]={L"",L"▤ ",L"# ",L"A ",L"ƒ "};
            title=tags[int(c.content)]+title;
            if(board->layout==DashboardLayout::Research)title=L"["+std::to_wstring(1+c.slot/4)+L"] "+title;
            if(rebuild)Add(Cards,title);
            if(!Chosen(c))continue;
            if(rebuild)Msg(Cards,LB_SETSEL,TRUE,Msg(Cards,LB_GETCOUNT)-1);
            ++count;
            chart=c.content==BoardContent::Chart;note=c.content==BoardContent::Note||c.content==BoardContent::Math;
            caption=c.annotation;
            auto binding=g_app.datasetBindingsCandidate.dashboardCards.find(c.stableId);
            if(binding!=g_app.datasetBindingsCandidate.dashboardCards.end())
                if(auto r=g_app.session.Datasets().Resolve(binding->second))
                    info=r->displayName+L" · r"+std::to_wstring(r->revision)+L"\r\n"+Utf8AxisLabel(c.mapping.xColumnId)+L" → "+Utf8AxisLabel(c.mapping.yColumnId);
            if(board->layout==DashboardLayout::Research){
                auto p=c.usesExplicitPlacement?c.placement:ResolveDashboardCardPlacement(board->layout,c.slot);
                info=Utf8AxisLabel(c.mapping.xColumnId)+L" → "+Utf8AxisLabel(c.mapping.yColumnId)+L"   ("+
                    std::to_wstring(p.column)+L", "+std::to_wstring(p.row)+L")\r\n"+
                    Ls(L"Drag · Shift to resize",L"拖曳移動 · Shift 調整大小");
            }
        }
        if(count==1&&chart){
            using namespace Application::SnapshotHistory;
            auto& bindings=g_app.datasetBindingsCandidate.dashboardCards;
            auto it=bindings.find(g_app.selectedDashboardCards.front());
            auto& db=g_app.session.Datasets();
            auto record=it==bindings.end()?nullptr:db.Resolve(it->second);
            if(record){
                auto ref=describe(*record);
                if((!record->analysis.empty()||!record->dataset.lineage.empty())&&
                    status(db,*record,ref)!=Application::SnapshotHistory::State::Current)
                    info=Ls(L"Historical or unverified source · ",L"歷史或待確認來源 · ")+record->displayName;
            }
        }
        if(count==1&&note)info=Ls(L"Edit the annotation below",L"編輯下方說明文字");
        Text(Caption,count==1&&note?caption:L"");
        EnableWindow(W(Caption),count==1&&note);EnableWindow(W(SaveText),count==1&&note);
        Text(Details,count==1?info:count?std::to_wstring(count)+Ls(L" selected · batch",L" 張已選 · 批次"):Ls(L"Select a card to edit",L"請選擇圖表"));
        EnableWindow(W(Global),chart&&count==1 && g_app.selectedDashboardCard.starts_with("pairs."));EnableWindow(W(Local),IsWindowEnabled(W(Global)));EnableWindow(W(Style),chart&&count==1);EnableWindow(W(DeleteCard),count>0);EnableWindow(W(Change),count>0);
    }
    void Refresh(){
        if(epoch!=g_app.liveDocument.Revision()){
            cancelPage();activePage.reset();recent={};
            epoch=g_app.liveDocument.Revision();
            // A card transaction changes the document revision, not the chosen analysis.
            const auto previous=size_t(Msg(Source,CB_GETCURSEL));
            std::optional<DatasetId> selectedSource;
            if(previous<sources.size())selectedSource=sources[previous];
            sources.clear();Msg(Source,CB_RESETCONTENT);
            for(auto& [id,r]:g_app.session.Datasets().Records()){
                sources.push_back(id);Add(Source,r.displayName+L" · r"+std::to_wstring(r.revision));
            }
            int index=0;
            if(selectedSource){
                auto found=std::find(sources.begin(),sources.end(),*selectedSource);
                index=found==sources.end()?-1:int(found-sources.begin());
            }
            Msg(Source,CB_SETCURSEL,index);Candidates(true);
            if(g_boardMode && !g_dataMode && g_app.CurrentDashboardSource() && g_app.session.Dashboard() &&
               g_app.session.Dashboard()->layout==DashboardLayout::Research){
                auto job=std::make_shared<ResearchPageJob>(g_app.session);
                if(job->eligible() && SetTimer(g_app.window,pageTimer,16,nullptr)){
                    pendingPage=std::move(job);submitted=false;
                    requestedAt=GetTickCount64();pollPage();
                    InvalidateRect(g_app.window,&g_app.preview,FALSE);
                }
            }
        }
        Inspect();
    }
    void Layout(){
        Init();
        for(HWND w:restore)if(IsWindow(w))ShowWindow(w,SW_HIDE);
        for(HWND w:g_app.visibleInspectorControls)ShowWindow(w,SW_HIDE);
        ShowWindow(g_app.apply,SW_HIDE);ShowWindow(g_app.status,SW_HIDE);
        Text(Title,Ls(L"Data · Scatter pairs",L"資料 · 散點配對"));Text(Inspector,Ls(L"Research board",L"研究畫布"));
        Text(Previous,L"‹");Text(Next,L"›");Text(Create,Ls(L"Create",L"建立"));Text(ClearPairs,Ls(L"Clear",L"清除"));
        Text(Global,Ls(L"Board filter",L"全域篩選"));Text(Local,Ls(L"Card filter",L"個別篩選"));
        Text(Style,Ls(L"Style",L"樣式"));Text(Tools,Ls(L"Tools",L"工具"));Text(Auto,Ls(L"Auto layout",L"自動布局"));
        Text(Change,Ls(L"Content / align…",L"內容 / 對齊…"));Text(SaveText,Ls(L"Apply note",L"套用說明"));Text(DeleteCard,Ls(L"Remove",L"移除"));
        Text(Presentation,Ls(L"Present",L"展示"));Text(Back,Ls(L"Edit",L"編輯"));
        int u=Scale(Workflow::WorkspaceUI::Current::metrics.controlHeight),gap=Scale(6);
        auto stack=[&](RECT area,bool left){
            int x=area.left+gap,y=area.top+gap,width=area.right-area.left-gap*2;
            auto place=[&](int id,int height,int side=0){
                Move(W(id),x+(side==2?(width+gap)/2:0),y,side?(width-gap)/2:width,id==Source||id==Lock?u*8:height);
                ShowWindow(W(id),presenting?SW_HIDE:SW_SHOWNA);
                if(side!=1)y+=height+gap;
            };
            if(left){
                place(Title,u);place(Source,u);place(Lock,u);place(Page,u);
                place(Pairs,std::max(u,int(area.bottom)-y-2*u-4*gap));
                place(Previous,u,1);place(Next,u,2);place(Create,u,1);place(ClearPairs,u,2);
            }else{
                place(Inspector,u);place(Cards,std::max(u,int(area.bottom)-y-8*u-9*gap));
                place(Details,2*u);place(Caption,u,1);place(SaveText,u,2);place(Style,u,1);place(Tools,u,2);place(Change,u);place(Global,u,1);place(Local,u,2);
                place(Auto,u,1);place(DeleteCard,u,2);place(Presentation,u);
            }
        };
        stack(g_app.left,true);stack(g_app.inspector,false);
        Move(W(Back),g_app.preview.left,g_app.preview.top-Scale(36),Scale(80),u);
        ShowWindow(W(Back),presenting?SW_SHOWNA:SW_HIDE);
        Move(g_app.timelineToggle,g_app.preview.left+Scale(90),g_app.preview.top-Scale(36),Scale(108),u);
        if(epoch!=g_app.liveDocument.Revision() || Msg(Cards,LB_GETCOUNT)<=0)Refresh();
    }
    void Save(DashboardState dashboard,DatasetConsumerBindings bindings){
        auto committed=g_app.session.CommitDocument(PreviewState(),g_app.datasetCandidate,dashboard,g_app.session.Datasets(),bindings);
        if(!committed.Applied()){MessageBoxW(g_app.window,committed.error.c_str(),L"Dashboard",MB_OK);return;}
        g_app.RestoreDashboardCandidate();g_app.datasetBindingsCandidate=g_app.session.DatasetBindings();
        g_app.selectedDashboardCards.clear();g_app.selectedDashboardCard.clear();
        if(!dashboard.cards.empty())SelectDashboardCard(dashboard.cards.back().stableId,false);
        SynchronizeDashboardChromeVisibility();MarkDocumentDirty();RequestPreviewPresentation(true);Refresh();
    }
    static constexpr UINT_PTR pageTimer=484;
    std::shared_ptr<ResearchPageJob> pendingPage,activePage,draining;
    std::array<std::shared_ptr<ResearchPageJob>,2> recent{};
    std::string pageFocus;
    unsigned pageIndex{};
    ULONGLONG requestedAt{};
    bool submitted=false;
    void cancelPage(){
        if(!pendingPage)return;
        KillTimer(g_app.window,pageTimer);
        pendingPage->cancel();
        if(submitted)draining=pendingPage;
        pendingPage.reset();
        InvalidateRect(g_app.window,&g_app.preview,FALSE);
    }
    void pollPage(){
        if(!pendingPage)return;
        if(!g_boardMode || epoch!=g_app.liveDocument.Revision() || !pendingPage->current(g_app.session)){
            cancelPage();return;
        }
        if(!submitted){
            if(!draining || draining->done()){
                draining.reset();
                submitted=SharedDataTaskExecutor().Submit([job=pendingPage](std::stop_token stop){
                    Trace phase("pageValidateProject");
                    if(stop.stop_requested())job->cancel();
                    job->run();
                },320ULL*1024*1024,DataTaskExecutor::Priority::Interactive);
            }
            if(!submitted && GetTickCount64()-requestedAt>5000){
                cancelPage();Refresh();SetStatus(L"Dashboard busy. Retry page selection.",true);
            }
            return;
        }
        if(!pendingPage->done())return;
        KillTimer(g_app.window,pageTimer);
        auto job=std::move(pendingPage);
        if(job->refresh()){
            Trace trace("refreshVisible");
            if(job->acceptRefresh(g_app.session))activePage=std::move(job);
            // Failure falls back to the regular per-card validation path.
            RequestPreviewPresentation(true);
            InvalidateRect(g_app.window,&g_app.preview,FALSE);
            return;
        }
        Trace trace("pagePublish");
        auto result=job->publish(g_app.session);
        if(!result.Applied()){
            Refresh();SetStatus(result.error,true);InvalidateRect(g_app.window,&g_app.preview,FALSE);return;
        }
        MEMORYSTATUSEX memory{sizeof(memory)};
        if(GlobalMemoryStatusEx(&memory) && memory.ullAvailPhys>1536ULL*1024*1024){
            if(!recent[0])recent[0]=std::move(recent[1]);
            recent[1]=std::move(recent[0]);recent[0]=std::move(activePage);
            for(auto& old:recent)if(old)job->carry(*old);
        }else recent={};
        activePage=std::move(job);
        g_app.RestoreDashboardCandidate();
        SelectDashboardCard(pageFocus,false);
        SynchronizeDashboardChromeVisibility();MarkDocumentDirty();
        epoch=g_app.liveDocument.Revision();
        Msg(Cards,LB_SETSEL,FALSE,-1);
        const auto& cards=PreviewDashboard()->cards;
        for(size_t j=0;j<cards.size();++j)if(cards[j].stableId==pageFocus)Msg(Cards,LB_SETSEL,TRUE,j);
        Inspect(false);RequestPreviewPresentation(true);
    }
    void Command(int id,int event){
        if(pendingPage && id!=Cards && event==BN_CLICKED)cancelPage();
        if(epoch!=g_app.liveDocument.Revision()){Refresh();return;}
        if(id==Source && event==CBN_SELCHANGE){Candidates(true);return;}
        if(id==Lock && event==CBN_SELCHANGE && Record()){
            auto index=Msg(Lock,CB_GETCURSEL);
            plan=PlanPairs(Record()->dataset);
            if(index>0 && size_t(index)<=plan.eligible.size())plan=PlanPairs(Record()->dataset,plan.eligible[index-1]);
            offset=0;selected.clear();Candidates(false);return;
        }
        if(id==Pairs && event==LBN_SELCHANGE){
            for(size_t i=0;i<page.size();++i){
                if(Msg(Pairs,LB_GETSEL,i)>0)selected.insert(page[i]);else selected.erase(page[i]);
            }
            Candidates(false);return;
        }
        if(id==Cards && event==LBN_SELCHANGE && PreviewDashboard()){
            Trace metric("select");
            g_app.selectedDashboardCards.clear();g_app.selectedDashboardCard.clear();
            int i=0;for(auto& c:PreviewDashboard()->cards)if(Msg(Cards,LB_GETSEL,i++)>0)SelectDashboardCard(c.stableId,true);
            if(PreviewDashboard()->layout==DashboardLayout::Research){
                for(const auto& c:PreviewDashboard()->cards)if(Chosen(c)&&!c.visible){
                    const auto focus=c.stableId;
                    if(pendingPage && !pendingPage->refresh() && pageIndex==c.slot/4 && pendingPage->current(g_app.session)){
                        pageFocus=focus;return;
                    }
                    cancelPage();
                    metric.mark("snapshot");
                    if(g_app.session.Dashboard()){
                        auto job=std::make_shared<ResearchPageJob>(g_app.session,c.slot/4);
                        if(job->eligible()){
                            if(!SetTimer(g_app.window,pageTimer,16,nullptr)){
                                Refresh();SetStatus(L"Unable to schedule dashboard page.",true);return;
                            }
                            pageIndex=c.slot/4;pageFocus=focus;pendingPage=std::move(job);submitted=false;
                            requestedAt=GetTickCount64();
                            for(auto& old:recent)if(old && pendingPage->reuse(*old)){
                                old.reset();submitted=true;metric.mark("pageCacheHit");break;
                            }
                            metric.mark("schedule");
                            pollPage();InvalidateRect(g_app.window,&g_app.preview,FALSE);return;
                        }
                    }
                    metric.mark("validation");
                    auto result=g_app.session.CommitResearchPage(focus);
                    metric.mark("request");
                    if(!result.Applied()){
                        MessageBoxW(g_app.window,result.error.c_str(),L"Dashboard",MB_OK);
                        Refresh();return;
                    }
                    g_app.RestoreDashboardCandidate();
                    SelectDashboardCard(focus,false);
                    SynchronizeDashboardChromeVisibility();MarkDocumentDirty();
                    // Only visibility changed. Preserve candidate choices and the list viewport.
                    epoch=g_app.liveDocument.Revision();
                    Msg(Cards,LB_SETSEL,FALSE,-1);
                    const auto& cards=PreviewDashboard()->cards;
                    for(size_t j=0;j<cards.size();++j)if(cards[j].stableId==focus)Msg(Cards,LB_SETSEL,TRUE,j);
                    Inspect(false);RequestPreviewPresentation(true);return;
                }
            }
            cancelPage();
            Inspect(false);InvalidateRect(g_app.window,&g_app.preview,FALSE);return;
        }
        if(event!=BN_CLICKED)return;
        if(id==Previous||id==Next||id==ClearPairs){
            if(id==ClearPairs)selected.clear();
            if(id==Previous && offset>=12)offset-=12;
            if(id==Next && offset+12<plan.count)offset+=12;
            Candidates(false);return;
        }
        if(id==Style){OpenDashboardCardStyleEditor(false);return;}
        if(id==Tools){ShowDashboardMenu();Inspect();return;}
        if(id==Change){
            HMENU menu=CreatePopupMenu();
            auto item=[&](int cmd,const wchar_t* en,const wchar_t* zh){AppendMenuW(menu,MF_STRING,cmd,Ls(en,zh));};
            item(ToLine,L"Line",L"折線");item(ToScatter,L"Scatter",L"散點");
            item(ToTable,L"XY table",L"XY 表格");item(ToValue,L"Value · first Y by row ID",L"數值 · 首列 Y（依列 ID）");
            item(ToNote,L"Text",L"文字");item(ToMath,L"Math annotation",L"數學說明");
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            item(AlignLeft,L"Align left",L"靠左對齊");item(AlignTop,L"Align top",L"靠上對齊");
            item(AlignWidth,L"Equal width",L"等寬");item(AlignHeight,L"Equal height",L"等高");
            RECT r{};GetWindowRect(W(Change),&r);
            int choice=Workflow::WorkspaceUI::Native::TrackMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,r.left,r.bottom,0,g_app.window,nullptr);
            DestroyMenu(menu);
            if(choice)Command(choice,0);return;
        }
        if(id==Presentation || id==Back){
            presenting=id==Presentation;RECT r{};GetClientRect(g_app.window,&r);LayoutControls(r.right,r.bottom);
            RequestPreviewPresentation(true);return;
        }
        auto dashboard=g_app.dashboardCandidate.value_or(DashboardState{});
        auto bindings=g_app.datasetBindingsCandidate;
        if(id>=SaveText&&id<Last){
            auto keep=g_app.selectedDashboardCards;
            if(keep.empty())return;
            auto error=[&]{MessageBoxW(g_app.window,Ls(L"Select compatible, unfiltered cards on one page.",L"請選擇同頁且無篩選的相容容器。"),L"Dashboard",MB_OK);};
            if(id>=AlignLeft){
                if(keep.size()<2||dashboard.cards.size()==5){error();return;}
                dashboard.layout=DashboardLayout::Research;
                std::optional<DashboardGridPlacement> ref;
                for(auto& c:dashboard.cards)if(Chosen(c)){
                    if(!c.visible){error();return;}
                    auto p=c.usesExplicitPlacement?c.placement:ResolveDashboardCardPlacement(dashboard.layout,c.slot);
                    if(!ref)ref=p;
                    if(id==AlignLeft)p.column=ref->column;
                    if(id==AlignTop)p.row=ref->row;
                    if(id==AlignWidth)p.columnSpan=ref->columnSpan;
                    if(id==AlignHeight)p.rowSpan=ref->rowSpan;
                    if(p.row+p.rowSpan>100||p.column+p.columnSpan>100){error();return;}
                    c.placement=p;c.usesExplicitPlacement=true;
                }
            }else for(auto& c:dashboard.cards)if(Chosen(c)){
                if(id==SaveText){
                    if(keep.size()!=1||(c.content!=BoardContent::Note&&c.content!=BoardContent::Math))return;
                    c.annotation=WindowText(W(Caption));continue;
                }
                auto ref=bindings.dashboardCards.find(c.stableId);
                auto record=ref==bindings.dashboardCards.end()?nullptr:g_app.session.Datasets().Resolve(ref->second);
                if(!record||!c.multiDatasetSources.empty()||c.localFilter||c.boardFilter){error();return;}
                c.valueRow.reset();
                if(id==ToValue){
                    if(record->dataset.rows.empty()){error();return;}
                    c.valueRow=record->dataset.rows[0].stableId;
                }
                c.content=id==ToTable?BoardContent::Table:id==ToValue?BoardContent::Value:
                    id==ToNote?BoardContent::Note:id==ToMath?BoardContent::Math:BoardContent::Chart;
                if(id==ToLine||id==ToScatter)c.chart.chartType=int(id==ToLine?ChartType::Line:ChartType::Scatter);
            }
            Save(std::move(dashboard),std::move(bindings));
            g_app.selectedDashboardCards=keep;g_app.selectedDashboardCard=keep.front();Inspect();return;
        }
        if(id==Global || id==Local){
            auto current=std::find_if(dashboard.cards.begin(),dashboard.cards.end(),[&](const auto& c){return Chosen(c);});
            if(current==dashboard.cards.end() || !current->stableId.starts_with("pairs."))return;
            auto it=bindings.dashboardCards.find(current->stableId);if(it==bindings.dashboardCards.end())return;
            auto record=g_app.session.Datasets().Resolve(it->second);if(!record)return;
            EditorStateSession::DatasetChartState edit;
            edit.dataset=record->dataset;edit.mapping=current->mapping;
            edit.filter=id==Global?current->boardFilter:current->localFilter;
            auto response=ShowStandaloneDataOperationsDialog(g_app.window,edit,StandaloneDataOperationsUI::Page::Filtering);
            if(!response || epoch!=g_app.liveDocument.Revision())return;
            for(auto& card:dashboard.cards){
                if(card.content!=BoardContent::Chart||!card.stableId.starts_with("pairs.") || (id==Local && !Chosen(card)))continue;
                auto binding=bindings.dashboardCards.find(card.stableId);
                if(binding==bindings.dashboardCards.end() || binding->second!=it->second)continue;
                (id==Global?card.boardFilter:card.localFilter)=response->filter;
                card.predicateSource=(card.boardFilter||card.localFilter)?it->second:DatasetId{};
            }
            Save(std::move(dashboard),std::move(bindings));return;
        }
        if(id==Create){
            auto source=Record();if(!source || selected.empty())return;
            if(dashboard.cards.size()+selected.size()>50){
                MessageBoxW(g_app.window,Ls(L"Maximum 50 saved charts.",L"最多保存 50 張圖表。"),L"Dashboard",MB_OK);return;
            }
            if(MessageBoxW(g_app.window,Ls(L"Confirm quantitative X/Y pairs. Missing or invalid observations follow the chart adapter. Apply automatic layout?",L"確認 X/Y 為量化資料，缺失與無效觀測依圖表規則處理。套用自動布局？"),L"Dashboard",MB_OKCANCEL)!=IDOK)return;
            if(epoch!=g_app.liveDocument.Revision()){Refresh();return;}
            for(auto [x,y]:selected){
                DashboardCard card;
                card.stableId="pairs."+std::to_string(epoch)+"."+std::to_string(dashboard.cards.size());
                card.chart=PreviewState();
                card.chart.backgroundColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Workflow::WorkspaceUI::Current::Panel);
                card.chart.backgroundBorderColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Workflow::WorkspaceUI::Current::ControlBorder);
                card.chart.markerSize=2;card.chart.axisLabelSize=11;card.chart.axisWidth=1;
                card.chart.axisColor=Workflow::WorkspaceUI::TypedRgbFromColorRef(Workflow::WorkspaceUI::Current::Text);card.chart.chartType=int(ChartType::Scatter);
                auto& columns=source->dataset.columns;
                card.title=Utf8AxisLabel(columns[x].displayName)+L" × "+Utf8AxisLabel(columns[y].displayName);
                card.mapping.mode=DataModel::DatasetChartMappingMode::Explicit;
                card.mapping.xColumnId=columns[x].id;card.mapping.yColumnId=columns[y].id;
                for(auto& existing:dashboard.cards)if(existing.predicateSource==source->id && existing.boardFilter){
                    card.predicateSource=source->id;card.boardFilter=existing.boardFilter;break;
                }
                bindings.dashboardCards[card.stableId]=source->id;
                dashboard.cards.push_back(std::move(card));
            }
        }else if(id==DeleteCard){
            std::erase_if(dashboard.cards,[&](auto& c){
                if(!Chosen(c))return false;
                bindings.dashboardCards.erase(c.stableId);
                std::erase_if(dashboard.animationTracks,[&](auto& t){return t.cardId==c.stableId;});
                return true;
            });
        }else if(id!=Auto)return;
        auto n=dashboard.cards.size();
        bool paged=n>5;
        dashboard.layout=paged?DashboardLayout::Research:n<=1?DashboardLayout::Single:n==2?DashboardLayout::TwoByOne:n<=4?DashboardLayout::TwoByTwo:DashboardLayout::ThreeAboveTwoBelow;
        dashboard.columnSplitRatio.reset();dashboard.rowSplitRatio.reset();
        unsigned slot=0;for(auto& c:dashboard.cards){c.slot=slot++;c.usesExplicitPlacement=false;c.visible=!paged||c.slot/4==(n-1)/4;}
        Save(std::move(dashboard),std::move(bindings));
    }
} panel;
}
void EnterBoard(){
    Board::Trace metrics("toBoard");
    if(g_dataMode && g_deferredBoardExit && !g_resumeEditorPlayback &&
       !g_app.dataViewTransitionActive && (g_workspaceEntryRevision==g_app.liveDocument.Revision() ||
       (g_app.CurrentDashboardSource() && g_app.session.Dashboard() &&
        g_app.session.Dashboard()->layout==Application::DashboardLayout::Research))){
        // A revision change invalidates projections, not the hidden editor controls.
        // Refresh() below rebuilds candidates and schedules only the visible page.
        if(g_workspaceEntryRevision!=g_app.liveDocument.Revision()){
            Board::Reset();
            Board::panel.cancelPage();
            Board::panel.activePage.reset();
            Board::panel.recent={};
        }
        // Direct return to the same board. Avoid restoring, laying out and hiding
        // the entire Visualization inspector and projecting an unused main chart.
        if(!g_statsMode)g_dataFocus=GetFocus();
        ShowWindow(g_statsMode?g_statsWorkspace:g_dataWorkspace,SW_HIDE);
        g_dataMode=false;g_statsMode=false;g_deferredBoardExit=false;g_boardMode=true;
        RebuildApplicationMenu();
        RedrawWindow(g_app.window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
    }else if(!g_boardMode){
        SwitchWorkspace(false);
        Board::panel.presenting=false;Board::panel.zoom=1;Board::panel.panX=Board::panel.panY=0;
        Board::panel.Init();Board::panel.restore.clear();
        for(auto w=GetWindow(g_app.window,GW_CHILD);w;w=GetWindow(w,GW_HWNDNEXT)){
            int id=GetDlgCtrlID(w);
            if(IsShellModeControl(w)||(id>=Board::Source && id<Board::Last)||w==g_app.exportPng ||
               (id>=IdTimelinePlay && id<=IdTimelineDuration) || w==g_app.timelineToggle)continue;
            if(Workflow::HasExplicitVisibleStyle(w))Board::panel.restore.push_back(w);
        }
        g_boardMode=true;
    }
    RECT r{};GetClientRect(g_app.window,&r);LayoutControls(r.right,r.bottom);
    SetFocus(Board::panel.W(Board::Source));
}
void LeaveBoard(bool enteringData=false){
    Board::panel.cancelPage();
    Board::panel.recent={};
    if(!g_boardMode)return;
    g_boardMode=false;
    if(!enteringData){Board::panel.presenting=false;Board::panel.zoom=1;Board::panel.panX=Board::panel.panY=0;}
    for(int id=Board::Source;id<Board::Last;++id)ShowWindow(Board::panel.W(id),SW_HIDE);
    // Data and Statistics own the next layout. Keep the editor hidden until
    // it is actually requested, including its preview projection.
    if(enteringData)return;
    for(auto w:Board::panel.restore)if(IsWindow(w))ShowWindow(w,SW_SHOWNA);
    RECT r{};GetClientRect(g_app.window,&r);LayoutControls(r.right,r.bottom);
    RequestPreviewPresentation(true);
}
