// Canvas bindings. Zero key denotes a pointer gesture, never a virtual key.
struct MapBinding
{
    int group,id,key,modifiers;
    const wchar_t *keys,*zh,*en;
};
constexpr MapBinding mapBindings[]{
    {0,IdSelect,'V',0,L"V",L"選取",L"Select"},
    {0,IdPanTool,'H',0,L"H",L"平移",L"Pan"},
    {0,IdTemporaryPan,VK_SPACE,0,L"Space + Drag",L"暫時平移",L"Temporary pan"},
    {0,IdWheel,0,0,L"Ctrl + Wheel",L"縮放",L"Zoom"},
    {0,IdFit,VK_HOME,0,L"Home",L"適應畫布",L"Fit content"},
    {0,IdEscape,VK_ESCAPE,0,L"Esc",L"取消",L"Cancel"},
    {1,IdChild,VK_TAB,0,L"Tab / Insert",L"新增子節點",L"Add child"},
    {1,IdSibling,VK_RETURN,0,L"Enter",L"新增同層節點",L"Add sibling"},
    {1,IdRename,VK_F2,0,L"F2",L"編輯名稱",L"Rename"},
    {1,IdCollapse,VK_SPACE,1,L"Ctrl+Space",L"收合或展開",L"Toggle branch"},
    {1,IdDelete,VK_DELETE,0,L"Delete",L"刪除選取",L"Delete selection"},
    {2,IdAll,'A',1,L"Ctrl+A",L"全選可見節點",L"Select visible"},
    {2,IdGroup,'G',1,L"Ctrl+G",L"群組",L"Group"},
    {2,IdUngroup,'G',3,L"Ctrl+Shift+G",L"取消群組",L"Ungroup"},
    {3,IdLink,'L',0,L"L",L"選取來源再點目標",L"Link to target"},
    {4,IdSearch,'F',1,L"Ctrl+F",L"搜尋節點",L"Find node"},
    {4,IdNavigateUp,VK_UP,0,L"↑",L"上方節點",L"Up"},
    {4,IdNavigateDown,VK_DOWN,0,L"↓",L"下方節點",L"Down"},
    {4,IdNavigateLeft,VK_LEFT,0,L"←",L"左側節點",L"Left"},
    {4,IdNavigateRight,VK_RIGHT,0,L"→",L"右側節點",L"Right"},
    {4,IdKeys,VK_F1,0,L"F1",L"快捷鍵總覽",L"Shortcuts"},
    {5,IdCopy,'C',1,L"Ctrl+C",L"複製",L"Copy"},
    {5,IdPaste,'V',1,L"Ctrl+V",L"貼上",L"Paste"},
    {5,IdDuplicate,'D',1,L"Ctrl+D",L"建立副本",L"Duplicate"},
    {5,IdUndo,'Z',1,L"Ctrl+Z",L"復原",L"Undo"},
    {5,IdRedo,'Y',1,L"Ctrl+Y",L"重做",L"Redo"}
};
const wchar_t* Shortcut(int command)
{
    for(const auto& b:mapBindings)if(b.id==command)return b.keys;
    return L"";
}
int CanvasCommand(WPARAM key)
{
    if(!key||(GetKeyState(VK_MENU)&0x8000))return 0;
    const int modifiers=((GetKeyState(VK_CONTROL)&0x8000)?1:0)|((GetKeyState(VK_SHIFT)&0x8000)?2:0);
    if(key==VK_INSERT)key=VK_TAB;
    for(const auto& b:mapBindings)if(key==static_cast<WPARAM>(b.key)&&b.modifiers==modifiers)return b.id;
    return 0;
}

INT_PTR CALLBACK ShortcutDialog(HWND dialog,UINT msg,WPARAM wp,LPARAM lp)
{
    namespace UI=Workflow::WorkspaceUI;
    const bool zh=GetUILanguage()==UILanguage::TraditionalChinese;
    const auto px=[&](int n){return MulDiv(n,GetDpiForWindow(dialog),96);};
    if(msg==WM_INITDIALOG)
    {
        SetWindowLongPtrW(dialog,DWLP_USER,lp);
        SetWindowTextW(dialog,zh?L"心智圖 · 快捷鍵總覽":L"Mind Map · Keyboard shortcuts");
        RECT frame{0,0,px(680),px(508)},parent{};
        AdjustWindowRectExForDpi(&frame,GetWindowLongW(dialog,GWL_STYLE),FALSE,
            GetWindowLongW(dialog,GWL_EXSTYLE),GetDpiForWindow(dialog));
        GetWindowRect(GetParent(dialog),&parent);
        const int w=frame.right-frame.left,h=frame.bottom-frame.top;
        MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(dialog,MONITOR_DEFAULTTONEAREST),&mi);
        const auto area=mi.rcWork;
        SetWindowPos(dialog,nullptr,(std::max)(area.left,(std::min)(area.right-w,(parent.left+parent.right-w)/2)),
            (std::max)(area.top,(std::min)(area.bottom-h,(parent.top+parent.bottom-h)/2)),w,h,SWP_NOZORDER);
        BOOL dark=UI::Current::theme==UI::ThemeMode::Dark;
        DwmSetWindowAttribute(dialog,20,&dark,sizeof(dark));
        return TRUE;
    }
    if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL))
    {EndDialog(dialog,IDCANCEL);return TRUE;}
    if(msg==WM_ERASEBKGND)return TRUE;
    if(msg!=WM_PAINT)return FALSE;
    PAINTSTRUCT paint{};HDC dc=BeginPaint(dialog,&paint);
    int saved=SaveDC(dc);
    SelectObject(dc,reinterpret_cast<HFONT>(GetWindowLongPtrW(dialog,DWLP_USER)));
    SetBkMode(dc,TRANSPARENT);
    SelectObject(dc,GetStockObject(DC_BRUSH));SelectObject(dc,GetStockObject(DC_PEN));
    SetDCBrushColor(dc,UI::Current::Panel);
    FillRect(dc,&paint.rcPaint,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    const wchar_t* titles[]{L"畫布操作",L"節點編輯",L"選取及群組",L"連線操作",L"搜尋與導覽",L"通用編輯"};
    const wchar_t* names[]{L"Canvas",L"Nodes",L"Selection and groups",L"Links",L"Search and navigation",L"Editing"};
    int y=8;
    for(int group=0;group<6;++group)
    {
        if(group==3)y=8;
        const int x=group<3?18:356;
        auto label=[&](const wchar_t* str,int a,int b,UINT align){
            RECT r{px(x+a),px(y),px(x+b),px(y+26)};
            DrawTextW(dc,str,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
        };
        SetTextColor(dc,UI::Current::Accent);label(zh?titles[group]:names[group],0,298,DT_LEFT);
        y+=30;
        for(const auto& b:mapBindings)if(b.group==group)
        {
            SetDCPenColor(dc,UI::Current::Border);SetDCBrushColor(dc,UI::Current::Input);
            RoundRect(dc,px(x),px(y+1),px(x+126),px(y+25),px(9),px(9));
            SetTextColor(dc,UI::Current::Text);
            label(b.keys,0,126,DT_CENTER);label(zh?b.zh:b.en,138,306,DT_LEFT);y+=28;
        }
        y+=5;
    }
    RestoreDC(dc,saved);EndPaint(dialog,&paint);return TRUE;
}
void ShowMapKeys(HWND owner,HFONT font)
{
    struct alignas(DWORD) Template {DLGTEMPLATE dlg; WORD menu,cls,title;} data{};
    data.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    const HWND focus=GetFocus();
    DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&data.dlg,owner,ShortcutDialog,reinterpret_cast<LPARAM>(font));
    if(IsWindow(focus)&&IsWindowVisible(focus))SetFocus(focus);
}
