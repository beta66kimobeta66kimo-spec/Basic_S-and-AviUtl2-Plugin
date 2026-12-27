// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "Workflow/WorkspaceAppearance.h"

// Only workspace chrome uses these colours. The chart renderer never calls here.
namespace ShellSurfaces {
namespace UI=Workflow::WorkspaceUI;
inline COLORREF mix(COLORREF a,COLORREF b,int pct){
    auto channel=[pct](int x,int y){return (x*(100-pct)+y*pct+50)/100;};
    return RGB(channel(GetRValue(a),GetRValue(b)),channel(GetGValue(a),GetGValue(b)),channel(GetBValue(a),GetBValue(b)));
}
inline void wash(HDC dc,RECT r,int diameter,COLORREF from,COLORREF to){
    int width=r.right-r.left;
    if(width<=0||r.top>=r.bottom)return;
    const auto saved=SaveDC(dc);
    if(!saved)return;
    HRGN shape=CreateRoundRectRgn(r.left,r.top,r.right+1,r.bottom+1,diameter,diameter);
    if(shape){
        ExtSelectClipRgn(dc,shape,RGN_AND);
        DeleteObject(shape);
    }
    int steps=from==to?1:(std::min)(48,width);
    for(int i=0;i<steps;i++){
        RECT strip{r.left+i*width/steps,r.top,r.left+(i+1)*width/steps,r.bottom};
        SetDCBrushColor(dc,mix(from,to,100*i/steps));
        FillRect(dc,&strip,HBRUSH(GetStockObject(DC_BRUSH)));
    }
    RestoreDC(dc,saved);
}
struct Gradient { COLORREF start,end; };
struct GradientTokens {
    Gradient selection,progress,heading;
};
inline GradientTokens gradients(COLORREF surface){
    using namespace UI::Current;
    return {{mix(Selected,Accent,16),mix(Selected,surface,26)},
            {mix(Selected,Accent,65),Accent},
            {mix(surface,Selected,38),surface}};
}
inline void active(HDC dc,RECT r,int dpi,COLORREF exterior){
    using namespace UI::Current;
    SetDCBrushColor(dc,exterior);
    FillRect(dc,&r,HBRUSH(GetStockObject(DC_BRUSH)));
    auto g=gradients(exterior).selection;
    wash(dc,r,UI::Scale(15,dpi),g.start,g.end);
}
inline LRESULT slider(const NMCUSTOMDRAW& draw){
    using namespace UI::Current;
    if(draw.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;
    if(draw.dwDrawStage!=CDDS_ITEMPREPAINT)return CDRF_DODEFAULT;
    HWND bar=draw.hdr.hwndFrom;
    RECT thumb{};SendMessageW(bar,TBM_GETTHUMBRECT,0,LPARAM(&thumb));
    int center=(thumb.left+thumb.right)/2,mid=(thumb.top+thumb.bottom)/2;
    int unit=UI::Scale(2,GetDpiForWindow(bar));
    bool enabled=IsWindowEnabled(bar)!=FALSE;
    if(draw.dwItemSpec==TBCD_CHANNEL){
        RECT r{draw.rc.left,mid-unit,draw.rc.right,mid+unit};
        wash(draw.hdc,r,2*unit,ControlBorder,ControlBorder);
        if(enabled){auto g=gradients(Panel).progress;r.right=center;wash(draw.hdc,r,2*unit,g.start,g.end);}
        return CDRF_SKIPDEFAULT;
    }
    if(draw.dwItemSpec==TBCD_THUMB){
        int radius=UI::Scale((draw.uItemState&CDIS_SELECTED)?7:6,GetDpiForWindow(bar));
        RECT r{center-radius,mid-radius,center+radius,mid+radius};
        auto c=enabled?Accent:DisabledText;
        wash(draw.hdc,r,radius*2,c,c);
        return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}
}
