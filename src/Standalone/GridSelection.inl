// Data grid has identity row ordering in one snapshot. PopulateGrid discards
// positional selections before replacing that snapshot or switching tabs.
void EndRange(State& s){
    s.dragging=false;s.edgeTimer=false;
    KillTimer(s.grid,91);
    if(GetCapture()==s.grid)ReleaseCapture();
    s.dragBase.clear();
}
void PaintRange(State& s,const Application::GridSelection* prior=nullptr){
    RECT view{};GetClientRect(s.grid,&view);
    RECT header{};GetWindowRect(ListView_GetHeader(s.grid),&header);
    view.top=header.bottom-header.top;
    // Bound repaints by the affected visible row bands, not the dataset size.
    if(!prior || prior->parts().size()+s.cells.parts().size()>16)
        InvalidateRect(s.grid,&view,FALSE);
    else{
        int top=ListView_GetTopIndex(s.grid);
        int last=std::min(ListView_GetItemCount(s.grid),top+ListView_GetCountPerPage(s.grid)+1);
        auto dirty=[&](const auto& blocks){
            for(auto area:blocks.parts()){
                int first=std::max(area.top,top),end=std::min(area.bottom,last);
                RECT a{},b{};
                if(first<end&&ListView_GetItemRect(s.grid,first,&a,LVIR_BOUNDS)&&
                   ListView_GetItemRect(s.grid,end-1,&b,LVIR_BOUNDS)){
                    RECT left{},right{};
                    RECT band{0,a.top,view.right,b.bottom};
                    if(ListView_GetSubItemRect(s.grid,first,area.left+1,LVIR_BOUNDS,&left)&&
                       ListView_GetSubItemRect(s.grid,first,area.right,LVIR_BOUNDS,&right)){
                        band.left=left.left;band.right=right.right;
                    }
                    RECT clipped{};
                    if(IntersectRect(&clipped,&band,&view))InvalidateRect(s.grid,&clipped,FALSE);
                }
            }
        };
        dirty(*prior);dirty(s.cells);
    }
    if(!s.selectionQueued)s.selectionQueued=PostMessageW(s.window,WM_APP+73,0,0)!=FALSE;
}
bool ExtendRange(State& s,int r,int c){
    auto data=SelectedData(s);
    if(!data||data->rows.empty()||data->columns.empty())return false;
    r=std::clamp(r,0,int(data->rows.size()-1));
    c=std::clamp(c,0,int(data->columns.size()-1));
    auto rect=Application::GridRect::span(s.anchorRow,s.anchorCol,r,c);
    if(s.rowMode){rect.left=0;rect.right=int(data->columns.size());}
    if(s.columnMode){rect.top=0;rect.bottom=int(data->rows.size());}
    auto next=s.dragBase;
    if(!next.select(rect,s.toggle)){
        EndRange(s);Message(s,Tr(L"Too many selection blocks.",L"選取區塊過多。"));return false;
    }
    std::swap(s.cells,next);
    s.activeRow=r;s.cursorCol=c;
    PaintRange(s,&next);return true;
}
bool StartRange(State& s,int r,int c,bool rows,bool cols,bool extend,bool toggle){
    if(!FinishCell(s,true))return false;
    if(!extend||s.activeRow<0){s.anchorRow=r;s.anchorCol=c;}
    s.rowMode=rows;s.columnMode=cols;s.toggle=toggle;
    s.dragBase.clear();
    if(toggle)s.dragBase=s.cells;
    if(!ExtendRange(s,r,c))return false;
    if(ListView_GetSelectedCount(s.grid))ListView_SetItemState(s.grid,-1,0,LVIS_SELECTED);
    return true;
}
void DragRange(State& s,bool tick){
    RECT client{},head{};
    GetClientRect(s.grid,&client);GetWindowRect(ListView_GetHeader(s.grid),&head);
    const int top=head.bottom-head.top;
    if(client.bottom<=top||client.right<3)return;
    int x=s.pointer.x,y=s.pointer.y;
    int dy=y<top?-1:y>=client.bottom?1:0;
    int dx=s.rowMode?0:x<0?-1:x>=client.right?1:0;
    if(dy||dx){
        if(!tick){
            if(!s.edgeTimer)s.edgeTimer=SetTimer(s.grid,91,45,nullptr)!=0;
        }
        else{
            RECT row{};
            ListView_GetItemRect(s.grid,ListView_GetTopIndex(s.grid),&row,LVIR_BOUNDS);
            int speed=std::clamp(1+std::max(top-y,y-int(client.bottom))/8,1,200);
            ListView_Scroll(s.grid,dx*42,dy*speed*std::max(1L,row.bottom-row.top));
        }
    }else if(s.edgeTimer){KillTimer(s.grid,91);s.edgeTimer=false;}
    LVHITTESTINFO hit{};
    hit.pt={std::clamp(x,1,int(client.right)-2),std::clamp(y,top,int(client.bottom)-1)};
    int r=ListView_SubItemHitTest(s.grid,&hit);
    auto data=SelectedData(s);if(!data||data->rows.empty()||data->columns.empty())return;
    if(r<0)r=y<top?ListView_GetTopIndex(s.grid):
        std::min(int(data->rows.size()-1),ListView_GetTopIndex(s.grid)+ListView_GetCountPerPage(s.grid));
    int c=hit.iSubItem-1;
    if(c<0)c=x>=client.right-1?int(data->columns.size()-1):0;
    if(s.rowMode)c=0;
    if(s.activeRow!=r||s.cursorCol!=c)ExtendRange(s,r,c);
}
LRESULT CALLBACK RangeProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR ref){
    auto& s=*reinterpret_cast<State*>(ref);
    if(msg==WM_RBUTTONDOWN){SetFocus(h);return 0;}
    if(msg==WM_RBUTTONUP){
        POINT point{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ClientToScreen(h,&point);
        SendMessageW(s.window,WM_CONTEXTMENU,WPARAM(h),MAKELPARAM(point.x,point.y));return 0;
    }
    if(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
        LVHITTESTINFO hit{};hit.pt={GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        const int r=ListView_SubItemHitTest(h,&hit);
        if(r<0)return 0;
        SetFocus(h);
        int c=std::max(0,hit.iSubItem-1);
        if(!StartRange(s,r,c,!hit.iSubItem,false,w&MK_SHIFT,w&MK_CONTROL))return 0;
        if(msg==WM_LBUTTONDBLCLK)UpdateColumnInspector(s,c);
        if(msg==WM_LBUTTONDBLCLK){BeginCell(s,r,hit.iSubItem);return 0;}
        s.pointer=hit.pt;s.dragging=true;SetCapture(h);return 0;
    }
    if(s.dragging){
        if(msg==WM_MOUSEMOVE){s.pointer={GET_X_LPARAM(l),GET_Y_LPARAM(l)};DragRange(s,false);return 0;}
        if(msg==WM_TIMER&&w==91){DragRange(s,true);return 0;}
        if(msg==WM_LBUTTONUP||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||msg==WM_DESTROY){
            if(msg==WM_LBUTTONUP){
                POINT finalPoint{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
                if(finalPoint.x!=s.pointer.x || finalPoint.y!=s.pointer.y){
                    s.pointer=finalPoint;DragRange(s,false);
                }
            }
            EndRange(s);
            if(msg==WM_LBUTTONUP){
                if(s.inspected!=s.cursorCol)UpdateColumnInspector(s,s.cursorCol);
                return 0;
            }
        }
    }
    if(msg==WM_GETDLGCODE)return DefSubclassProc(h,msg,w,l)|DLGC_WANTARROWS;
    if(msg==WM_KEYDOWN){
        if(w==VK_ESCAPE){SendMessageW(s.window,WM_COMMAND,ClearRows,0);return 0;}
        if(w==VK_DELETE){SendMessageW(s.window,WM_COMMAND,ClearCells,0);return 0;}
        if(w==VK_SPACE||w==VK_HOME||w==VK_END||w==VK_PRIOR||w==VK_NEXT||(w>=VK_LEFT&&w<=VK_DOWN)){
            auto d=SelectedData(s);if(!d||d->rows.empty()||d->columns.empty())return 0;
            int r=std::max(0,s.activeRow),c=s.cursorCol;
            bool ctrl=GetKeyState(VK_CONTROL)<0,shift=GetKeyState(VK_SHIFT)<0;
            const int last=int(d->rows.size()-1),right=int(d->columns.size()-1);
            if(w==VK_HOME){c=0;if(ctrl)r=0;}
            if(w==VK_END){c=right;if(ctrl)r=last;}
            if(w==VK_LEFT)c=ctrl?0:c-1;
            if(w==VK_RIGHT)c=ctrl?right:c+1;
            if(w==VK_UP)r=ctrl?0:r-1;
            if(w==VK_DOWN)r=ctrl?last:r+1;
            if(w==VK_NEXT||w==VK_PRIOR)r+=(w==VK_NEXT?1:-1)*ListView_GetCountPerPage(h);
            r=std::clamp(r,0,last);c=std::clamp(c,0,right);
            if(!StartRange(s,r,c,w==VK_SPACE&&shift,w==VK_SPACE&&ctrl,shift&&w!=VK_SPACE,false))return 0;
            ListView_EnsureVisible(h,r,FALSE);
            RECT item{},view{};GetClientRect(h,&view);
            ListView_GetSubItemRect(h,r,c+1,LVIR_BOUNDS,&item);
            if(item.left<0||item.right>view.right)ListView_Scroll(h,item.left<0?item.left:item.right-view.right,0);
            if(s.inspected!=c)UpdateColumnInspector(s,c);
            return 0;
        }
    }
    return DefSubclassProc(h,msg,w,l);
}
