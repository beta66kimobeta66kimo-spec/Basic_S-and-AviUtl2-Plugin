#include "Workflow/WorkspaceAppearance.h"
#include "CompositeEditorWindow.h"
#include "WorkflowWindow.h"

#include "CompositeEditorView.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <commctrl.h>
#include <windowsx.h>

namespace
{
using namespace Workflow;

constexpr wchar_t kClassName[] = L"DataVisualizationCompositeEditor";
constexpr int kEditVisual = 46101;
constexpr int kBringToFront = 46102;
constexpr int kMoveUp = 46103;
constexpr int kToggleVisible = 46104;
constexpr int kMoveDown = 46105;
constexpr int kSendToBack = 46106;
constexpr int kOpacityLabel = 46120;
constexpr int kOpacityEdit = 46121;
constexpr int kOpacitySlider = 46122;
constexpr int kPropertiesLabel = 46123;
constexpr int kPositionXLabel = 46124;
constexpr int kPositionXEdit = 46125;
constexpr int kPositionYLabel = 46126;
constexpr int kPositionYEdit = 46127;
constexpr int kElementWidthLabel = 46128;
constexpr int kElementWidthEdit = 46129;
constexpr int kElementHeightLabel = 46130;
constexpr int kElementHeightEdit = 46131;
constexpr int kFitCanvas = 46140;
constexpr int kView100 = 46141;
constexpr int kZoomOut = 46142;
constexpr int kZoomIn = 46143;
constexpr int kCenterCanvas = 46144;
constexpr int kAppearanceLabel = 46145;
constexpr int kTransformLabel = 46146;
constexpr int kPositionLabel = 46147;
constexpr int kSizeLabel = 46148;
constexpr int kLockAspect = 46149;
constexpr int kFitElement = 46150;
constexpr int kFillElement = 46151;
constexpr int kResetTransform = 46152;
constexpr int kAlignLabel = 46153;
constexpr int kAlignLeft = 46154;
constexpr int kAlignHorizontalCenter = 46155;
constexpr int kAlignRight = 46156;
constexpr int kAlignTop = 46157;
constexpr int kAlignVerticalCenter = 46158;
constexpr int kAlignBottom = 46159;
constexpr int kCenterElement = 46160;
constexpr UINT kCommitEditMessage = WM_APP + 49;
constexpr UINT kCancelEditMessage = WM_APP + 50;

enum class DragMode { None, Move, Resize, Layer };

struct LayerRow
{
    ConnectionId connectionId;
    RECT bounds{};
    bool visible = true;
    std::size_t visibleIndex = 0;
};

struct State
{
    NodeId compositeId;
    WorkflowInstanceStore* store = nullptr;
    WorkflowRuntime* runtime = nullptr;
    CompositeEditorCallback callback = nullptr;
    CompositePreviewCallback preview = nullptr;
    void* callbackContext = nullptr;
    std::optional<ConnectionId> selected;
    DragMode drag = DragMode::None;
    POINT last{};
    RECT canvas{};
    RECT panel{};
    RECT layersPanel{};
    RECT propertiesPanel{};
    std::vector<LayerRow> layerRows;
    std::optional<std::size_t> layerDropIndex;
    HWND opacityLabel = nullptr;
    HWND opacityEdit = nullptr;
    HWND opacitySlider = nullptr;
    HWND propertiesLabel = nullptr;
    HWND xLabel = nullptr;
    HWND xEdit = nullptr;
    HWND yLabel = nullptr;
    HWND yEdit = nullptr;
    HWND widthLabel = nullptr;
    HWND widthEdit = nullptr;
    HWND heightLabel = nullptr;
    HWND heightEdit = nullptr;
    HWND appearanceLabel = nullptr;
    HWND transformLabel = nullptr;
    HWND positionLabel = nullptr;
    HWND sizeLabel = nullptr;
    HWND lockAspectButton = nullptr;
    HWND fitElementButton = nullptr;
    HWND fillElementButton = nullptr;
    HWND resetTransformButton = nullptr;
    HWND centerElementButton = nullptr;
    HWND alignLabel = nullptr;
    HWND alignLeftButton = nullptr;
    HWND alignHCenterButton = nullptr;
    HWND alignRightButton = nullptr;
    HWND alignTopButton = nullptr;
    HWND alignVCenterButton = nullptr;
    HWND alignBottomButton = nullptr;
    HWND fitButton = nullptr;
    HWND view100Button = nullptr;
    HWND zoomOutButton = nullptr;
    HWND zoomInButton = nullptr;
    HWND centerButton = nullptr;
    bool updatingProperties = false;
    bool aspectLocked = false;
    double lockedAspectRatio = 1.0;
    std::optional<ConnectionId> aspectConnection;
    HBRUSH editBrush = nullptr;
    CompositeEditorView::ViewState view{};
    double scale = 1.0;
    double offsetX = 0.0;
    double offsetY = 0.0;
    bool hosted = false;
    bool historyPending = false;
};

HWND g_window = nullptr;

State* GetState(HWND window)
{
    return reinterpret_cast<State*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

int DpiScale(HWND window, int value)
{
    const UINT dpi = GetDpiForWindow(window);
    return MulDiv(value, dpi == 0 ? 96 : static_cast<int>(dpi), 96);
}

CompositeNodeState* Composite(State& state)
{
    return state.store ? state.store->FindComposite(state.compositeId) : nullptr;
}

const CompositeElementState* FindElement(const State& state,
    const ConnectionId& connection)
{
    const auto* composite = state.store
        ? state.store->FindComposite(state.compositeId) : nullptr;
    if (!composite) return nullptr;
    const auto found = std::find_if(composite->elements.begin(),
        composite->elements.end(), [&](const CompositeElementState& element)
        { return element.connectionId == connection; });
    return found == composite->elements.end() ? nullptr : &*found;
}

std::vector<const CompositeElementState*> OrderedElements(
    const CompositeNodeState& composite, bool visible, bool topFirst)
{
    std::vector<const CompositeElementState*> result;
    for (const auto& element : composite.elements)
        if (element.visible == visible) result.push_back(&element);
    std::sort(result.begin(), result.end(), [&](const auto* left, const auto* right)
    {
        if (left->zOrder != right->zOrder)
            return topFirst ? left->zOrder > right->zOrder : left->zOrder < right->zOrder;
        return topFirst ? right->connectionId < left->connectionId
            : left->connectionId < right->connectionId;
    });
    return result;
}

RECT ElementRect(const State& state, const CompositeElementState& element)
{
    CompositeFormal::CanvasTransform canvas{state.scale, state.offsetX,
        state.offsetY, 1.0, 1.0};
    const auto viewport = CompositeFormal::CalculateElementViewport(canvas, 0,
        0, element.zOrder, element.x, element.y, element.width, element.height);
    return {static_cast<LONG>(std::lround(viewport.outputX)),
        static_cast<LONG>(std::lround(viewport.outputY)),
        static_cast<LONG>(std::lround(viewport.outputX + viewport.outputWidth)),
        static_cast<LONG>(std::lround(viewport.outputY + viewport.outputHeight))};
}

bool Contains(const RECT& rectangle, POINT point)
{
    return point.x >= rectangle.left && point.x < rectangle.right &&
        point.y >= rectangle.top && point.y < rectangle.bottom;
}

std::optional<ConnectionId> HitElement(const State& state, POINT point)
{
    const auto* composite = state.store
        ? state.store->FindComposite(state.compositeId) : nullptr;
    if (!composite || !Contains(state.canvas, point)) return std::nullopt;
    for (const auto* element : OrderedElements(*composite, true, true))
        if (Contains(ElementRect(state, *element), point))
            return element->connectionId;
    return std::nullopt;
}

const LayerRow* HitLayerRow(const State& state, POINT point)
{
    const auto found = std::find_if(state.layerRows.begin(), state.layerRows.end(),
        [&](const LayerRow& row) { return Contains(row.bounds, point); });
    return found == state.layerRows.end() ? nullptr : &*found;
}

std::wstring Utf8ToWide(std::string_view value)
{
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return std::wstring(value.begin(), value.end());
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), count);
    return result;
}

std::wstring ElementName(const State& state, const CompositeElementState& element)
{
    if (state.runtime)
        if (const auto* node = state.runtime->Graph().FindNode(element.sourceVisualNodeId))
            return Utf8ToWide(node->Name());
    return Utf8ToWide(element.sourceVisualNodeId.Value());
}

void Notify(State& state, CompositeEditorEvent event, const NodeId& nodeId)
{
    if (state.callback) state.callback(event, nodeId, state.callbackContext);
}

void SetNumericText(HWND control, double value)
{
    wchar_t text[32]{};
    swprintf_s(text, L"%.2f", value);
    wchar_t* decimal = std::wcschr(text, L'.');
    if (decimal)
    {
        wchar_t* end = text + std::wcslen(text) - 1;
        while (end > decimal && *end == L'0') *end-- = L'\0';
        if (end == decimal) *end = L'\0';
    }
    SetWindowTextW(control, text);
}

CompositeEditorView::ElementRect EditorRect(const CompositeElementState& element)
{
    return {element.x, element.y, element.width, element.height};
}

bool SetSelectedRect(State& state, CompositeEditorView::ElementRect rectangle)
{
    if (state.aspectLocked)
    {
        const auto* composite = Composite(state);
        if (composite && rectangle.width > 0.0 && rectangle.height > 0.0)
        {
            const double scale = (std::min)({1.0,
                composite->canvasWidth / rectangle.width,
                composite->canvasHeight / rectangle.height});
            rectangle.width *= scale;
            rectangle.height *= scale;
        }
    }
    return state.selected && state.store->SetCompositeElementRect(
        state.compositeId, *state.selected, rectangle.x, rectangle.y,
        rectangle.width, rectangle.height);
}

void SynchronizeAspectAuthority(State& state,
    const CompositeElementState* element)
{
    if (!state.aspectLocked || !state.selected || !element) return;
    if (!state.aspectConnection || *state.aspectConnection != *state.selected)
    {
        state.aspectConnection = state.selected;
        state.lockedAspectRatio = element->height > 0.0
            ? element->width / element->height : 1.0;
    }
}

void SynchronizePropertyControls(State& state)
{
    state.updatingProperties = true;
    const auto* element = state.selected ? FindElement(state, *state.selected) : nullptr;
    SynchronizeAspectAuthority(state, element);
    for (const HWND control : {state.opacityEdit, state.opacitySlider,
        state.xEdit, state.yEdit, state.widthEdit, state.heightEdit,
        state.lockAspectButton, state.fitElementButton, state.fillElementButton,
        state.resetTransformButton, state.alignLeftButton,
        state.centerElementButton,
        state.alignHCenterButton, state.alignRightButton, state.alignTopButton,
        state.alignVCenterButton, state.alignBottomButton})
        EnableWindow(control, element != nullptr);
    SendMessageW(state.lockAspectButton, BM_SETCHECK,
        state.aspectLocked ? BST_CHECKED : BST_UNCHECKED, 0);
    if (element)
    {
        SetNumericText(state.opacityEdit, element->backgroundOpacity);
        SendMessageW(state.opacitySlider, TBM_SETPOS, TRUE,
            static_cast<LPARAM>(std::lround(element->backgroundOpacity)));
        SetNumericText(state.xEdit, element->x);
        SetNumericText(state.yEdit, element->y);
        SetNumericText(state.widthEdit, element->width);
        SetNumericText(state.heightEdit, element->height);
    }
    else
    {
        for (const HWND control : {state.opacityEdit, state.xEdit, state.yEdit,
            state.widthEdit, state.heightEdit}) SetWindowTextW(control, L"");
        SendMessageW(state.opacitySlider, TBM_SETPOS, TRUE, 100);
    }
    state.updatingProperties = false;
}

void BuildLayerRows(HWND window, State& state)
{
    state.layerRows.clear();
    const auto* composite = Composite(state);
    if (!composite) return;
    const int margin = DpiScale(window, 12);
    const int rowHeight = DpiScale(window, 28);
    const int headingHeight = DpiScale(window, 25);
    int y = state.layersPanel.top + DpiScale(window, 39);
    const auto append = [&](const std::vector<const CompositeElementState*>& elements,
        bool visible, int& cursor)
    {
        cursor += headingHeight;
        std::size_t visibleIndex = 0;
        for (const auto* element : elements)
        {
            state.layerRows.push_back({element->connectionId,
                {state.layersPanel.left + margin, cursor,
                 state.layersPanel.right - margin, cursor + rowHeight},
                visible, visibleIndex});
            cursor += rowHeight + DpiScale(window, 3);
            if (visible) ++visibleIndex;
        }
        cursor += DpiScale(window, 7);
    };
    append(OrderedElements(*composite, true, true), true, y);
    append(OrderedElements(*composite, false, true), false, y);
}

void Layout(HWND window, State& state)
{
    RECT client{};
    GetClientRect(window, &client);
    Workflow::WindowLayoutTransaction layoutTransaction(40);
    const auto MoveWindow = [&](HWND control, int x, int y, int width,
        int height, BOOL) noexcept
    {
        layoutTransaction.Move(control, x, y, width, height);
        return TRUE;
    };
    const int margin = DpiScale(window, 16);
    const int toolbarTop = DpiScale(window, 10);
    const int toolbarHeight = DpiScale(window, 28);
    const int contentTop = toolbarTop + toolbarHeight + DpiScale(window, 10);
    const int clientRight = static_cast<int>(client.right);
    const int clientBottom = static_cast<int>(client.bottom);
    const int panelWidth = (std::min)(DpiScale(window, 270),
        (std::max)(DpiScale(window, 210), clientRight / 3));
    state.panel = {(std::max)(margin, clientRight - panelWidth), contentTop,
        (std::max)(margin + 1, clientRight - margin),
        (std::max)(contentTop + 1, clientBottom - margin)};
    state.canvas = {margin, contentTop,
        (std::max)(margin + 1, static_cast<int>(state.panel.left) -
            DpiScale(window, 12)),
        (std::max)(contentTop + 1, clientBottom - margin)};

    const int buttonGap = DpiScale(window, 6);
    int buttonX = margin;
    const auto placeButton = [&](HWND button, int logicalWidth)
    {
        const int width = DpiScale(window, logicalWidth);
        MoveWindow(button, buttonX, toolbarTop, width, toolbarHeight, TRUE);
        buttonX += width + buttonGap;
    };
    placeButton(state.fitButton, 92);
    placeButton(state.view100Button, 58);
    placeButton(state.zoomOutButton, 38);
    placeButton(state.zoomInButton, 38);
    placeButton(state.centerButton, 72);

    const int propertiesHeight = DpiScale(window, 382);
    state.propertiesPanel = {state.panel.left,
        (std::max)(state.panel.top, state.panel.bottom - propertiesHeight),
        state.panel.right, state.panel.bottom};
    state.layersPanel = {state.panel.left, state.panel.top, state.panel.right,
        (std::max)(state.panel.top + 1,
            state.propertiesPanel.top - DpiScale(window, 10))};
    const int propertyMargin = DpiScale(window, 12);
    const int rowHeight = DpiScale(window, 22);
    const int compactGap = DpiScale(window, 5);
    const int editWidth = DpiScale(window, 64);
    const int propertyLeft = static_cast<int>(state.propertiesPanel.left) + propertyMargin;
    const int propertyRight = static_cast<int>(state.propertiesPanel.right) - propertyMargin;
    int propertyY = static_cast<int>(state.propertiesPanel.top) + DpiScale(window, 8);
    MoveWindow(state.propertiesLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += DpiScale(window, 27);
    MoveWindow(state.appearanceLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    MoveWindow(state.opacityLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    MoveWindow(state.opacitySlider, propertyLeft, propertyY,
        (std::max)(1, propertyRight - propertyLeft - editWidth - buttonGap),
        rowHeight, TRUE);
    MoveWindow(state.opacityEdit, propertyRight - editWidth, propertyY,
        editWidth, rowHeight, TRUE);
    propertyY += rowHeight + DpiScale(window, 7);
    MoveWindow(state.transformLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    MoveWindow(state.positionLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    const int pairGap = DpiScale(window, 8);
    const int pairWidth = (propertyRight - propertyLeft - pairGap) / 2;
    const int tinyLabel = DpiScale(window, 18);
    const auto placePair = [&](HWND firstLabel, HWND firstEdit,
        HWND secondLabel, HWND secondEdit, int y)
    {
        MoveWindow(firstLabel, propertyLeft, y, tinyLabel, rowHeight, TRUE);
        MoveWindow(firstEdit, propertyLeft + tinyLabel, y,
            pairWidth - tinyLabel, rowHeight, TRUE);
        const int secondLeft = propertyLeft + pairWidth + pairGap;
        MoveWindow(secondLabel, secondLeft, y, tinyLabel, rowHeight, TRUE);
        MoveWindow(secondEdit, secondLeft + tinyLabel, y,
            pairWidth - tinyLabel, rowHeight, TRUE);
    };
    placePair(state.xLabel, state.xEdit, state.yLabel, state.yEdit, propertyY);
    propertyY += rowHeight + compactGap;
    MoveWindow(state.sizeLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    placePair(state.widthLabel, state.widthEdit, state.heightLabel,
        state.heightEdit, propertyY);
    propertyY += rowHeight + compactGap;
    MoveWindow(state.lockAspectButton, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight + compactGap;
    const int half = (propertyRight - propertyLeft - buttonGap) / 2;
    MoveWindow(state.fitElementButton, propertyLeft, propertyY, half,
        rowHeight, TRUE);
    MoveWindow(state.fillElementButton, propertyLeft + half + buttonGap,
        propertyY, half, rowHeight, TRUE);
    propertyY += rowHeight + compactGap;
    MoveWindow(state.centerElementButton, propertyLeft, propertyY, half,
        rowHeight, TRUE);
    MoveWindow(state.resetTransformButton, propertyLeft + half + buttonGap,
        propertyY, half, rowHeight, TRUE);
    propertyY += rowHeight + compactGap;
    MoveWindow(state.alignLabel, propertyLeft, propertyY,
        propertyRight - propertyLeft, rowHeight, TRUE);
    propertyY += rowHeight;
    const int third = (propertyRight - propertyLeft - buttonGap * 2) / 3;
    const auto placeAlignRow = [&](HWND left, HWND center, HWND right, int y)
    {
        MoveWindow(left, propertyLeft, y, third, rowHeight, TRUE);
        MoveWindow(center, propertyLeft + third + buttonGap, y, third,
            rowHeight, TRUE);
        MoveWindow(right, propertyLeft + (third + buttonGap) * 2, y,
            third, rowHeight, TRUE);
    };
    placeAlignRow(state.alignLeftButton, state.alignHCenterButton,
        state.alignRightButton, propertyY);
    propertyY += rowHeight + compactGap;
    placeAlignRow(state.alignTopButton, state.alignVCenterButton,
        state.alignBottomButton, propertyY);

    const auto* composite = Composite(state);
    const int width = composite ? (std::max)(composite->canvasWidth, 1) : 1;
    const int height = composite ? (std::max)(composite->canvasHeight, 1) : 1;
    const int viewMargin = DpiScale(window, 12);
    const double viewportLeft = state.canvas.left + viewMargin;
    const double viewportTop = state.canvas.top + viewMargin;
    const double viewportWidth = (std::max)(1,
        static_cast<int>(state.canvas.right - state.canvas.left) - viewMargin * 2);
    const double viewportHeight = (std::max)(1,
        static_cast<int>(state.canvas.bottom - state.canvas.top) - viewMargin * 2);
    const UINT dpi = GetDpiForWindow(window);
    const auto transform = CompositeEditorView::CalculateCanvasTransform(
        width, height, viewportLeft, viewportTop, viewportWidth, viewportHeight,
        (dpi == 0 ? 96.0 : dpi) / 96.0, state.view);
    state.scale = transform.IsValid() ? transform.scale : 1.0;
    state.offsetX = transform.IsValid() ? transform.left : viewportLeft;
    state.offsetY = transform.IsValid() ? transform.top : viewportTop;
    BuildLayerRows(window, state);
    (void)layoutTransaction.Commit();
    InvalidateRect(window, nullptr, FALSE);
}

void DrawLayerPanel(HWND window, HDC dc, State& state)
{
    const HBRUSH panelBrush = CreateSolidBrush(RGB(38, 41, 47));
    FillRect(dc, &state.layersPanel, panelBrush);
    DeleteObject(panelBrush);
    FrameRect(dc, &state.layersPanel,
        reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
    RECT heading{state.layersPanel.left + DpiScale(window, 12),
        state.layersPanel.top + DpiScale(window, 9), state.layersPanel.right,
        state.layersPanel.top + DpiScale(window, 34)};
    DrawTextW(dc, GetString(UIStringKey::Layers).data(), -1, &heading,
        DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    const auto* composite = Composite(state);
    if (!composite) return;
    bool visibleHeadingDrawn = false;
    bool hiddenHeadingDrawn = false;
    for (const LayerRow& row : state.layerRows)
    {
        if (row.visible && !visibleHeadingDrawn)
        {
            RECT title{row.bounds.left, row.bounds.top - DpiScale(window, 24),
                row.bounds.right, row.bounds.top};
            DrawTextW(dc, GetString(UIStringKey::LayerVisible).data(), -1,
                &title, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
            visibleHeadingDrawn = true;
        }
        if (!row.visible && !hiddenHeadingDrawn)
        {
            RECT title{row.bounds.left, row.bounds.top - DpiScale(window, 24),
                row.bounds.right, row.bounds.top};
            DrawTextW(dc, GetString(UIStringKey::LayerHidden).data(), -1,
                &title, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
            hiddenHeadingDrawn = true;
        }
        const auto* element = FindElement(state, row.connectionId);
        if (!element) continue;
        const bool selected = state.selected &&
            *state.selected == row.connectionId;
        const HBRUSH rowBrush = CreateSolidBrush(selected
            ? RGB(52, 95, 145) : RGB(52, 55, 62));
        FillRect(dc, &row.bounds, rowBrush);
        DeleteObject(rowBrush);
        RECT check = row.bounds;
        check.left += DpiScale(window, 7);
        check.right = check.left + DpiScale(window, 22);
        DrawTextW(dc, row.visible ? L"[x]" : L"[ ]", -1, &check,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        RECT name = row.bounds;
        name.left += DpiScale(window, 35);
        name.right -= DpiScale(window, 7);
        const std::wstring label = ElementName(state, *element);
        DrawTextW(dc, label.c_str(), -1, &name,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS |
            DT_NOPREFIX);
    }
    if (!visibleHeadingDrawn)
    {
        RECT title{state.layersPanel.left + DpiScale(window, 12),
            state.layersPanel.top + DpiScale(window, 39), state.layersPanel.right,
            state.layersPanel.top + DpiScale(window, 64)};
        DrawTextW(dc, GetString(UIStringKey::LayerVisible).data(), -1,
            &title, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    }
    if (!hiddenHeadingDrawn)
    {
        int top = state.layersPanel.top + DpiScale(window, 96);
        if (!state.layerRows.empty())
            top = state.layerRows.back().bounds.bottom + DpiScale(window, 12);
        RECT title{state.layersPanel.left + DpiScale(window, 12), top,
            state.layersPanel.right, top + DpiScale(window, 25)};
        DrawTextW(dc, GetString(UIStringKey::LayerHidden).data(), -1,
            &title, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
    }
}

void Paint(HWND window, State& state)
{
    PAINTSTRUCT paint{};
    const HDC target = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const int width = (std::max)(client.right - client.left, 1L);
    const int height = (std::max)(client.bottom - client.top, 1L);
    const HDC buffer = CreateCompatibleDC(target);
    const HBITMAP bitmap = buffer != nullptr
        ? CreateCompatibleBitmap(target, width, height) : nullptr;
    const HGDIOBJ oldBitmap = bitmap != nullptr
        ? SelectObject(buffer, bitmap) : nullptr;
    const HDC dc = oldBitmap != nullptr ? buffer : target;
    const HBRUSH background = CreateSolidBrush(RGB(28, 30, 35));
    FillRect(dc, &client, background);
    DeleteObject(background);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(235, 235, 240));
    const auto* composite = Composite(state);
    if (!composite)
    {
        if (dc == buffer)
            BitBlt(target, paint.rcPaint.left, paint.rcPaint.top,
                paint.rcPaint.right - paint.rcPaint.left,
                paint.rcPaint.bottom - paint.rcPaint.top, buffer,
                paint.rcPaint.left, paint.rcPaint.top, SRCCOPY);
        if (oldBitmap != nullptr) SelectObject(buffer, oldBitmap);
        if (bitmap != nullptr) DeleteObject(bitmap);
        if (buffer != nullptr) DeleteDC(buffer);
        EndPaint(window, &paint);
        return;
    }
    RECT bounds{static_cast<LONG>(std::lround(state.offsetX)),
        static_cast<LONG>(std::lround(state.offsetY)),
        static_cast<LONG>(std::lround(state.offsetX + composite->canvasWidth * state.scale)),
        static_cast<LONG>(std::lround(state.offsetY + composite->canvasHeight * state.scale))};
    FillRect(dc, &bounds, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
    FrameRect(dc, &bounds, reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));

    for (const auto* element : OrderedElements(*composite, true, false))
    {
        RECT rectangle = ElementRect(state, *element);
        if (state.preview)
            (void)state.preview(dc, rectangle, element->sourceVisualNodeId,
                *state.store, *state.runtime,
                (std::max)(1, static_cast<int>(std::lround(element->width))),
                (std::max)(1, static_cast<int>(std::lround(element->height))),
                element->backgroundOpacity,
                state.callbackContext);
        const bool selected = state.selected &&
            *state.selected == element->connectionId;
        const HPEN pen = CreatePen(PS_SOLID, selected ? 3 : 1,
            selected ? RGB(50, 145, 245) : RGB(75, 80, 90));
        const HGDIOBJ oldPen = SelectObject(dc, pen);
        const HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, rectangle.left, rectangle.top, rectangle.right, rectangle.bottom);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
        if (selected)
        {
            RECT grip{rectangle.right - 9, rectangle.bottom - 9,
                rectangle.right + 1, rectangle.bottom + 1};
            FillRect(dc, &grip, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
    }
    DrawLayerPanel(window, dc, state);
    const HBRUSH propertiesBrush = CreateSolidBrush(RGB(38, 41, 47));
    FillRect(dc, &state.propertiesPanel, propertiesBrush);
    DeleteObject(propertiesBrush);
    FrameRect(dc, &state.propertiesPanel,
        reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
    if (dc == buffer)
        BitBlt(target, paint.rcPaint.left, paint.rcPaint.top,
            paint.rcPaint.right - paint.rcPaint.left,
            paint.rcPaint.bottom - paint.rcPaint.top, buffer,
            paint.rcPaint.left, paint.rcPaint.top, SRCCOPY);
    if (oldBitmap != nullptr) SelectObject(buffer, oldBitmap);
    if (bitmap != nullptr) DeleteObject(bitmap);
    if (buffer != nullptr) DeleteDC(buffer);
    EndPaint(window, &paint);
}

void ApplyChanged(HWND window, State& state, bool changed)
{
    if (changed) Notify(state, CompositeEditorEvent::Changed, state.compositeId);
    Layout(window, state);
    SynchronizePropertyControls(state);
    InvalidateRect(window, nullptr, FALSE);
}

bool TryReadNumber(HWND control, double& value)
{
    wchar_t text[64]{};
    GetWindowTextW(control, text, static_cast<int>(std::size(text)));
    wchar_t* end = nullptr;
    value = std::wcstod(text, &end);
    return end != text && *end == L'\0' && std::isfinite(value);
}

void ShowMenu(HWND window, State& state, const ConnectionId& connection,
    POINT clientPoint)
{
    state.selected = connection;
    const auto* element = FindElement(state, connection);
    if (!element) return;
    POINT screen = clientPoint;
    ClientToScreen(window, &screen);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, kEditVisual, GetString(UIStringKey::EditVisual).data());
    if (element->visible)
    {
        AppendMenuW(menu, MF_STRING, kBringToFront,
            GetString(UIStringKey::BringToFront).data());
        AppendMenuW(menu, MF_STRING, kMoveUp,
            GetString(UIStringKey::MoveUpLayer).data());
        AppendMenuW(menu, MF_STRING, kMoveDown,
            GetString(UIStringKey::MoveDownLayer).data());
        AppendMenuW(menu, MF_STRING, kSendToBack,
            GetString(UIStringKey::SendToBack).data());
    }
    AppendMenuW(menu, MF_STRING, kToggleVisible,
        GetString(element->visible ? UIStringKey::HideVisual : UIStringKey::ShowVisual).data());
    const int command = Workflow::WorkspaceUI::Native::TrackMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        screen.x, screen.y, 0, window, nullptr);
    DestroyMenu(menu);
    const NodeId source = element->sourceVisualNodeId;
    bool changed = false;
    if (command == kEditVisual) Notify(state, CompositeEditorEvent::EditVisual, source);
    else if (command == kBringToFront)
        changed = state.store->SetCompositeElementVisibleLayerIndex(
            state.compositeId, connection, 0);
    else if (command == kMoveUp)
        changed = state.store->MoveCompositeElementLayer(
            state.compositeId, connection, 1);
    else if (command == kMoveDown)
        changed = state.store->MoveCompositeElementLayer(
            state.compositeId, connection, -1);
    else if (command == kSendToBack)
    {
        const auto* composite = Composite(state);
        const std::size_t count = composite
            ? OrderedElements(*composite, true, true).size() : 0;
        changed = count != 0 && state.store->SetCompositeElementVisibleLayerIndex(
            state.compositeId, connection, count - 1);
    }
    else if (command == kToggleVisible)
        changed = state.store->SetCompositeElementVisible(state.compositeId, connection,
            !element->visible);
    ApplyChanged(window, state, changed);
}

void CommitOpacity(HWND window, State& state, bool clamp)
{
    if (state.updatingProperties || !state.selected) return;
    wchar_t text[32]{};
    GetWindowTextW(state.opacityEdit, text, static_cast<int>(std::size(text)));
    int opacity = 0;
    if (!CompositeEditorView::TryParseOpacity(text, clamp, opacity))
    {
        if (clamp) SynchronizePropertyControls(state);
        return;
    }
    const double value = opacity;
    const auto* element = FindElement(state, *state.selected);
    if (!element) return;
    SendMessageW(state.opacitySlider, TBM_SETPOS, TRUE,
        static_cast<LPARAM>(std::lround(value)));
    if (element->backgroundOpacity == value)
    {
        if (clamp) SynchronizePropertyControls(state);
        return;
    }
    ApplyChanged(window, state,
        state.store->SetCompositeElementBackgroundOpacity(state.compositeId,
            *state.selected, value));
}

void CommitRectangle(HWND window, State& state, int controlId)
{
    if (state.updatingProperties || !state.selected) return;
    const auto* current = FindElement(state, *state.selected);
    if (!current) return;
    const HWND edit = controlId == kPositionXEdit ? state.xEdit :
        controlId == kPositionYEdit ? state.yEdit :
        controlId == kElementWidthEdit ? state.widthEdit : state.heightEdit;
    double value = 0.0;
    if (!TryReadNumber(edit, value))
    {
        SynchronizePropertyControls(state);
        return;
    }
    double x = current->x, y = current->y;
    double width = current->width, height = current->height;
    if (controlId == kPositionXEdit) x = value;
    else if (controlId == kPositionYEdit) y = value;
    else if (controlId == kElementWidthEdit) width = value;
    else height = value;
    if (state.aspectLocked && (controlId == kElementWidthEdit ||
        controlId == kElementHeightEdit))
    {
        const auto resized = CompositeEditorView::ResizeWithAspect(
            {x, y, width, height}, value,
            controlId == kElementWidthEdit, state.lockedAspectRatio);
        width = resized.width;
        height = resized.height;
    }
    if (width <= 0.0 || height <= 0.0)
    {
        SynchronizePropertyControls(state);
        return;
    }
    const bool different = x != current->x || y != current->y ||
        width != current->width || height != current->height;
    ApplyChanged(window, state, different &&
        state.store->SetCompositeElementRect(state.compositeId,
            *state.selected, x, y, width, height));
}

bool ApplyTransformCommand(State& state, int command)
{
    if (!state.selected) return false;
    const auto* composite = Composite(state);
    const auto* element = FindElement(state, *state.selected);
    if (!composite || !element) return false;
    CompositeEditorView::ElementRect rectangle = EditorRect(*element);
    if (command == kFitElement)
        rectangle = CompositeEditorView::FitElementToCanvas(rectangle,
            composite->canvasWidth, composite->canvasHeight);
    else if (command == kFillElement)
    {
        rectangle = CompositeEditorView::FillCanvas(composite->canvasWidth,
            composite->canvasHeight);
        if (state.aspectLocked)
            state.lockedAspectRatio = rectangle.width / rectangle.height;
    }
    else if (command == kResetTransform)
    {
        const auto found = std::find_if(composite->elements.begin(),
            composite->elements.end(), [&](const CompositeElementState& candidate)
            { return candidate.connectionId == *state.selected; });
        if (found == composite->elements.end()) return false;
        const auto initial = DefaultCompositeElementRect(static_cast<std::size_t>(
            std::distance(composite->elements.begin(), found)));
        rectangle = {initial.x, initial.y, initial.width, initial.height};
        if (state.aspectLocked)
            state.lockedAspectRatio = rectangle.width / rectangle.height;
    }
    else if (command == kCenterElement)
    {
        rectangle = CompositeEditorView::AlignElement(rectangle,
            composite->canvasWidth, composite->canvasHeight,
            CompositeEditorView::Alignment::HorizontalCenter);
        rectangle = CompositeEditorView::AlignElement(rectangle,
            composite->canvasWidth, composite->canvasHeight,
            CompositeEditorView::Alignment::VerticalCenter);
    }
    else
    {
        std::optional<CompositeEditorView::Alignment> alignment;
        if (command == kAlignLeft) alignment = CompositeEditorView::Alignment::Left;
        else if (command == kAlignHorizontalCenter)
            alignment = CompositeEditorView::Alignment::HorizontalCenter;
        else if (command == kAlignRight) alignment = CompositeEditorView::Alignment::Right;
        else if (command == kAlignTop) alignment = CompositeEditorView::Alignment::Top;
        else if (command == kAlignVerticalCenter)
            alignment = CompositeEditorView::Alignment::VerticalCenter;
        else if (command == kAlignBottom) alignment = CompositeEditorView::Alignment::Bottom;
        if (!alignment) return false;
        rectangle = CompositeEditorView::AlignElement(rectangle,
            composite->canvasWidth, composite->canvasHeight, *alignment);
    }
    return SetSelectedRect(state, rectangle);
}

bool NudgeSelected(State& state, double dx, double dy)
{
    if (!state.selected) return false;
    const auto* element = FindElement(state, *state.selected);
    return element && SetSelectedRect(state,
        CompositeEditorView::NudgeElement(EditorRect(*element), dx, dy));
}

void DrawDarkButton(const DRAWITEMSTRUCT& item)
{
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool hovered = (item.itemState & ODS_HOTLIGHT) != 0;
    const COLORREF fill = disabled ? WorkspaceUI::Current::ControlBackground :
        pressed ? WorkspaceUI::Current::Pressed : hovered ? WorkspaceUI::Current::Hover :
        WorkspaceUI::Current::ControlBackground;
    const HBRUSH brush = CreateSolidBrush(fill);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    const HPEN pen = CreatePen(PS_SOLID, 1,
        (item.itemState & ODS_FOCUS) ? WorkspaceUI::Current::Accent :
        WorkspaceUI::Current::ControlBorder);
    const HGDIOBJ oldPen = SelectObject(item.hDC, pen);
    const HGDIOBJ oldBrush = SelectObject(item.hDC, GetStockObject(NULL_BRUSH));
    Rectangle(item.hDC, item.rcItem.left, item.rcItem.top,
        item.rcItem.right, item.rcItem.bottom);
    SelectObject(item.hDC, oldBrush);
    SelectObject(item.hDC, oldPen);
    DeleteObject(pen);
    wchar_t text[128]{};
    GetWindowTextW(item.hwndItem, text, static_cast<int>(std::size(text)));
    RECT textRect = item.rcItem;
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, disabled ? WorkspaceUI::Current::DisabledText :
        WorkspaceUI::Current::Text);
    DrawTextW(item.hDC, text, -1, &textRect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    if ((item.itemState & ODS_FOCUS) != 0 && !disabled)
    {
        InflateRect(&textRect, -3, -3);
        DrawFocusRect(item.hDC, &textRect);
    }
}

LRESULT CALLBACK NumericEditSubclass(HWND control, UINT message,
    WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_KEYDOWN && wParam == VK_RETURN)
    {
        SendMessageW(GetParent(control), kCommitEditMessage,
            static_cast<WPARAM>(GetDlgCtrlID(control)), 0);
        return 0;
    }
    if (message == WM_KEYDOWN && wParam == VK_ESCAPE)
    {
        SendMessageW(GetParent(control), kCancelEditMessage, 0, 0);
        return 0;
    }
    return DefSubclassProc(control, message, wParam, lParam);
}

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    State* state = GetState(window);
    switch (message)
    {
    case WM_CREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        state = reinterpret_cast<State*>(create->lpCreateParams);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        const auto createButton = [&](int id, UIStringKey key)
        {
            return CreateWindowExW(0, L"BUTTON", GetString(key).data(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        };
        const auto createLabel = [&](int id, UIStringKey key)
        {
            return CreateWindowExW(0, L"STATIC", GetString(key).data(),
                WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
                0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        };
        const auto createEdit = [&](int id)
        {
            return CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_RIGHT | ES_AUTOHSCROLL,
                0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        };
        state->fitButton = createButton(kFitCanvas, UIStringKey::FitView);
        state->view100Button = createButton(kView100, UIStringKey::View100Percent);
        state->zoomOutButton = createButton(kZoomOut, UIStringKey::ZoomOut);
        state->zoomInButton = createButton(kZoomIn, UIStringKey::ZoomIn);
        state->centerButton = createButton(kCenterCanvas, UIStringKey::CenterView);
        state->propertiesLabel = createLabel(kPropertiesLabel,
            UIStringKey::CompositeProperties);
        state->opacityLabel = CreateWindowExW(0, L"STATIC",
            GetString(UIStringKey::CompositeBackgroundOpacity).data(),
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, 0, 0, 0, 0,
            window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacityLabel)),
            instance, nullptr);
        state->opacityEdit = createEdit(kOpacityEdit);
        state->opacitySlider = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_HORZ | TBS_NOTICKS,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOpacitySlider)),
            instance, nullptr);
        SendMessageW(state->opacitySlider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        SendMessageW(state->opacitySlider, TBM_SETPAGESIZE, 0, 10);
        state->xLabel = createLabel(kPositionXLabel, UIStringKey::PositionX);
        state->xEdit = createEdit(kPositionXEdit);
        state->yLabel = createLabel(kPositionYLabel, UIStringKey::PositionY);
        state->yEdit = createEdit(kPositionYEdit);
        state->widthLabel = createLabel(kElementWidthLabel, UIStringKey::ElementWidth);
        state->widthEdit = createEdit(kElementWidthEdit);
        state->heightLabel = createLabel(kElementHeightLabel, UIStringKey::ElementHeight);
        state->heightEdit = createEdit(kElementHeightEdit);
        state->appearanceLabel = createLabel(kAppearanceLabel,
            UIStringKey::Appearance);
        state->transformLabel = createLabel(kTransformLabel,
            UIStringKey::Transform);
        state->positionLabel = createLabel(kPositionLabel,
            UIStringKey::CompositePosition);
        state->sizeLabel = createLabel(kSizeLabel, UIStringKey::Size);
        state->lockAspectButton = CreateWindowExW(0, L"BUTTON",
            GetString(UIStringKey::LockAspectRatio).data(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            0, 0, 0, 0, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLockAspect)),
            instance, nullptr);
        state->fitElementButton = createButton(kFitElement,
            UIStringKey::FitToCanvas);
        state->fillElementButton = createButton(kFillElement,
            UIStringKey::FillCanvas);
        state->resetTransformButton = createButton(kResetTransform,
            UIStringKey::ResetTransform);
        state->centerElementButton = createButton(kCenterElement,
            UIStringKey::CenterElement);
        state->alignLabel = createLabel(kAlignLabel, UIStringKey::AlignToCanvas);
        state->alignLeftButton = createButton(kAlignLeft, UIStringKey::AlignLeft);
        state->alignHCenterButton = createButton(kAlignHorizontalCenter,
            UIStringKey::AlignHorizontalCenter);
        state->alignRightButton = createButton(kAlignRight, UIStringKey::AlignRight);
        state->alignTopButton = createButton(kAlignTop, UIStringKey::AlignTop);
        state->alignVCenterButton = createButton(kAlignVerticalCenter,
            UIStringKey::AlignVerticalCenter);
        state->alignBottomButton = createButton(kAlignBottom, UIStringKey::AlignBottom);
        state->editBrush = CreateSolidBrush(WorkspaceUI::Current::Input);
        const HFONT font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        for (const HWND control : {state->fitButton, state->view100Button,
            state->zoomOutButton, state->zoomInButton, state->centerButton,
            state->propertiesLabel, state->opacityLabel, state->opacityEdit,
            state->xLabel, state->xEdit, state->yLabel, state->yEdit,
            state->widthLabel, state->widthEdit, state->heightLabel,
            state->heightEdit, state->appearanceLabel, state->transformLabel,
            state->positionLabel, state->sizeLabel, state->lockAspectButton,
            state->fitElementButton, state->fillElementButton,
            state->resetTransformButton, state->alignLabel,
            state->centerElementButton,
            state->alignLeftButton, state->alignHCenterButton,
            state->alignRightButton, state->alignTopButton,
            state->alignVCenterButton, state->alignBottomButton})
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        SendMessageW(state->opacityEdit, EM_SETLIMITTEXT, 3, 0);
        for (const HWND edit : {state->opacityEdit, state->xEdit, state->yEdit,
            state->widthEdit, state->heightEdit})
        {
            SendMessageW(edit, EM_SETLIMITTEXT, 16, 0);
            SetWindowSubclass(edit, NumericEditSubclass, 1, 0);
        }
        Layout(window, *state);
        SynchronizePropertyControls(*state);
        return 0;
    }
    case WM_SIZE:
        if (state) Layout(window, *state);
        InvalidateRect(window, nullptr, FALSE);
        return 0;
    case WM_GETMINMAXINFO:
        if (auto* limits = reinterpret_cast<MINMAXINFO*>(lParam))
        {
            limits->ptMinTrackSize.x = DpiScale(window, 860);
            limits->ptMinTrackSize.y = DpiScale(window, 700);
        }
        return 0;
    case WM_DPICHANGED:
        if (const auto* suggested = reinterpret_cast<const RECT*>(lParam))
            SetWindowPos(window, nullptr, suggested->left, suggested->top,
                suggested->right - suggested->left, suggested->bottom - suggested->top,
                SWP_NOZORDER | SWP_NOACTIVATE);
        if (state) Layout(window, *state);
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        if (state)
        {
            const HDC dc = reinterpret_cast<HDC>(wParam);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
                ? WorkspaceUI::Current::Text : WorkspaceUI::Current::DisabledText);
            SetDCBrushColor(dc, WorkspaceUI::Current::Panel);
            return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        break;
    case WM_CTLCOLOREDIT:
        if (state)
        {
            const HDC dc = reinterpret_cast<HDC>(wParam);
            SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam))
                ? WorkspaceUI::Current::Text : WorkspaceUI::Current::DisabledText);
            SetBkColor(dc, WorkspaceUI::Current::Input);
            return reinterpret_cast<LRESULT>(state->editBrush);
        }
        break;
    case WM_DRAWITEM:
        if (const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam))
        {
            DrawDarkButton(*item);
            return TRUE;
        }
        break;
    case WM_NOTIFY:
        if (state)
        {
            auto* custom = reinterpret_cast<NMCUSTOMDRAW*>(lParam);
            if (custom && custom->hdr.hwndFrom == state->opacitySlider &&
                custom->hdr.code == NM_CUSTOMDRAW)
            {
                if (custom->dwDrawStage == CDDS_PREPAINT)
                {
                    const HBRUSH background = CreateSolidBrush(RGB(38, 41, 47));
                    FillRect(custom->hdc, &custom->rc, background);
                    DeleteObject(background);
                    return CDRF_NOTIFYITEMDRAW;
                }
                if (custom->dwDrawStage == CDDS_ITEMPREPAINT &&
                    (custom->dwItemSpec == TBCD_CHANNEL ||
                     custom->dwItemSpec == TBCD_THUMB))
                {
                    const HBRUSH brush = CreateSolidBrush(
                        custom->dwItemSpec == TBCD_THUMB
                            ? RGB(53, 135, 220) : RGB(72, 76, 85));
                    FillRect(custom->hdc, &custom->rc, brush);
                    DeleteObject(brush);
                    return CDRF_SKIPDEFAULT;
                }
            }
        }
        break;
    case WM_PAINT:
        if (state) Paint(window, *state);
        return 0;
    case WM_COMMAND:
        if (!state) return 0;
        if (LOWORD(wParam) == kOpacityEdit && HIWORD(wParam) == EN_CHANGE)
            CommitOpacity(window, *state, false);
        else if (HIWORD(wParam) == EN_KILLFOCUS &&
            LOWORD(wParam) == kOpacityEdit)
            CommitOpacity(window, *state, true);
        else if (HIWORD(wParam) == EN_KILLFOCUS &&
            (LOWORD(wParam) == kPositionXEdit || LOWORD(wParam) == kPositionYEdit ||
             LOWORD(wParam) == kElementWidthEdit || LOWORD(wParam) == kElementHeightEdit))
            CommitRectangle(window, *state, LOWORD(wParam));
        else if (HIWORD(wParam) == BN_CLICKED)
        {
            const int command = LOWORD(wParam);
            bool viewChanged = true;
            if (command == kFitCanvas)
            {
                state->view.fit = true;
                CompositeEditorView::Center(state->view);
            }
            else if (command == kView100)
            {
                CompositeEditorView::SetZoom(state->view, 1.0);
                CompositeEditorView::Center(state->view);
            }
            else if (command == kZoomOut)
                CompositeEditorView::ZoomOut(state->view);
            else if (command == kZoomIn)
                CompositeEditorView::ZoomIn(state->view);
            else if (command == kCenterCanvas)
                CompositeEditorView::Center(state->view);
            else viewChanged = false;
            if (viewChanged)
            {
                Layout(window, *state);
                InvalidateRect(window, &state->canvas, FALSE);
            }
            else if (command == kLockAspect)
            {
                state->aspectLocked = SendMessageW(state->lockAspectButton,
                    BM_GETCHECK, 0, 0) == BST_CHECKED;
                state->aspectConnection.reset();
                SynchronizePropertyControls(*state);
            }
            else
                ApplyChanged(window, *state,
                    ApplyTransformCommand(*state, command));
        }
        return 0;
    case WM_HSCROLL:
        if (state && reinterpret_cast<HWND>(lParam) == state->opacitySlider &&
            state->selected && !state->updatingProperties)
        {
            const int opacity = static_cast<int>(SendMessageW(
                state->opacitySlider, TBM_GETPOS, 0, 0));
            const auto* element = FindElement(*state, *state->selected);
            if (element && element->backgroundOpacity != opacity)
                ApplyChanged(window, *state,
                    state->store->SetCompositeElementBackgroundOpacity(
                        state->compositeId, *state->selected, opacity));
        }
        return 0;
    case kCommitEditMessage:
        if (state)
        {
            const int id = static_cast<int>(wParam);
            if (id == kOpacityEdit) CommitOpacity(window, *state, true);
            else CommitRectangle(window, *state, id);
        }
        return 0;
    case kCancelEditMessage:
        if (state) SynchronizePropertyControls(*state);
        return 0;
    case WM_KEYDOWN:
        if (state && state->selected && GetFocus() == window &&
            (wParam == VK_LEFT || wParam == VK_RIGHT ||
             wParam == VK_UP || wParam == VK_DOWN))
        {
            const double amount = (GetKeyState(VK_SHIFT) & 0x8000) ? 10.0 : 1.0;
            const double dx = wParam == VK_LEFT ? -amount :
                wParam == VK_RIGHT ? amount : 0.0;
            const double dy = wParam == VK_UP ? -amount :
                wParam == VK_DOWN ? amount : 0.0;
            ApplyChanged(window, *state, NudgeSelected(*state, dx, dy));
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (state)
        {
            SetFocus(window);
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (const LayerRow* row = HitLayerRow(*state, point))
            {
                state->selected = row->connectionId;
                const int checkboxRight = row->bounds.left + DpiScale(window, 31);
                if (point.x <= checkboxRight)
                {
                    const bool changed = state->store->SetCompositeElementVisible(
                        state->compositeId, row->connectionId, !row->visible);
                    ApplyChanged(window, *state, changed);
                    return 0;
                }
                if (row->visible)
                {
                    state->historyPending = BeginWorkflowHostedMutation(
                        "Reorder Composite layer");
                    state->drag = DragMode::Layer;
                    state->layerDropIndex = row->visibleIndex;
                    SetCapture(window);
                }
                SynchronizePropertyControls(*state);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            state->selected = HitElement(*state, point);
            if (state->selected)
            {
                const auto* element = FindElement(*state, *state->selected);
                const RECT rectangle = element ? ElementRect(*state, *element) : RECT{};
                state->drag = point.x >= rectangle.right - 12 && point.y >= rectangle.bottom - 12
                    ? DragMode::Resize : DragMode::Move;
                state->historyPending = BeginWorkflowHostedMutation(
                    state->drag == DragMode::Resize
                        ? "Resize Composite element"
                        : "Move Composite element");
                state->last = point;
                SetCapture(window);
            }
            SynchronizePropertyControls(*state);
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && state->drag == DragMode::Layer && state->selected &&
            (wParam & MK_LBUTTON))
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            for (const LayerRow& row : state->layerRows)
                if (row.visible && point.y >= row.bounds.top &&
                    point.y < row.bounds.bottom)
                    state->layerDropIndex = row.visibleIndex;
            return 0;
        }
        if (state && (state->drag == DragMode::Move ||
            state->drag == DragMode::Resize) && state->selected &&
            (wParam & MK_LBUTTON))
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            const double dx = (point.x - state->last.x) / state->scale;
            const double dy = (point.y - state->last.y) / state->scale;
            if (const auto* element = FindElement(*state, *state->selected))
            {
                bool changed = false;
                if (state->drag == DragMode::Move)
                    changed = SetSelectedRect(*state,
                        {element->x + dx, element->y + dy,
                         element->width, element->height});
                else
                {
                    auto rectangle = EditorRect(*element);
                    if (state->aspectLocked)
                    {
                        const double proposedWidth = rectangle.width + dx;
                        rectangle = CompositeEditorView::ResizeWithAspect(
                            rectangle, proposedWidth, true,
                            state->lockedAspectRatio);
                    }
                    else
                    {
                        rectangle.width += dx;
                        rectangle.height += dy;
                    }
                    changed = SetSelectedRect(*state, rectangle);
                }
                if (changed) Notify(*state, CompositeEditorEvent::Changed, state->compositeId);
            }
            state->last = point;
            SynchronizePropertyControls(*state);
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (state)
        {
            // Consume the latest captured coordinate before ending the drag;
            // Windows may coalesce the immediately preceding mouse move.
            if (state->drag != DragMode::None)
                SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, lParam);
            bool changed = false;
            if (state->drag == DragMode::Layer && state->selected &&
                state->layerDropIndex)
                changed = state->store->SetCompositeElementVisibleLayerIndex(
                    state->compositeId, *state->selected,
                    *state->layerDropIndex);
            state->drag = DragMode::None;
            state->layerDropIndex.reset();
            if (changed) ApplyChanged(window, *state, true);
            if (state->historyPending)
            {
                if (!CommitWorkflowHostedMutation())
                    CancelWorkflowHostedMutation();
                state->historyPending = false;
            }
        }
        ReleaseCapture();
        return 0;
    case WM_LBUTTONDBLCLK:
        if (state)
        {
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            std::optional<ConnectionId> hit = HitElement(*state, point);
            if (!hit)
                if (const auto* row = HitLayerRow(*state, point))
                    hit = row->connectionId;
            if (hit)
                if (const auto* element = FindElement(*state, *hit))
                    Notify(*state, CompositeEditorEvent::EditVisual,
                        element->sourceVisualNodeId);
        }
        return 0;
    case WM_CONTEXTMENU:
        if (state)
        {
            POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(window, &point);
            std::optional<ConnectionId> hit = HitElement(*state, point);
            if (!hit)
                if (const auto* row = HitLayerRow(*state, point))
                    hit = row->connectionId;
            if (hit) ShowMenu(window, *state, *hit, point);
        }
        return 0;
    case WM_DESTROY:
        if (state && state->historyPending)
            CancelWorkflowHostedMutation();
        if (state && state->editBrush) DeleteObject(state->editBrush);
        delete state;
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        if (g_window == window) g_window = nullptr;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
}

void ShowCompositeEditorImpl(HWND owner, const RECT* hostedBounds,
    const WorkflowEditorContext& context,
    WorkflowInstanceStore& store, WorkflowRuntime& runtime,
    CompositeEditorCallback callback, CompositePreviewCallback preview,
    void* callbackContext)
{
    if (!context.activeNodeId || !store.FindComposite(*context.activeNodeId)) return;
    const bool hosted = hostedBounds != nullptr;
    if (g_window && hosted)
    {
        State* existing = GetState(g_window);
        if (existing && existing->hosted && existing->compositeId ==
                *context.activeNodeId && GetParent(g_window) == owner)
        {
            existing->store = &store;
            existing->runtime = &runtime;
            existing->callback = callback;
            existing->preview = preview;
            existing->callbackContext = callbackContext;
            MoveWindow(g_window, hostedBounds->left, hostedBounds->top,
                (std::max)(hostedBounds->right - hostedBounds->left, 1L),
                (std::max)(hostedBounds->bottom - hostedBounds->top, 1L), TRUE);
            SynchronizeCompositeEditor();
            ShowWindow(g_window, SW_SHOW);
            InstallWorkflowHostedShortcutForwarding(g_window);
            return;
        }
    }
    if (g_window) DestroyWindow(g_window);
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSEXW windowClass{sizeof(windowClass)};
        windowClass.style = CS_DBLCLKS;
        windowClass.lpfnWndProc = WindowProc;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        windowClass.lpszClassName = kClassName;
        registered = RegisterClassExW(&windowClass) != 0 ||
            GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
    }
    if (!registered) return;
    auto* state = new State{*context.activeNodeId, &store, &runtime,
        callback, preview, callbackContext};
    state->hosted = hosted;
    const DWORD extended = hosted ? WS_EX_CONTROLPARENT : WS_EX_TOOLWINDOW;
    const DWORD style = hosted
        ? WS_CHILD | WS_CLIPCHILDREN | WS_TABSTOP
        : WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN;
    const int x = hosted ? hostedBounds->left : CW_USEDEFAULT;
    const int y = hosted ? hostedBounds->top : CW_USEDEFAULT;
    const int width = hosted ? (std::max)(hostedBounds->right - hostedBounds->left, 1L) : 1050;
    const int height = hosted ? (std::max)(hostedBounds->bottom - hostedBounds->top, 1L) : 760;
    g_window = CreateWindowExW(extended, kClassName,
        GetString(UIStringKey::CompositeEditor).data(),
        style, x, y, width, height, owner, nullptr,
        GetModuleHandleW(nullptr), state);
    if (!g_window) delete state;
    else
    {
        ShowWindow(g_window, SW_SHOW);
        if (hosted) InstallWorkflowHostedShortcutForwarding(g_window);
    }
}

void ShowCompositeEditor(HWND owner, const WorkflowEditorContext& context,
    WorkflowInstanceStore& store, WorkflowRuntime& runtime,
    CompositeEditorCallback callback, CompositePreviewCallback preview,
    void* callbackContext)
{
    ShowCompositeEditorImpl(owner, nullptr, context, store, runtime,
        callback, preview, callbackContext);
}

void ShowCompositeEditorHosted(HWND parent, const RECT& bounds,
    const WorkflowEditorContext& context,
    WorkflowInstanceStore& store, WorkflowRuntime& runtime,
    CompositeEditorCallback callback, CompositePreviewCallback preview,
    void* callbackContext)
{
    ShowCompositeEditorImpl(parent, &bounds, context, store, runtime,
        callback, preview, callbackContext);
}

void SetCompositeEditorHostedBounds(const RECT& bounds)
{
    if (!g_window) return;
    const State* state = GetState(g_window);
    if (!state || !state->hosted) return;
    MoveWindow(g_window, bounds.left, bounds.top,
        (std::max)(bounds.right - bounds.left, 1L),
        (std::max)(bounds.bottom - bounds.top, 1L), TRUE);
}

void HideCompositeEditor() { if (g_window) ShowWindow(g_window, SW_HIDE); }

void RefreshCompositeEditorLocalization()
{
    if (!g_window) return;
    SetWindowTextW(g_window, GetString(UIStringKey::CompositeEditor).data());
    if (State* state = GetState(g_window))
    {
        SetWindowTextW(state->opacityLabel,
            GetString(UIStringKey::CompositeBackgroundOpacity).data());
        SetWindowTextW(state->fitButton, GetString(UIStringKey::FitView).data());
        SetWindowTextW(state->view100Button, GetString(UIStringKey::View100Percent).data());
        SetWindowTextW(state->zoomInButton, GetString(UIStringKey::ZoomIn).data());
        SetWindowTextW(state->zoomOutButton, GetString(UIStringKey::ZoomOut).data());
        SetWindowTextW(state->centerButton, GetString(UIStringKey::CenterView).data());
        SetWindowTextW(state->propertiesLabel,
            GetString(UIStringKey::CompositeProperties).data());
        SetWindowTextW(state->xLabel, GetString(UIStringKey::PositionX).data());
        SetWindowTextW(state->yLabel, GetString(UIStringKey::PositionY).data());
        SetWindowTextW(state->widthLabel, GetString(UIStringKey::ElementWidth).data());
        SetWindowTextW(state->heightLabel, GetString(UIStringKey::ElementHeight).data());
        SetWindowTextW(state->appearanceLabel, GetString(UIStringKey::Appearance).data());
        SetWindowTextW(state->transformLabel, GetString(UIStringKey::Transform).data());
        SetWindowTextW(state->positionLabel,
            GetString(UIStringKey::CompositePosition).data());
        SetWindowTextW(state->sizeLabel, GetString(UIStringKey::Size).data());
        SetWindowTextW(state->lockAspectButton,
            GetString(UIStringKey::LockAspectRatio).data());
        SetWindowTextW(state->fitElementButton, GetString(UIStringKey::FitToCanvas).data());
        SetWindowTextW(state->fillElementButton, GetString(UIStringKey::FillCanvas).data());
        SetWindowTextW(state->resetTransformButton,
            GetString(UIStringKey::ResetTransform).data());
        SetWindowTextW(state->centerElementButton,
            GetString(UIStringKey::CenterElement).data());
        SetWindowTextW(state->alignLabel, GetString(UIStringKey::AlignToCanvas).data());
        SetWindowTextW(state->alignLeftButton, GetString(UIStringKey::AlignLeft).data());
        SetWindowTextW(state->alignHCenterButton,
            GetString(UIStringKey::AlignHorizontalCenter).data());
        SetWindowTextW(state->alignRightButton, GetString(UIStringKey::AlignRight).data());
        SetWindowTextW(state->alignTopButton, GetString(UIStringKey::AlignTop).data());
        SetWindowTextW(state->alignVCenterButton,
            GetString(UIStringKey::AlignVerticalCenter).data());
        SetWindowTextW(state->alignBottomButton, GetString(UIStringKey::AlignBottom).data());
        Layout(g_window, *state);
    }
    InvalidateRect(g_window, nullptr, FALSE);
}

void SynchronizeCompositeEditor()
{
    if (!g_window) return;
    if (State* state = GetState(g_window))
    {
        if (state->selected && !FindElement(*state, *state->selected))
            state->selected.reset();
        Layout(g_window, *state);
        SynchronizePropertyControls(*state);
    }
    InvalidateRect(g_window, nullptr, FALSE);
}

void CloseCompositeEditor()
{
    if (g_window) DestroyWindow(g_window);
}
