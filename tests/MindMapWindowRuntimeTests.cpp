#define WIN32_LEAN_AND_MEAN
#include "Standalone/MindMapWindow.h"
#include "Application/EditorApplicationServices.h"
#include "UIStrings.h"
#include "Workflow/WorkspaceAppearance.h"

#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <thread>
#include <vector>
#include <windows.h>
#include <psapi.h>
#include <dwmapi.h>

// This runtime test intentionally executes the same assertions in optimized
// configurations; several expressions also perform the production setup.
#undef assert
#define assert(expression) do { if(!(expression)) { \
    std::cerr<<"Assertion failed: " #expression " at "<<__FILE__<<':'<<__LINE__<<'\n'; \
    std::abort(); } } while(false)

namespace
{
HWND LocalMapWindow(){
    HWND current=nullptr;
    while((current=FindWindowExW(nullptr,current,L"BasicS.MindMapWindow",nullptr))){
        DWORD pid=0;
        GetWindowThreadProcessId(current,&pid);
        if(pid==GetCurrentProcessId())return current;
    }
    return nullptr;
}
void PumpMessages()
{
    MSG message{};
    while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE))
    {TranslateMessage(&message);DispatchMessageW(&message);}
}
void Dispatch(Standalone::MindMapRuntimeTestCommand command)
{assert(Standalone::PostMindMapRuntimeTestCommand(command));PumpMessages();}
void SendControlKey(HWND window,WPARAM key)
{
    std::array<BYTE,256> keyboard{};assert(GetKeyboardState(keyboard.data()));
    auto previous=keyboard;keyboard[VK_CONTROL]=0x80;
    assert(SetKeyboardState(keyboard.data()));SendMessageW(window,WM_KEYDOWN,key,0);
    assert(SetKeyboardState(previous.data()));PumpMessages();
}
// Scope synthetic modifier state to the test UI thread, including Ctrl+click.
// No system input injection or changes to the user's keyboard.
void TestMouseDown(HWND window,WPARAM buttons,LPARAM point)
{
    std::array<BYTE,256> prior{};assert(GetKeyboardState(prior.data()));
    auto keys=prior;
    keys[VK_CONTROL]=(buttons&MK_CONTROL)?0x80:0;
    keys[VK_SHIFT]=(buttons&MK_SHIFT)?0x80:0;
    keys[VK_SPACE]=keys[VK_MENU]=0;
    assert(SetKeyboardState(keys.data()));
    SendMessageW(window,WM_LBUTTONDOWN,buttons,point);
    assert(SetKeyboardState(prior.data()));
}
void AwaitMapLayout(){
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(Standalone::IsMindMapRuntimeTestMotionActive()&&std::chrono::steady_clock::now()<deadline){
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        PumpMessages();
    }
    assert(!Standalone::IsMindMapRuntimeTestMotionActive());
}
void SelectNode(HWND window,const MindMap::Node& node,const MindMap::Viewport& viewport,
    WPARAM modifiers=0)
{
    // HitNode consumes the presented rectangle during animation, not the final world coordinates.
    (void)viewport;
    AwaitMapLayout();
    RECT shown{};
    assert(Standalone::GetMindMapRuntimeTestNodeRect(node.id.Value(),shown));
    const LPARAM point=MAKELPARAM((shown.left+shown.right)/2,(shown.top+shown.bottom)/2);
    TestMouseDown(window,MK_LBUTTON|modifiers,point);
    SendMessageW(window,WM_LBUTTONUP,0,point);
}
void ConfirmDelete(HWND owner,int response=IDYES)
{
    for(int attempt=0;attempt<100;++attempt)
    {
        struct Search{HWND owner,dialog{};} search{owner};
        EnumWindows([](HWND candidate,LPARAM parameter)
        {auto& search=*reinterpret_cast<Search*>(parameter);wchar_t name[32]{};
         GetClassNameW(candidate,name,static_cast<int>(std::size(name)));
         if(GetWindow(candidate,GW_OWNER)==search.owner&&_wcsicmp(name,L"#32770")==0)
         {search.dialog=candidate;return FALSE;}return TRUE;},reinterpret_cast<LPARAM>(&search));
        if(search.dialog){PostMessageW(search.dialog,WM_COMMAND,response,0);return;}
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
}

#include "MindMapInteractionBench.inl"
int main()
{
    if(GetEnvironmentVariableW(L"BASICS_MAP_BENCH",nullptr,0)>0){MeasureMap();return 0;}
    // Exercise shared paint-buffer ownership independently of visual acceptance.
    // Warm up process-wide GDI stock objects before comparing owned resources.
    HDC screen=GetDC(nullptr);
    {
        Workflow::WorkspaceUI::Native::PaintBuffer warm;
        RECT r{0,0,80,40};
        Workflow::WorkspaceUI::Native::DrawRoundedSurface(warm.Ensure(screen,80,40),r,96,RGB(1,2,3),RGB(4,5,6));
    }
    ReleaseDC(nullptr,screen);
    const DWORD bufferGdiBefore=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    screen=GetDC(nullptr);
    {
        Workflow::WorkspaceUI::Native::PaintBuffer buffer;
        HDC first=buffer.Ensure(screen,80,40);assert(first);
        auto bitmap=GetCurrentObject(first,OBJ_BITMAP);
        assert(buffer.Ensure(screen,80,40)==first);
        assert(GetCurrentObject(first,OBJ_BITMAP)==bitmap);
        RECT bounds{0,0,80,40};
        Workflow::WorkspaceUI::Native::DrawRoundedSurface(first,bounds,96,RGB(10,20,30),RGB(40,50,60),RGB(70,80,90));
        assert(GetPixel(first,0,0)==RGB(70,80,90));
        assert(GetPixel(first,40,20)==RGB(10,20,30));
        for(int i=0;i<40;++i)assert(buffer.Ensure(screen,80+i,40+i));
        buffer.Reset();buffer.Reset();
    }
    ReleaseDC(nullptr,screen);
    std::cout<<"PaintBuffer GDI before="<<bufferGdiBefore<<" after="<<GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)<<std::endl;
    assert(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==bufferGdiBefore);

    {
    // Shared chrome must preserve native editing, selection and check contracts.
    HWND fixture=CreateWindowExW(0,L"STATIC",L"Appearance contract fixture",WS_POPUP,0,0,400,200,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(fixture);
    HWND edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"\u7814\u7a76 1.25",WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL,0,0,200,32,fixture,nullptr,GetModuleHandleW(nullptr),nullptr);
    HWND combo=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_TABSTOP|CBS_DROPDOWNLIST|CBS_HASSTRINGS,0,40,200,160,fixture,nullptr,GetModuleHandleW(nullptr),nullptr);
    HWND check=CreateWindowExW(0,L"BUTTON",L"Enabled",WS_CHILD|BS_AUTOCHECKBOX,0,80,160,32,fixture,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(edit&&combo&&check);
    Workflow::WorkspaceUI::Native::ApplyControl(edit);
    Workflow::WorkspaceUI::Native::ApplyControl(combo);
    Workflow::WorkspaceUI::Native::ApplyControl(check);
    SendMessageW(edit,EM_SETSEL,3,7);SendMessageW(edit,EM_REPLACESEL,TRUE,reinterpret_cast<LPARAM>(L"2.50"));
    wchar_t value[64]{};GetWindowTextW(edit,value,64);assert(std::wstring_view(value)==L"\u7814\u7a76 2.50");
    SendMessageW(edit,EM_UNDO,0,0);GetWindowTextW(edit,value,64);assert(std::wstring_view(value)==L"\u7814\u7a76 1.25");
    RECT editClient{};GetClientRect(edit,&editClient);assert(editClient.right>0&&editClient.bottom>=14);
    SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"\u4e2d\u6587"));
    SendMessageW(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"English"));
    SendMessageW(combo,CB_SETCURSEL,1,0);assert(SendMessageW(combo,CB_GETCURSEL,0,0)==1);
    GetWindowTextW(combo,value,64);assert(std::wstring_view(value)==L"English");
    SendMessageW(check,BM_SETCHECK,BST_CHECKED,0);assert(SendMessageW(check,BM_GETCHECK,0,0)==BST_CHECKED);
    assert(DestroyWindow(fixture));
    }
    {
    Application::EditorStateSession editor;
    Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"mindmap.window.test"}};
    Application::LiveDocumentController live{editor,workflow};

    MindMap::Document map;
    const auto root=map.CreateRoot(L"Runtime root",{80.0,80.0});assert(root);
    assert(map.SetContentType(*root,MindMap::ContentType::Table));
    const auto container=map.CreateRoot(L"Runtime container",{420.0,80.0});assert(container);
    assert(map.SetContentType(*container,MindMap::ContentType::Container));
    assert(live.BeginTransaction("Mind Map runtime fixture").Succeeded());
    assert(live.PrepareTransaction([&](auto& snapshot,std::wstring&)
        {snapshot.mindMap=map;return true;}).Succeeded());
    assert(live.CommitTransaction().Succeeded());

    SetUILanguage(UILanguage::English);
    Standalone::ShowMindMapWindow(nullptr,live);
    HWND window=LocalMapWindow();
    assert(window&&IsWindow(window));

    SetFocus(window);
    auto overview=[&](HWND focus){
        SetFocus(focus);
        MSG key{focus,WM_KEYDOWN,VK_F1};
        std::thread dismiss(ConfirmDelete,window,IDCANCEL);
        assert(Standalone::TranslateMindMapMessage(key));dismiss.join();
        assert(IsWindowEnabled(window)&&GetFocus()==focus);
    };
    overview(window);overview(GetDlgItem(window,83));
    SetFocus(window);
    // Real link creation must participate in the same history as node edits.
    SelectNode(window,map.nodes.at(*root),map.viewport);
    // CanvasCommand reads the thread key state, even for sent test messages.
    // A physical Ctrl/Alt/Shift must not turn this synthetic L into a chord.
    assert(Standalone::GetMindMapRuntimeTestSelectionCount()==1);
    std::array<BYTE,256> priorKeys{};assert(GetKeyboardState(priorKeys.data()));
    auto plain=priorKeys;
    plain[VK_CONTROL]=plain[VK_MENU]=plain[VK_SHIFT]=plain[VK_SPACE]=0;
    assert(SetKeyboardState(plain.data()));
    SendMessageW(window,WM_KEYDOWN,'L',0);
    assert(SetKeyboardState(priorKeys.data()));
    SelectNode(window,map.nodes.at(*container),map.viewport);
    assert(live.Capture().mindMap->referenceLinks.size()==1);
    // The connector midpoint below is calculated from committed coordinates.
    AwaitMapLayout();
    const auto a=map.nodes.at(*root),b=map.nodes.at(*container);
    const auto start=map.ConnectionAnchor(*root,{b.position.x+b.geometry.width/2,b.position.y+b.geometry.height/2});
    const auto end=map.ConnectionAnchor(*container,{a.position.x+a.geometry.width/2,a.position.y+a.geometry.height/2});
    auto center=MAKELPARAM(int((start.x+end.x)/2),int((start.y+end.y)/2)+Standalone::GetMindMapRuntimeTestToolbarHeight());
    TestMouseDown(window,MK_LBUTTON,center);
    SendMessageW(window,WM_LBUTTONUP,0,center);
    assert(Standalone::GetMindMapRuntimeTestConnectorSelectionCount()==1);
    std::thread removeLink(ConfirmDelete,window,IDYES);
    SendMessageW(window,WM_KEYDOWN,VK_DELETE,0);removeLink.join();
    assert(live.Capture().mindMap->referenceLinks.empty()&&live.Capture().mindMap->nodes==map.nodes);
    SendControlKey(window,'Z');assert(live.Capture().mindMap->referenceLinks.size()==1);
    SendControlKey(window,'Z');assert(live.Capture().mindMap->referenceLinks.empty());
    SendControlKey(window,'Y');assert(live.Capture().mindMap->referenceLinks.size()==1);
    SendControlKey(window,'Z');
    SendControlKey(window,'F');
    auto search=GetDlgItem(window,123);assert(search&&GetFocus()==search);
    SetWindowTextW(search,L"container");
    SendMessageW(search,WM_IME_STARTCOMPOSITION,0,0);
    SendMessageW(search,WM_KEYDOWN,VK_ESCAPE,0);
    assert(GetFocus()==search);
    SendMessageW(search,WM_IME_ENDCOMPOSITION,0,0);
    MSG typed{search,WM_KEYDOWN,'L'};
    assert(Standalone::TranslateMindMapMessage(typed));
    assert(live.Capture().mindMap->referenceLinks.empty());
    PumpMessages();
    SetWindowTextW(search,L"container");
    SendMessageW(search,WM_KEYDOWN,VK_RETURN,0);
    SendMessageW(search,WM_KEYDOWN,VK_ESCAPE,0);assert(GetFocus()==window);
    assert(Standalone::GetMindMapRuntimeTestSelectionCount()==1);
    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);
    assert(live.UpdateMindMapView(map));
    SendMessageW(window,WM_ACTIVATE,WA_ACTIVE,0);
    for(int id:{85,86,85,86})
    {
        SendMessageW(window,WM_COMMAND,id,0);
        assert(Standalone::AreMindMapRuntimeTestToolbarControlsContained());
    }

    SendMessageW(window,WM_KEYDOWN,'H',0);
    auto anchor=MAKELPARAM(270,250);
    TestMouseDown(window,MK_LBUTTON,anchor);
    SendMessageW(window,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(310,285));
    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);
    assert(GetCapture()!=window);
    SendMessageW(window,WM_KEYDOWN,'V',0);
    SendMessageW(window,WM_KEYDOWN,VK_HOME,0);
    SendMessageW(window,WM_KEYDOWN,VK_F2,0);
    assert(live.Capture().mindMap->nodes==map.nodes);
    DestroyWindow(window);PumpMessages();
    }
    Application::EditorStateSession editor;
    Application::WorkflowDocumentController workflow{Workflow::WorkflowId{"mindmap.window.test"}};
    Application::LiveDocumentController live{editor,workflow};

    MindMap::Document map;
    const auto root=map.CreateRoot(L"Runtime root",{80.0,80.0});assert(root);
    assert(map.SetContentType(*root,MindMap::ContentType::Table));
    const auto container=map.CreateRoot(L"Runtime container",{420.0,80.0});assert(container);
    assert(map.SetContentType(*container,MindMap::ContentType::Container));
    assert(live.BeginTransaction("Mind Map runtime fixture").Succeeded());
    assert(live.PrepareTransaction([&](auto& snapshot,std::wstring&)
        {snapshot.mindMap=map;return true;}).Succeeded());
    assert(live.CommitTransaction().Succeeded());

    SetUILanguage(UILanguage::English);
    Standalone::ShowMindMapWindow(nullptr,live);
    HWND window=LocalMapWindow();
    assert(window&&IsWindow(window));

    // Owner-drawn toolbar glyphs must not inherit a white brush or stale corners.
    // Render the production WM_DRAWITEM path against a deliberately hostile DC.
    {
        const auto previousTheme=Workflow::WorkspaceUI::Current::theme;
        HDC reference=GetDC(window);
        Workflow::WorkspaceUI::Native::PaintBuffer iconBuffer;
        HDC iconDc=iconBuffer.Ensure(reference,40,40);
        const auto oldBrush=SelectObject(iconDc,GetStockObject(WHITE_BRUSH));
        int verified=0;
        for(const auto theme:{Workflow::WorkspaceUI::ThemeMode::Dark,Workflow::WorkspaceUI::ThemeMode::Light}) {
            Workflow::WorkspaceUI::Current::SetTheme(theme);
            for(HWND button=GetWindow(window,GW_CHILD);button;button=GetWindow(button,GW_HWNDNEXT)) {
                wchar_t name[32]{};GetClassNameW(button,name,32);
                if(_wcsicmp(name,L"BUTTON")||GetDlgCtrlID(button)>=100||
                    (GetWindowLongPtrW(button,GWL_STYLE)&BS_TYPEMASK)!=BS_OWNERDRAW)continue;
                for(const UINT state:{0u,static_cast<UINT>(ODS_SELECTED),static_cast<UINT>(ODS_FOCUS),static_cast<UINT>(ODS_DISABLED)}) {
                    RECT bounds{0,0,40,40};SetDCBrushColor(iconDc,RGB(255,0,255));
                    FillRect(iconDc,&bounds,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                    DRAWITEMSTRUCT item{};item.CtlType=ODT_BUTTON;item.CtlID=GetDlgCtrlID(button);
                    item.itemAction=ODA_DRAWENTIRE;item.itemState=state;item.hwndItem=button;item.hDC=iconDc;item.rcItem=bounds;
                    assert(SendMessageW(window,WM_DRAWITEM,item.CtlID,reinterpret_cast<LPARAM>(&item)));
                    assert(GetPixel(iconDc,0,0)==Workflow::WorkspaceUI::Current::Header);
                    for(int y=0;y<40;++y)for(int x=0;x<40;++x) {
                        const auto color=GetPixel(iconDc,x,y);
                        assert(color!=RGB(255,255,255)&&color!=RGB(255,0,255));
                    }
                    assert(GetCurrentObject(iconDc,OBJ_BRUSH)==GetStockObject(WHITE_BRUSH));
                    ++verified;
                }
            }
        }
        assert(verified==static_cast<int>(Standalone::kMindMapToolbarDefinitionCount)*8);
        std::cout<<"Mind Map icon background checks="<<verified<<" (dark/light, normal/pressed/focus/disabled)"<<std::endl;
        SelectObject(iconDc,oldBrush);ReleaseDC(window,reference);
        Workflow::WorkspaceUI::Current::SetTheme(previousTheme);
    }

    // This is the original failing boundary: WM_CREATE and both live-language
    // refreshes enumerate every production toolbar definition and tooltip slot.
    Standalone::RelocalizeMindMapWindow();
    SetUILanguage(UILanguage::TraditionalChinese);
    Standalone::RelocalizeMindMapWindow();
    assert(!Standalone::HasMindMapRuntimeTestOpaqueChromeTextBackground());
    const std::array expectedTraditionalChinese{
        L"\u65b0\u589e\u6839\u7bc0\u9ede",L"\u65b0\u589e\u5b50\u7bc0\u9ede",L"\u91cd\u65b0\u547d\u540d",
        L"\u522a\u9664\u5206\u652f",L"\u6536\u5408",L"\u81ea\u52d5\u6392\u7248",L"\u7e2e\u653e\u81f3\u5168\u90e8\u5167\u5bb9",
        L"\u5e73\u79fb\u5de5\u5177",L"\u7e2e\u5c0f",L"\u91cd\u8a2d\u7e2e\u653e",L"\u653e\u5927",L"\u5c6c\u6027",
        L"\u8907\u88fd",L"\u8cbc\u4e0a",L"\u91cd\u8907",L"\u7fa4\u7d44",L"\u9ede\u72c0\u7db2\u683c"};
    for(std::size_t index=0;index<expectedTraditionalChinese.size();++index)
        assert(Standalone::GetMindMapRuntimeTestToolbarText(index)==
            expectedTraditionalChinese[index]);
    for(auto index=expectedTraditionalChinese.size();index<Standalone::kMindMapToolbarDefinitionCount;++index)
        assert(!Standalone::GetMindMapRuntimeTestToolbarText(index).empty());
    assert(Standalone::GetMindMapRuntimeTestToolbarText(20)==L"\u5feb\u6377\u9375\u7e3d\u89bd");
    wchar_t localizedTitle[64]{};GetWindowTextW(window,localizedTitle,
        static_cast<int>(std::size(localizedTitle)));
    assert(std::wstring_view(localizedTitle)==L"Basic_S - \u5fc3\u667a\u5716");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(0)==L"\u5168\u57df\u8a2d\u5b9a");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(2)==L"\u8def\u7531");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(4)==L"\u7dda\u578b");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(10)==L"\u7dda\u689d\u984f\u8272");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(17)==L"\u7bad\u982d");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(21)==L"\u91cd\u8a2d\u9078\u53d6\u9023\u63a5\u7dda\u8986\u5beb");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(22)==L"\u6e05\u9664\u5168\u90e8\u500b\u5225\u8986\u5beb");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(23)==L"\u986f\u793a\u9ede\u72c0\u7db2\u683c");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(25)==L"\u5168\u57df");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(26)==L"\u500b\u5225");
    const std::array expectedRouting{L"\u76f4\u7dda",L"\u8c9d\u6c0f\u66f2\u7dda",L"\u76f4\u89d2\u6298\u7dda"};
    for(int index=0;index<static_cast<int>(expectedRouting.size());++index)
        assert(Standalone::GetMindMapRuntimeTestInspectorComboText(3,index)==expectedRouting[index]);
    const std::array expectedLayout{L"\u5411\u53f3",L"\u5411\u5de6",L"\u5411\u4e0b",L"\u5411\u4e0a",L"\u96d9\u5074",L"\u653e\u5c04",L"\u81ea\u7531"};
    for(int index=0;index<static_cast<int>(expectedLayout.size());++index)
        assert(Standalone::GetMindMapRuntimeTestInspectorComboText(24,index)==expectedLayout[index]);
    auto localizedState=*live.Capture().mindMap;
    SelectNode(window,localizedState.nodes.at(*root),localizedState.viewport);
    assert(Standalone::GetMindMapRuntimeTestInspectorText(0)==L"\u7bc0\u9ede\u5c6c\u6027");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(2)==L"\u5167\u5bb9\u985e\u578b");
    assert(Standalone::GetMindMapRuntimeTestInspectorText(4)==L"\u5f62\u72c0");
    assert(Standalone::GetMindMapRuntimeTestInspectorComboText(3,1)==L"\u8868\u683c");
    assert(Standalone::GetMindMapRuntimeTestInspectorComboText(5,3)==L"\u6a62\u5713");
    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);
    SetUILanguage(UILanguage::English);
    Standalone::RelocalizeMindMapWindow();
    assert(!Standalone::HasMindMapRuntimeTestOpaqueChromeTextBackground());

    PumpMessages();
    // Exercise the real owner-drawn child BUTTON -> parent WM_COMMAND route.
    // One physical click must produce exactly one canonical mutation and one
    // history entry; presentation motion must never repeat that mutation.
    assert(Standalone::SetMindMapRuntimeTestMotionPreference(0));
    assert(live.Capture().mindMap->nodes.size()==2);
    assert(Standalone::ClickMindMapRuntimeTestToolbar(
        Standalone::MindMapRuntimeTestCommand::AddRoot));
    assert(live.Capture().mindMap->nodes.size()==3);
    assert(Standalone::IsMindMapRuntimeTestMotionActive());
    for(int index=0;index<40;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(live.Capture().mindMap->nodes.size()==3);
    assert(!Standalone::IsMindMapRuntimeTestMotionActive());
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Redo);
    assert(live.Capture().mindMap->nodes.size()==3);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);

    constexpr int kRepeatedClicks=3;
    for(int index=0;index<kRepeatedClicks;++index)
        assert(Standalone::ClickMindMapRuntimeTestToolbar(
            Standalone::MindMapRuntimeTestCommand::AddRoot));
    assert(live.Capture().mindMap->nodes.size()==2+kRepeatedClicks);
    for(int index=0;index<kRepeatedClicks;++index)
        Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);

    auto commandState=*live.Capture().mindMap;
    SelectNode(window,commandState.nodes.at(*root),commandState.viewport);
    assert(Standalone::ClickMindMapRuntimeTestToolbar(
        Standalone::MindMapRuntimeTestCommand::AddChild));
    assert(live.Capture().mindMap->nodes.size()==3);
    assert(live.Capture().mindMap->Children(*root).size()==1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);

    // The keyboard path is independent of child-button notification routing
    // and must likewise create exactly one child for one key activation.
    commandState=*live.Capture().mindMap;
    SelectNode(window,commandState.nodes.at(*root),commandState.viewport);
    SendMessageW(window,WM_KEYDOWN,VK_INSERT,0);
    assert(live.Capture().mindMap->nodes.size()==3);
    assert(live.Capture().mindMap->Children(*root).size()==1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);

    for(int index=0;index<40;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(!Standalone::IsMindMapRuntimeTestMotionActive());
    assert(Standalone::SetMindMapRuntimeTestMotionPreference(2));
    assert(Standalone::ClickMindMapRuntimeTestToolbar(
        Standalone::MindMapRuntimeTestCommand::AddRoot));
    assert(live.Capture().mindMap->nodes.size()==3);
    assert(!Standalone::IsMindMapRuntimeTestMotionActive());
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);
    assert(Standalone::SetMindMapRuntimeTestMotionPreference(0));

    Standalone::ResetMindMapRuntimeTestRenderingDiagnostics();
    assert(Standalone::ClickMindMapRuntimeTestToolbar(
        Standalone::MindMapRuntimeTestCommand::Properties));
    assert(Standalone::IsMindMapRuntimeTestMotionActive());
    assert(Standalone::GetMindMapRuntimeTestInspectorReveal()<1.0);
    for(int index=0;index<30;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(Standalone::AreMindMapRuntimeTestInspectorControlsContained());
    assert(Standalone::AreMindMapRuntimeTestPageControlsContained());
    assert(Standalone::ToggleMindMapRuntimeTestInspectorSection(0));
    // Sample the production elapsed-time motion at a deterministic point.
    // Depending on scheduler/antivirus latency, polling a real timer can skip
    // the complete 260 ms interval and incorrectly report that retargeting
    // has no intermediate state.
    assert(Standalone::SampleMindMapRuntimeTestSectionMotion(0,65.0));
    const double partialSection=Standalone::GetMindMapRuntimeTestSectionReveal(0);
    assert(partialSection>0.0&&partialSection<1.0);
    // Retargeting starts from the currently presented height; it must not jump.
    assert(Standalone::ToggleMindMapRuntimeTestInspectorSection(0));
    const double retargetedSection=Standalone::GetMindMapRuntimeTestSectionReveal(0);
    assert(retargetedSection>0.0&&retargetedSection<1.0);
    for(int index=0;index<30;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(Standalone::GetMindMapRuntimeTestSectionReveal(0)==1.0);
    const auto rendering=Standalone::GetMindMapRuntimeTestRenderingDiagnostics();
    std::cout<<"Mind Map rendering: timers="<<rendering.timerCallbacks
        <<" paints="<<rendering.paintCalls<<" layouts="<<rendering.layoutCalls
        <<" childPositions="<<rendering.childPositionCalls
        <<" childVisibility="<<rendering.childVisibilityCalls
        <<" erases="<<rendering.eraseCalls
        <<" timer(avg/p95/max)="<<rendering.averageTimerIntervalMs<<'/'
        <<rendering.p95TimerIntervalMs<<'/'<<rendering.maximumTimerIntervalMs
        <<" paint(avg/p95/max)="<<rendering.averagePaintIntervalMs<<'/'
        <<rendering.p95PaintIntervalMs<<'/'<<rendering.maximumPaintIntervalMs
        <<" duration(avg/p95/max)="<<rendering.averagePaintDurationMs<<'/'
        <<rendering.p95PaintDurationMs<<'/'<<rendering.maximumPaintDurationMs<<'\n';
    assert(rendering.timerCallbacks>0&&rendering.paintCalls>0);
    assert(rendering.paintCalls<=rendering.timerCallbacks+5);
    assert(rendering.layoutCalls<=rendering.timerCallbacks+4);
    assert(rendering.childVisibilityCalls<100);
    assert(rendering.eraseCalls<100);
    RECT windowRect{};GetWindowRect(window,&windowRect);
    SetWindowPos(window,nullptr,0,0,windowRect.right-windowRect.left+96,
        windowRect.bottom-windowRect.top+64,
        SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);PumpMessages();
    assert(Standalone::AreMindMapRuntimeTestInspectorControlsContained());
    assert(Standalone::AreMindMapRuntimeTestPageControlsContained());
    SetWindowPos(window,nullptr,0,0,windowRect.right-windowRect.left,
        windowRect.bottom-windowRect.top,
        SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);PumpMessages();
    assert(Standalone::AreMindMapRuntimeTestInspectorControlsContained());
    assert(Standalone::AreMindMapRuntimeTestPageControlsContained());
    const int dpi=static_cast<int>(GetDpiForWindow(window));
    SetWindowPos(window,nullptr,0,0,MulDiv(720,dpi,96),MulDiv(480,dpi,96),
        SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);PumpMessages();
    assert(Standalone::IsMindMapRuntimeTestToolbarOverflowVisible());
    assert(Standalone::GetMindMapRuntimeTestHiddenToolbarCount()>0);
    assert(Standalone::AreMindMapRuntimeTestToolbarControlsContained());
    assert(Standalone::AreMindMapRuntimeTestPageControlsContained());
    SetWindowPos(window,nullptr,0,0,windowRect.right-windowRect.left,
        windowRect.bottom-windowRect.top,
        SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);PumpMessages();
    assert(Standalone::GetMindMapRuntimeTestInspectorMode()==0);
    assert(Standalone::SetMindMapRuntimeTestInspectorRouting(
        static_cast<int>(MindMap::ConnectionRouting::Straight)));
    assert(Standalone::ApplyMindMapRuntimeTestInspector());
    assert(live.Capture().mindMap->parentConnector.routing==MindMap::ConnectionRouting::Straight);
    const bool gridBefore=Standalone::GetMindMapRuntimeTestGridVisible();
    assert(Standalone::SetMindMapRuntimeTestGridVisible(!gridBefore));
    assert(Standalone::GetMindMapRuntimeTestGridVisible()!=gridBefore);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);

    // Repeated paints reuse the production back buffer instead of allocating
    // one full-window bitmap/DC for every frame.
    const DWORD gdiBefore=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int index=0;index<64;++index)
        RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    const DWORD gdiAfter=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    assert(gdiAfter<=gdiBefore+4);

    // Modifier selection and group dragging exercise the production gesture
    // transaction and ensure one relative delta is applied to each node.
    auto selectionState=*live.Capture().mindMap;
    Standalone::ResetMindMapRuntimeTestRenderingDiagnostics();
    SelectNode(window,selectionState.nodes.at(*root),selectionState.viewport);
    assert(Standalone::GetMindMapRuntimeTestSelectionCount()==1);
    assert(Standalone::HasMindMapRuntimeTestSelectedObjectGlow());
    assert(Standalone::IsMindMapRuntimeTestMotionActive());
    for(int index=0;index<24;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(Standalone::GetMindMapRuntimeTestScopeIndicator()==1.0);
    const auto selectionRendering=
        Standalone::GetMindMapRuntimeTestRenderingDiagnostics();
    std::cout<<"Mind Map selection rendering: timers="<<selectionRendering.timerCallbacks
        <<" paints="<<selectionRendering.paintCalls
        <<" layouts="<<selectionRendering.layoutCalls<<'\n';
    // Selection feedback changes presentation only; its timer frames must not
    // repeatedly reposition the entire native Inspector hierarchy.
    assert(selectionRendering.timerCallbacks>0);
    assert(selectionRendering.layoutCalls<=2);
    assert(Standalone::SetMindMapRuntimeTestInspectorGlobalScope(true));
    assert(Standalone::GetMindMapRuntimeTestInspectorMode()==0);
    assert(Standalone::SetMindMapRuntimeTestInspectorGlobalScope(false));
    assert(Standalone::GetMindMapRuntimeTestInspectorMode()==1);
    assert(Standalone::SetMindMapRuntimeTestInspectorNodeWidth(240.0));
    assert(live.Capture().mindMap->nodes.at(*root).geometry.width==240.0);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.at(*root).geometry.width==
        selectionState.nodes.at(*root).geometry.width);
    for(int index=0;index<40;++index)
    {std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    assert(!Standalone::IsMindMapRuntimeTestMotionActive());
    Standalone::ResetMindMapRuntimeTestRenderingDiagnostics();
    std::this_thread::sleep_for(std::chrono::milliseconds(120));PumpMessages();
    const auto idleRendering=Standalone::GetMindMapRuntimeTestRenderingDiagnostics();
    assert(idleRendering.timerCallbacks==0&&idleRendering.layoutCalls==0);
    assert(idleRendering.paintCalls<=1);
    RECT selectionContainerRect{};
    assert(Standalone::GetMindMapRuntimeTestNodeRect(container->Value(),selectionContainerRect));
    const LPARAM containerPoint=MAKELPARAM(
        (selectionContainerRect.left+selectionContainerRect.right)/2,
        (selectionContainerRect.top+selectionContainerRect.bottom)/2);
    std::cout<<"before Ctrl selection="<<Standalone::GetMindMapRuntimeTestSelectionCount()
        <<" target="<<short(LOWORD(containerPoint))<<","<<short(HIWORD(containerPoint))<<std::endl;
    TestMouseDown(window,MK_LBUTTON|MK_CONTROL,containerPoint);
    SendMessageW(window,WM_LBUTTONUP,MK_CONTROL,containerPoint);
    assert(Standalone::GetMindMapRuntimeTestSelectionCount()==2);
    assert(Standalone::SetMindMapRuntimeTestInspectorNodeWidth(240.0));
    assert(live.Capture().mindMap->nodes.at(*root).geometry.width==240.0);
    assert(live.Capture().mindMap->nodes.at(*container).geometry.width==240.0);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    AwaitMapLayout();
    RECT rootRect{},containerRect{};
    assert(Standalone::GetMindMapRuntimeTestNodeRect(root->Value(),rootRect));
    assert(Standalone::GetMindMapRuntimeTestNodeRect(container->Value(),containerRect));
    const POINT start{(rootRect.left+rootRect.right)/2,(rootRect.top+rootRect.bottom)/2};
    const POINT finish{start.x+24,start.y+18};
    TestMouseDown(window,MK_LBUTTON,MAKELPARAM(start.x,start.y));
    SendMessageW(window,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(finish.x,finish.y));
    SendMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(finish.x,finish.y));
    auto moved=*live.Capture().mindMap;
    std::cout<<"drag zoom="<<moved.viewport.Zoom()<<" start="<<start.x<<","<<start.y<<" offset="<<moved.nodes.at(*root).position.x-selectionState.nodes.at(*root).position.x<<" selection="<<Standalone::GetMindMapRuntimeTestSelectionCount()<<std::endl;
    assert(moved.nodes.at(*root).position.x==selectionState.nodes.at(*root).position.x+24);
    assert(moved.nodes.at(*container).position.y==selectionState.nodes.at(*container).position.y+18);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.at(*root).position==selectionState.nodes.at(*root).position);
    Dispatch(Standalone::MindMapRuntimeTestCommand::AlignLeft);
    assert(live.Capture().mindMap->nodes.at(*root).position.x==
        live.Capture().mindMap->nodes.at(*container).position.x);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    Dispatch(Standalone::MindMapRuntimeTestCommand::ShapeEllipse);
    assert(live.Capture().mindMap->nodes.at(*root).shape==MindMap::NodeShape::Ellipse);
    assert(live.Capture().mindMap->nodes.at(*container).shape==MindMap::NodeShape::Ellipse);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);

    // Menu commands use WM_COMMAND with lParam == 0. These observable document
    // assertions cover the same deferred dispatch used after TrackPopupMenu.
    Dispatch(Standalone::MindMapRuntimeTestCommand::AddRoot);
    assert(live.Capture().mindMap->nodes.size()==3);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==2);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Redo);
    assert(live.Capture().mindMap->nodes.size()==3);

    auto current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::AddChild);
    current=*live.Capture().mindMap;const auto children=current.Children(*root);assert(children.size()==1);
    SelectNode(window,current.nodes.at(children.front()),current.viewport);
    assert(Standalone::GetMindMapRuntimeTestHighlightedParentEdgeCount()==1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::RouteStraight);
    // HitConnector uses animated presentation geometry. This test computes the
    // midpoint from committed geometry, so first wait for the two to agree.
    AwaitMapLayout();
    current=*live.Capture().mindMap;
    const auto& parentNode=current.nodes.at(*root);const auto& childNode=current.nodes.at(children.front());
    const MindMap::Point parentCenter{parentNode.position.x+parentNode.geometry.width/2,
        parentNode.position.y+parentNode.geometry.height/2};
    const MindMap::Point childCenter{childNode.position.x+childNode.geometry.width/2,
        childNode.position.y+childNode.geometry.height/2};
    const auto a=current.viewport.WorldToScreen(current.ConnectionAnchor(*root,childCenter));
    const auto b=current.viewport.WorldToScreen(current.ConnectionAnchor(children.front(),parentCenter));
    const POINT edgePoint{static_cast<LONG>((a.x+b.x)/2),
        static_cast<LONG>((a.y+b.y)/2)+Standalone::GetMindMapRuntimeTestToolbarHeight()};
    TestMouseDown(window,MK_LBUTTON,MAKELPARAM(edgePoint.x,edgePoint.y));
    SendMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(edgePoint.x,edgePoint.y));
    assert(Standalone::GetMindMapRuntimeTestConnectorSelectionCount()==1);
    assert(Standalone::GetMindMapRuntimeTestInspectorMode()==2);
    assert(Standalone::SetMindMapRuntimeTestInspectorRouting(
        static_cast<int>(MindMap::ConnectionRouting::Bezier)));
    assert(Standalone::ApplyMindMapRuntimeTestInspector());
    assert(live.Capture().mindMap->parentConnector.routing==MindMap::ConnectionRouting::Straight);
    assert(live.Capture().mindMap->EffectiveParentConnector(children.front()).routing==
        MindMap::ConnectionRouting::Bezier);
    Dispatch(Standalone::MindMapRuntimeTestCommand::RouteOrthogonal);
    assert(live.Capture().mindMap->parentConnector.routing==MindMap::ConnectionRouting::Straight);
    assert(live.Capture().mindMap->EffectiveParentConnector(children.front()).routing==
        MindMap::ConnectionRouting::Orthogonal);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->EffectiveParentConnector(children.front()).routing==
        MindMap::ConnectionRouting::Bezier);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->EffectiveParentConnector(children.front()).routing==
        MindMap::ConnectionRouting::Straight);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Properties);
    current=*live.Capture().mindMap;
    SelectNode(window,current.nodes.at(children.front()),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::AddSibling);
    assert(live.Capture().mindMap->Children(*root).size()==2);

    current=*live.Capture().mindMap;const auto pairChildren=current.Children(*root);
    const auto connectorPoint=[&](const MindMap::NodeId& child)
    {
        const auto& source=current.nodes.at(*root);const auto& target=current.nodes.at(child);
        const MindMap::Point sourceCenter{source.position.x+source.geometry.width/2,source.position.y+source.geometry.height/2};
        const MindMap::Point targetCenter{target.position.x+target.geometry.width/2,target.position.y+target.geometry.height/2};
        const auto style=current.EffectiveParentConnector(child);
        const auto pa=current.viewport.WorldToScreen(current.ConnectionAnchor(*root,targetCenter,style.sourceAnchor));
        const auto pb=current.viewport.WorldToScreen(current.ConnectionAnchor(child,sourceCenter,style.targetAnchor));
        return POINT{static_cast<LONG>((pa.x+pb.x)/2),static_cast<LONG>((pa.y+pb.y)/2)+Standalone::GetMindMapRuntimeTestToolbarHeight()};
    };
    AwaitMapLayout();
    auto firstEdge=connectorPoint(pairChildren[0]);
    TestMouseDown(window,MK_LBUTTON,MAKELPARAM(firstEdge.x,firstEdge.y));
    SendMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(firstEdge.x,firstEdge.y));
    assert(Standalone::GetMindMapRuntimeTestConnectorSelectionCount()==1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::RouteOrthogonal);
    AwaitMapLayout();
    assert(Standalone::GetMindMapRuntimeTestConnectorSelectionCount()==1);
    current=*live.Capture().mindMap;auto secondEdge=connectorPoint(pairChildren[1]);
    TestMouseDown(window,MK_LBUTTON|MK_CONTROL,MAKELPARAM(secondEdge.x,secondEdge.y));
    SendMessageW(window,WM_LBUTTONUP,MK_CONTROL,MAKELPARAM(secondEdge.x,secondEdge.y));
    assert(Standalone::GetMindMapRuntimeTestConnectorSelectionCount()==2);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Properties);
    assert(Standalone::GetMindMapRuntimeTestInspectorRouting()==-1);
    assert(Standalone::SetMindMapRuntimeTestInspectorRouting(static_cast<int>(MindMap::ConnectionRouting::Bezier)));
    assert(Standalone::ApplyMindMapRuntimeTestInspector());
    assert(live.Capture().mindMap->EffectiveParentConnector(pairChildren[0]).routing==MindMap::ConnectionRouting::Bezier);
    assert(live.Capture().mindMap->EffectiveParentConnector(pairChildren[1]).routing==MindMap::ConnectionRouting::Bezier);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->EffectiveParentConnector(pairChildren[0]).routing==MindMap::ConnectionRouting::Orthogonal);
    assert(live.Capture().mindMap->EffectiveParentConnector(pairChildren[1]).routing==MindMap::ConnectionRouting::Straight);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Properties);

    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);
    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::ChildRight);
    assert(live.Capture().mindMap->Children(*root).size()==3);
    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::ShapeEllipse);
    assert(live.Capture().mindMap->nodes.at(*root).shape==MindMap::NodeShape::Ellipse);
    Dispatch(Standalone::MindMapRuntimeTestCommand::LayoutRadial);
    assert(live.Capture().mindMap->layoutMode==MindMap::LayoutMode::Radial);


    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    const auto rows=current.nodes.at(*root).table.cells.size();
    Dispatch(Standalone::MindMapRuntimeTestCommand::TableAddRow);
    assert(live.Capture().mindMap->nodes.at(*root).table.cells.size()==rows+1);

    // A table cell EDIT is a temporary overlay. Beginning a node gesture
    // commits/closes it before movement, so it cannot remain orphaned at the
    // old screen position while the canvas-rendered table moves.
    RECT tableRect{};assert(Standalone::GetMindMapRuntimeTestNodeRect(root->Value(),tableRect));
    // The ellipse now inscribes its entire table. Probe inside the grid, below its title.
    const POINT cellPoint{tableRect.left+(tableRect.right-tableRect.left)/3,
        tableRect.top+3*(tableRect.bottom-tableRect.top)/5};
    SendMessageW(window,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(cellPoint.x,cellPoint.y));
    assert(Standalone::GetMindMapRuntimeTestContextEditor());
    const POINT tableDragStart{(tableRect.left+tableRect.right)/2,tableRect.top+10};
    const POINT tableDragEnd{tableDragStart.x+12,tableDragStart.y+9};
    TestMouseDown(window,MK_LBUTTON,
        MAKELPARAM(tableDragStart.x,tableDragStart.y));
    SendMessageW(window,WM_MOUSEMOVE,MK_LBUTTON,
        MAKELPARAM(tableDragEnd.x,tableDragEnd.y));
    SendMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(tableDragEnd.x,tableDragEnd.y));
    assert(!Standalone::GetMindMapRuntimeTestContextEditor());
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);

    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*container),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::SetActiveContainer);
    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    Dispatch(Standalone::MindMapRuntimeTestCommand::AddToContainer);
    assert((live.Capture().mindMap->nodes.at(*container).members==
        std::vector<MindMap::NodeId>{*root}));
    Dispatch(Standalone::MindMapRuntimeTestCommand::RemoveFromContainer);
    assert(live.Capture().mindMap->nodes.at(*container).members.empty());

    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    SendControlKey(window,VK_SPACE);
    assert(live.Capture().mindMap->nodes.at(*root).collapsed);
    SendControlKey(window,VK_SPACE);
    assert(!live.Capture().mindMap->nodes.at(*root).collapsed);

    Dispatch(Standalone::MindMapRuntimeTestCommand::Rename);
    HWND edit=Standalone::GetMindMapRuntimeTestContextEditor();assert(edit);SetWindowTextW(edit,L"\u7814\u7a76\u4e3b\u984c - Unicode");
    SendMessageW(edit,WM_KEYDOWN,VK_RETURN,0);PumpMessages();
    assert(live.Capture().mindMap->nodes.at(*root).title==L"\u7814\u7a76\u4e3b\u984c - Unicode");

    SendMessageW(window,WM_KEYDOWN,VK_ESCAPE,0);
    current=*live.Capture().mindMap;SelectNode(window,current.nodes.at(*root),current.viewport);
    const auto copyCount=current.nodes.size();
    Dispatch(Standalone::MindMapRuntimeTestCommand::Copy);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Paste);
    assert(live.Capture().mindMap->nodes.size()==copyCount+1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.size()==copyCount);
    Dispatch(Standalone::MindMapRuntimeTestCommand::ToggleGrid);
    assert(live.Capture().mindMap->showGrid);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(!live.Capture().mindMap->showGrid);

    current=*live.Capture().mindMap;const auto doomed=current.Children(*root).front();
    SelectNode(window,current.nodes.at(doomed),current.viewport);
    std::thread confirmer(ConfirmDelete,window,IDYES);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Delete);confirmer.join();
    assert(!live.Capture().mindMap->nodes.contains(doomed));
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(live.Capture().mindMap->nodes.contains(doomed));
    Dispatch(Standalone::MindMapRuntimeTestCommand::Redo);
    assert(!live.Capture().mindMap->nodes.contains(doomed));

    // Camera commands persist through the view-state path without creating a
    // document Undo checkpoint.
    const auto historyBeforeCamera=editor.HistoryState();
    const auto zoomBefore=live.Capture().mindMap->viewport.Zoom();
    Dispatch(Standalone::MindMapRuntimeTestCommand::ZoomIn);
    assert(live.Capture().mindMap->viewport.Zoom()>zoomBefore);
    assert(editor.HistoryState()==historyBeforeCamera);
    Dispatch(Standalone::MindMapRuntimeTestCommand::ResetZoom);
    assert(std::abs(live.Capture().mindMap->viewport.Zoom()-1.0)<1.0e-9);

    const auto pageCount=Standalone::GetMindMapRuntimeTestPageCount();
    Dispatch(Standalone::MindMapRuntimeTestCommand::PageAdd);
    assert(Standalone::GetMindMapRuntimeTestPageCount()==pageCount+1);
    assert(live.Capture().mindMap->Pages().size()==pageCount+1);
    // Path highlighting is derived from the active page's selection and must
    // never leak through the page transition snapshot.
    assert(Standalone::GetMindMapRuntimeTestHighlightedParentEdgeCount()==0);
    Dispatch(Standalone::MindMapRuntimeTestCommand::PageDuplicate);
    assert(Standalone::GetMindMapRuntimeTestPageCount()==pageCount+2);
    assert(Standalone::IsMindMapRuntimeTestActivePageTabVisible());
    constexpr int kOverflowPages=5;
    for(int index=0;index<kOverflowPages;++index)
    {
        Dispatch(Standalone::MindMapRuntimeTestCommand::PageAdd);
        assert(Standalone::IsMindMapRuntimeTestActivePageTabVisible());
    }
    for(int index=0;index<kOverflowPages;++index)
        Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(Standalone::GetMindMapRuntimeTestPageCount()==pageCount+2);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(Standalone::GetMindMapRuntimeTestPageCount()==pageCount+1);
    Dispatch(Standalone::MindMapRuntimeTestCommand::Undo);
    assert(Standalone::GetMindMapRuntimeTestPageCount()==pageCount);

    {
    // Shared chrome changes must not mutate the document or accumulate GDI
    // objects. This is a native lifecycle test, not visual/DPI acceptance.
    const auto revision=live.Capture().mindMap->Pages().size();
    using namespace Workflow::WorkspaceUI;
    Current::SetTheme(ThemeMode::Dark);Current::SetDensity(Density::Comfortable);
    Native::RefreshThreadWindows();PumpMessages();
    PROCESS_MEMORY_COUNTERS memoryBefore{};memoryBefore.cb=sizeof(memoryBefore);
    K32GetProcessMemoryInfo(GetCurrentProcess(),&memoryBefore,sizeof(memoryBefore));
    const DWORD gdiBefore=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int cycle=0;cycle<24;++cycle) {
        Current::SetTheme(cycle%2?ThemeMode::Dark:ThemeMode::Light);
        Current::SetDensity(cycle%2?Density::Comfortable:Density::Compact);
        Native::RefreshThreadWindows();PumpMessages();
        assert(live.Capture().mindMap->Pages().size()==revision);
    }
    const DWORD gdiAfter=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    assert(gdiAfter<=gdiBefore+2);
    PROCESS_MEMORY_COUNTERS memoryAfter{};memoryAfter.cb=sizeof(memoryAfter);
    K32GetProcessMemoryInfo(GetCurrentProcess(),&memoryAfter,sizeof(memoryAfter));
    FILETIME created{},exited{},kernelBefore{},userBefore{},kernelAfter{},userAfter{};
    GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernelBefore,&userBefore);
    for(int i=0;i<25;++i){std::this_thread::sleep_for(std::chrono::milliseconds(10));PumpMessages();}
    GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernelAfter,&userAfter);
    const auto ticks=[](FILETIME value){return (static_cast<unsigned long long>(value.dwHighDateTime)<<32)|value.dwLowDateTime;};
    std::cout<<"Appearance working set bytes before="<<memoryBefore.WorkingSetSize<<" after="<<memoryAfter.WorkingSetSize
        <<" idle CPU ms (250ms sample)="<<((ticks(kernelAfter)-ticks(kernelBefore)+ticks(userAfter)-ticks(userBefore))/10000.0)<<'\n';
    std::cout<<"Appearance cycles GDI before="<<gdiBefore<<" after="<<gdiAfter<<'\n';
    Current::SetTheme(ThemeMode::Dark);Current::SetDensity(Density::Comfortable);
    }
    assert(IsWindow(window));
    SendMessageW(window,WM_CLOSE,0,0);
    assert(!IsWindow(window));
    std::cout<<"Mind Map window runtime tests passed\n";
}
