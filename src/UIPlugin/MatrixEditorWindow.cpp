#include "Workflow/WorkspaceAppearance.h"
#include <commdlg.h>
#include "MatrixEditorWindow.h"
#include "WorkflowWindow.h"

#include "DelimitedTextParser.h"
#include "MatrixImport.h"
#include "MatrixShapeSuggestion.h"
#include "MatrixEditorModel.h"
#include "UIStrings.h"
#include "Workflow/MatrixWorkflowNode.h"
#include "Workflow/MatrixSourceWorkflowNode.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <windowsx.h>
#include <commctrl.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <fstream>
#include <filesystem>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
constexpr wchar_t kEditorClass[] = L"DataVisualizationMatrixEditor";
constexpr wchar_t kGridClass[] = L"DataVisualizationMatrixGrid";
constexpr UINT kGridSetData = WM_APP + 71;
constexpr UINT kGridCellCommit = WM_APP + 72;
constexpr UINT kGridMove = WM_APP + 73;
constexpr UINT_PTR kRevisionTimer = 1;

enum ControlId
{
    Header = kMatrixEditorLocalControlIdBase, Operation, ALabel, BLabel,
    ResultLabel, ASource, BSource, AGrid, BGrid, ResultGrid, ADimensions,
    BDimensions, ResultDimensions, BRowsLabel, BRows, BColumnsLabel, BColumns,
    ResizeB, Validation, SourceInfo, SourceEquation, ShapeSuggestionLabel,
    ShapeSuggestionCombo, OptimizeDimensions, SwapDimensions,
    UseConnectedData, BuildMatrix, ImportMatrix,
    Previous, History, Next, Apply, MultiplySymbol, EqualsSymbol
};

struct GridData
{
    MatrixData matrix;
    MatrixOperations::MatrixOperand operand = MatrixOperations::MatrixOperand::A;
    MatrixEditor::GridRole role = MatrixEditor::GridRole::Result;
    bool editable = false;
    std::wstring emptyText;
    int scrollX = 0;
    int scrollY = 0;
    std::optional<std::size_t> dragRow;
    std::optional<std::size_t> dragColumn;
    std::optional<std::size_t> dragTarget;
    std::size_t editRow = 0;
    std::size_t editColumn = 0;
    HWND edit = nullptr;
    HBRUSH inputBrush = nullptr;
};

struct GridProjection
{
    const MatrixData* matrix = nullptr;
    MatrixOperations::MatrixOperand operand = MatrixOperations::MatrixOperand::A;
    MatrixEditor::GridRole role = MatrixEditor::GridRole::Result;
    std::wstring emptyText;
};

struct CellCommit
{
    MatrixOperations::MatrixOperand operand;
    std::size_t row;
    std::size_t column;
    double value;
};

struct MoveRequest
{
    MatrixOperations::MatrixOperand operand;
    bool row;
    std::size_t from;
    std::size_t to;
};

struct EditorState
{
    Workflow::WorkflowInstanceStore* store = nullptr;
    Workflow::WorkflowRuntime* runtime = nullptr;
    Workflow::NodeId nodeId;
    std::wstring nodeName;
    std::uint64_t projectedRevision = 0;
    MatrixEditor::Projection projection;
    bool sourceMode = false;
    std::vector<double> pendingOneDimensionalImport;
    std::vector<MatrixShapeSuggestion> shapeSuggestions;
    std::size_t proposedRows = 0;
    std::size_t proposedColumns = 0;
    bool proposedDimensionsInitialized = false;
    std::optional<Workflow::ResourceId> projectedConnectedResourceId;
    std::uint64_t projectedConnectedRevision = 0;
    HFONT font = nullptr;
    HBRUSH backgroundBrush = nullptr;
    HBRUSH inputBrush = nullptr;
    bool hosted = false;
    MatrixEditorCommitCallback commitCallback = nullptr;
    void* callbackContext = nullptr;
};

HWND g_window = nullptr;
constexpr int kHeaderWidth = 48;
constexpr int kCellWidth = 84;
constexpr int kCellHeight = 28;

EditorState* State(HWND window)
{
    return reinterpret_cast<EditorState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

GridData* GridState(HWND window)
{
    return reinterpret_cast<GridData*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

HWND Item(HWND window, int id) { return GetDlgItem(window, id); }

unsigned Dpi(HWND window)
{
    const UINT dpi = GetDpiForWindow(window);
    return dpi ? dpi : USER_DEFAULT_SCREEN_DPI;
}

int Scale(HWND window, int value)
{
    return MulDiv(value, static_cast<int>(Dpi(window)), USER_DEFAULT_SCREEN_DPI);
}

int GridHeaderWidth(HWND window) { return Scale(window, kHeaderWidth); }
int GridCellWidth(HWND window) { return Scale(window, kCellWidth); }
int GridCellHeight(HWND window) { return Scale(window, kCellHeight); }

void ApplyEditorFont(HWND window)
{
    auto* state = State(window);
    if (!state) return;
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics),
        &metrics, 0, Dpi(window))) return;
    HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
    if (!font) return;
    EnumChildWindows(window, [](HWND child, LPARAM parameter) -> BOOL
    {
        SendMessageW(child, WM_SETFONT, static_cast<WPARAM>(parameter), TRUE);
        return TRUE;
    }, reinterpret_cast<LPARAM>(font));
    if (state->font) DeleteObject(state->font);
    state->font = font;
}

std::wstring ControlText(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    const int copied = GetWindowTextW(control, result.data(), length + 1);
    result.resize(static_cast<std::size_t>((std::max)(copied, 0)));
    return result;
}

void SetNumber(HWND control, std::size_t value)
{
    SetWindowTextW(control, std::to_wstring(value).c_str());
}

bool PositiveSize(HWND control, std::size_t& value)
{
    const std::wstring text = ControlText(control);
    wchar_t* end = nullptr;
    const unsigned long parsed = std::wcstoul(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != L'\0' || parsed == 0 || parsed > 256)
        return false;
    value = static_cast<std::size_t>(parsed);
    return true;
}

std::wstring FormatValue(double value)
{
    wchar_t buffer[48]{};
    swprintf_s(buffer, L"%.8g", value);
    return buffer;
}

void UpdateGridScroll(HWND window, GridData& state)
{
    RECT client{};
    GetClientRect(window, &client);
    const int headerWidth = GridHeaderWidth(window);
    const int cellWidth = GridCellWidth(window);
    const int cellHeight = GridCellHeight(window);
    const int contentWidth = headerWidth +
        static_cast<int>((std::min)(state.matrix.Columns(), std::size_t{100000})) * cellWidth;
    const int contentHeight = cellHeight +
        static_cast<int>((std::min)(state.matrix.Rows(), std::size_t{100000})) * cellHeight;
    SCROLLINFO horizontal{sizeof(horizontal), SIF_RANGE | SIF_PAGE | SIF_POS};
    horizontal.nMax = (std::max)(contentWidth - 1, 0);
    horizontal.nPage = static_cast<UINT>((std::max)(client.right, 0L));
    horizontal.nPos = state.scrollX;
    SetScrollInfo(window, SB_HORZ, &horizontal, TRUE);
    SCROLLINFO vertical{sizeof(vertical), SIF_RANGE | SIF_PAGE | SIF_POS};
    vertical.nMax = (std::max)(contentHeight - 1, 0);
    vertical.nPage = static_cast<UINT>((std::max)(client.bottom, 0L));
    vertical.nPos = state.scrollY;
    SetScrollInfo(window, SB_VERT, &vertical, TRUE);
}

void ScrollGrid(HWND window, int bar, WPARAM value)
{
    auto* state = GridState(window);
    if (!state) return;
    SCROLLINFO info{sizeof(info), SIF_ALL};
    GetScrollInfo(window, bar, &info);
    int next = info.nPos;
    switch (LOWORD(value))
    {
    case SB_LINELEFT: next -= bar == SB_HORZ
        ? GridCellWidth(window) : GridCellHeight(window); break;
    case SB_LINERIGHT: next += bar == SB_HORZ
        ? GridCellWidth(window) : GridCellHeight(window); break;
    case SB_PAGELEFT: next -= static_cast<int>(info.nPage); break;
    case SB_PAGERIGHT: next += static_cast<int>(info.nPage); break;
    case SB_THUMBTRACK: next = info.nTrackPos; break;
    default: return;
    }
    info.fMask = SIF_POS;
    info.nPos = next;
    SetScrollInfo(window, bar, &info, TRUE);
    GetScrollInfo(window, bar, &info);
    if (bar == SB_HORZ) state->scrollX = info.nPos;
    else state->scrollY = info.nPos;
    InvalidateRect(window, nullptr, FALSE);
}

std::optional<std::pair<std::size_t, std::size_t>> HitCell(
    HWND window, const GridData& state, int x, int y)
{
    const int headerWidth = GridHeaderWidth(window);
    const int cellWidth = GridCellWidth(window);
    const int cellHeight = GridCellHeight(window);
    x += state.scrollX;
    y += state.scrollY;
    if (x < headerWidth || y < cellHeight) return std::nullopt;
    const std::size_t column = static_cast<std::size_t>((x - headerWidth) / cellWidth);
    const std::size_t row = static_cast<std::size_t>((y - cellHeight) / cellHeight);
    if (row >= state.matrix.Rows() || column >= state.matrix.Columns()) return std::nullopt;
    return std::pair{row, column};
}

LRESULT CALLBACK CellEditSubclass(HWND window, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_KEYDOWN && wParam == VK_RETURN)
    {
        SetFocus(GetParent(window));
        return 0;
    }
    if (message == WM_KEYDOWN && wParam == VK_ESCAPE)
    {
        SetWindowLongPtrW(window, GWLP_USERDATA, 1);
        SetFocus(GetParent(window));
        return 0;
    }
    return DefSubclassProc(window, message, wParam, lParam);
}

void BeginCellEdit(HWND window, GridData& state, std::size_t row,
    std::size_t column)
{
    if (!state.editable || state.edit) return;
    const auto value = state.matrix.ValueAt(row, column);
    if (!value) return;
    const int cellWidth = GridCellWidth(window);
    const int cellHeight = GridCellHeight(window);
    const int x = GridHeaderWidth(window) + static_cast<int>(column) * cellWidth - state.scrollX;
    const int y = cellHeight + static_cast<int>(row) * cellHeight - state.scrollY;
    state.editRow = row;
    state.editColumn = column;
    state.edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", FormatValue(*value).c_str(),
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x + 1, y + 1,
        cellWidth - 2, cellHeight - 2, window,
        reinterpret_cast<HMENU>(1), GetModuleHandleW(nullptr), nullptr);
    if (!state.edit) return;
    SetWindowSubclass(state.edit, CellEditSubclass, 1, 0);
    SendMessageW(state.edit, EM_SETSEL, 0, -1);
    SetFocus(state.edit);
}

bool FinishCellEdit(HWND window, GridData& state)
{
    HWND edit = state.edit;
    if (!edit) return true;
    state.edit = nullptr;
    const bool cancelled = GetWindowLongPtrW(edit, GWLP_USERDATA) != 0;
    const std::wstring text = ControlText(edit);
    DestroyWindow(edit);
    if (cancelled) return true;
    double value = 0.0;
    if (!MatrixEditor::ParseFiniteCell(text, value))
    {
        MessageBeep(MB_ICONWARNING);
        return false;
    }
    CellCommit commit{state.operand, state.editRow, state.editColumn, value};
    SendMessageW(GetParent(window), kGridCellCommit, 0,
        reinterpret_cast<LPARAM>(&commit));
    return true;
}

void PaintGrid(HWND window, const GridData& state)
{
    PAINTSTRUCT paint{};
    const HDC dc = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const HBRUSH background = CreateSolidBrush(state.editable ?
        Workflow::WorkspaceUI::Current::Panel : Workflow::WorkspaceUI::Current::Background);
    FillRect(dc, &client, background);
    DeleteObject(background);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, state.editable ? Workflow::WorkspaceUI::Current::Text :
        Workflow::WorkspaceUI::Current::SecondaryText);
    const HPEN pen = CreatePen(PS_SOLID, 1, Workflow::WorkspaceUI::Current::Border);
    const HGDIOBJ oldPen = SelectObject(dc, pen);
    if (!state.matrix.IsValid())
    {
        SetTextColor(dc, Workflow::WorkspaceUI::Current::SecondaryText);
        RECT empty = client;
        InflateRect(&empty, -12, -12);
        DrawTextW(dc, state.emptyText.c_str(), -1, &empty,
            DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
        EndPaint(window, &paint);
        return;
    }
    const int headerWidth = GridHeaderWidth(window);
    const int cellWidth = GridCellWidth(window);
    const int cellHeight = GridCellHeight(window);
    const std::size_t firstRow = static_cast<std::size_t>((std::max)(state.scrollY - cellHeight, 0) / cellHeight);
    const std::size_t firstColumn = static_cast<std::size_t>((std::max)(state.scrollX - headerWidth, 0) / cellWidth);
    const std::size_t visibleRows = static_cast<std::size_t>(client.bottom / cellHeight + 3);
    const std::size_t visibleColumns = static_cast<std::size_t>(client.right / cellWidth + 3);
    for (std::size_t row = firstRow;
        row < (std::min)(state.matrix.Rows(), firstRow + visibleRows); ++row)
    {
        RECT header{0, cellHeight + static_cast<LONG>(row) * cellHeight - state.scrollY,
            headerWidth, cellHeight + static_cast<LONG>(row + 1) * cellHeight - state.scrollY};
        const HBRUSH headerBrush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Header);
        FillRect(dc, &header, headerBrush);
        DeleteObject(headerBrush);
        if (state.dragRow && *state.dragRow == row)
        {
            const HBRUSH active = CreateSolidBrush(RGB(72, 108, 150));
            FillRect(dc, &header, active); DeleteObject(active);
        }
        const std::wstring label = L"R" + std::to_wstring(row + 1);
        DrawTextW(dc, label.c_str(), -1, &header, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        for (std::size_t column = firstColumn;
            column < (std::min)(state.matrix.Columns(), firstColumn + visibleColumns); ++column)
        {
            RECT cell{headerWidth + static_cast<LONG>(column) * cellWidth - state.scrollX,
                header.top, headerWidth + static_cast<LONG>(column + 1) * cellWidth - state.scrollX,
                header.bottom};
            Rectangle(dc, cell.left, cell.top, cell.right + 1, cell.bottom + 1);
            const auto value = state.matrix.ValueAt(row, column);
            if (value)
            {
                const std::wstring text = FormatValue(*value);
                InflateRect(&cell, -4, 0);
                DrawTextW(dc, text.c_str(), -1, &cell,
                    DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            }
        }
    }
    for (std::size_t column = firstColumn;
        column < (std::min)(state.matrix.Columns(), firstColumn + visibleColumns); ++column)
    {
        RECT header{headerWidth + static_cast<LONG>(column) * cellWidth - state.scrollX,
            0, headerWidth + static_cast<LONG>(column + 1) * cellWidth - state.scrollX,
            cellHeight};
        const HBRUSH headerBrush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Header);
        FillRect(dc, &header, headerBrush);
        DeleteObject(headerBrush);
        if (state.dragColumn && *state.dragColumn == column)
        {
            const HBRUSH active = CreateSolidBrush(RGB(72, 108, 150));
            FillRect(dc, &header, active); DeleteObject(active);
        }
        const std::wstring label = L"C" + std::to_wstring(column + 1);
        DrawTextW(dc, label.c_str(), -1, &header, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (state.dragTarget)
    {
        const HPEN targetPen = CreatePen(PS_SOLID, 3, RGB(90, 170, 255));
        const HGDIOBJ previousPen = SelectObject(dc, targetPen);
        if (state.dragRow)
        {
            const LONG y = cellHeight + static_cast<LONG>(*state.dragTarget) *
                cellHeight - state.scrollY;
            MoveToEx(dc, 0, y, nullptr); LineTo(dc, client.right, y);
        }
        else if (state.dragColumn)
        {
            const LONG x = headerWidth + static_cast<LONG>(*state.dragTarget) *
                cellWidth - state.scrollX;
            MoveToEx(dc, x, 0, nullptr); LineTo(dc, x, client.bottom);
        }
        SelectObject(dc, previousPen); DeleteObject(targetPen);
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    EndPaint(window, &paint);
}

LRESULT CALLBACK GridProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* state = GridState(window);
    switch (message)
    {
    case WM_NCCREATE:
    {
        auto* created = new GridData;
        created->inputBrush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Input);
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(created));
        return TRUE;
    }
    case kGridSetData:
        if (state)
        {
            const auto* projection = reinterpret_cast<const GridProjection*>(lParam);
            state->matrix = projection && projection->matrix ? *projection->matrix : MatrixData{};
            state->operand = projection ? projection->operand : MatrixOperations::MatrixOperand::A;
            state->role = projection ? projection->role : MatrixEditor::GridRole::Result;
            state->editable = projection && MatrixEditor::IsGridEditable(state->role);
            state->emptyText = projection ? projection->emptyText : std::wstring{};
            state->scrollX = state->scrollY = 0;
            UpdateGridScroll(window, *state);
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_SIZE: if (state) UpdateGridScroll(window, *state); return 0;
    case WM_HSCROLL: ScrollGrid(window, SB_HORZ, wParam); return 0;
    case WM_VSCROLL: ScrollGrid(window, SB_VERT, wParam); return 0;
    case WM_LBUTTONDOWN:
        if (state && state->editable)
        {
            const int headerWidth = GridHeaderWidth(window);
            const int cellWidth = GridCellWidth(window);
            const int cellHeight = GridCellHeight(window);
            const int x = GET_X_LPARAM(lParam) + state->scrollX;
            const int y = GET_Y_LPARAM(lParam) + state->scrollY;
            if (x < headerWidth && y >= cellHeight)
                state->dragRow = static_cast<std::size_t>((y - cellHeight) / cellHeight);
            else if (y < cellHeight && x >= headerWidth)
                state->dragColumn = static_cast<std::size_t>((x - headerWidth) / cellWidth);
            if (state->dragRow || state->dragColumn) SetCapture(window);
            else if (const auto cell = HitCell(window, *state,
                GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)))
            {
                if (state->edit) (void)FinishCellEdit(window, *state);
                BeginCellEdit(window, *state, cell->first, cell->second);
            }
        }
        return 0;
    case WM_MOUSEMOVE:
        if (state && (state->dragRow || state->dragColumn))
        {
            const int headerWidth = GridHeaderWidth(window);
            const int cellWidth = GridCellWidth(window);
            const int cellHeight = GridCellHeight(window);
            const int x = GET_X_LPARAM(lParam) + state->scrollX;
            const int y = GET_Y_LPARAM(lParam) + state->scrollY;
            const std::size_t target = state->dragRow
                ? static_cast<std::size_t>((std::max)(y - cellHeight, 0) / cellHeight)
                : static_cast<std::size_t>((std::max)(x - headerWidth, 0) / cellWidth);
            const std::size_t count = state->dragRow
                ? state->matrix.Rows() : state->matrix.Columns();
            state->dragTarget = target < count
                ? std::optional<std::size_t>{target} : std::nullopt;
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_SETCURSOR:
        if (state && state->editable && LOWORD(lParam) == HTCLIENT)
        {
            POINT point{};
            GetCursorPos(&point); ScreenToClient(window, &point);
            const int x = point.x + state->scrollX;
            const int y = point.y + state->scrollY;
            const bool header = (x < GridHeaderWidth(window) &&
                y >= GridCellHeight(window)) ||
                (y < GridCellHeight(window) && x >= GridHeaderWidth(window));
            SetCursor(LoadCursorW(nullptr,
                MAKEINTRESOURCEW(header ? 32646 : 32513)));
            return TRUE;
        }
        break;
    case WM_LBUTTONUP:
        if (state && (state->dragRow || state->dragColumn))
        {
            const int headerWidth = GridHeaderWidth(window);
            const int cellWidth = GridCellWidth(window);
            const int cellHeight = GridCellHeight(window);
            const int x = GET_X_LPARAM(lParam) + state->scrollX;
            const int y = GET_Y_LPARAM(lParam) + state->scrollY;
            MoveRequest request{state->operand, state->dragRow.has_value(),
                state->dragRow ? *state->dragRow : *state->dragColumn, 0};
            const std::size_t candidate = request.row
                ? static_cast<std::size_t>((std::max)(y - cellHeight, 0) / cellHeight)
                : static_cast<std::size_t>((std::max)(x - headerWidth, 0) / cellWidth);
            const std::size_t count = request.row
                ? state->matrix.Rows() : state->matrix.Columns();
            const auto target = MatrixEditor::ResolveHeaderDragTarget(
                request.from, candidate, count);
            ReleaseCapture();
            state->dragRow.reset(); state->dragColumn.reset();
            state->dragTarget.reset();
            if (target)
            {
                request.to = *target;
                SendMessageW(GetParent(window), kGridMove, 0,
                    reinterpret_cast<LPARAM>(&request));
            }
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (state)
        {
            state->dragRow.reset(); state->dragColumn.reset();
            state->dragTarget.reset();
            InvalidateRect(window, nullptr, FALSE);
        }
        return 0;
    case WM_COMMAND:
        if (state && LOWORD(wParam) == 1 && HIWORD(wParam) == EN_KILLFOCUS)
            (void)FinishCellEdit(window, *state);
        return 0;
    case WM_PAINT: if (state) PaintGrid(window, *state); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CTLCOLOREDIT:
        SetTextColor(reinterpret_cast<HDC>(wParam), Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam), Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(state ? state->inputBrush : nullptr);
    case WM_NCDESTROY:
        if (state && state->inputBrush) DeleteObject(state->inputBrush);
        delete state;
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

HWND Add(HWND window, const wchar_t* cls, int id, DWORD style,
    const wchar_t* text = L"")
{
    if (wcscmp(cls, L"BUTTON") == 0)
    {
        style &= ~(BS_PUSHBUTTON | BS_DEFPUSHBUTTON);
        style |= BS_OWNERDRAW;
    }
    if (wcscmp(cls, L"COMBOBOX") == 0)
        style |= CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
    const DWORD extended = wcscmp(cls, L"EDIT") == 0 || wcscmp(cls, kGridClass) == 0
        ? WS_EX_CLIENTEDGE : 0;
    const HWND control = CreateWindowExW(extended, cls, text,
        WS_CHILD | WS_VISIBLE | style, 0, 0, 1, 1, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    if (control) Workflow::WorkspaceUI::Native::ApplyControl(control);
    return control;
}

void DrawWorkspaceButton(const DRAWITEMSTRUCT& item)
{
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool hovered = (item.itemState & ODS_HOTLIGHT) != 0;
    HBRUSH brush = CreateSolidBrush(pressed ? Workflow::WorkspaceUI::Current::Pressed :
        hovered ? Workflow::WorkspaceUI::Current::Hover :
        Workflow::WorkspaceUI::Current::ControlBackground);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    brush = CreateSolidBrush((item.itemState & ODS_FOCUS) ?
        Workflow::WorkspaceUI::Current::Accent : Workflow::WorkspaceUI::Current::Border);
    FrameRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    wchar_t text[256]{};
    GetWindowTextW(item.hwndItem, text, static_cast<int>(std::size(text)));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, disabled ? Workflow::WorkspaceUI::Current::DisabledText :
        Workflow::WorkspaceUI::Current::Text);
    RECT textRect = item.rcItem;
    DrawTextW(item.hDC, text, -1, &textRect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void DrawWorkspaceCombo(const DRAWITEMSTRUCT& item)
{
    HBRUSH brush = CreateSolidBrush((item.itemState & ODS_SELECTED) != 0 ?
        Workflow::WorkspaceUI::Current::Selected : Workflow::WorkspaceUI::Current::Input);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    if (item.itemID == static_cast<UINT>(-1)) return;
    wchar_t text[256]{};
    SendMessageW(item.hwndItem, CB_GETLBTEXT, item.itemID,
        reinterpret_cast<LPARAM>(text));
    RECT textRect = item.rcItem;
    textRect.left += 7;
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, IsWindowEnabled(item.hwndItem) ?
        Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
    DrawTextW(item.hDC, text, -1, &textRect,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
}

void Layout(HWND window)
{
    auto* state = State(window);
    RECT client{}; GetClientRect(window, &client);
    Workflow::WindowLayoutTransaction layoutTransaction(48);
    const auto MoveWindow = [&](HWND control, int x, int y, int width,
        int height, BOOL) noexcept
    {
        layoutTransaction.Move(control, x, y, width, height);
        return TRUE;
    };
    const int margin = Scale(window, 16), gap = Scale(window, 14);
    const int width = (std::max)(static_cast<int>(client.right) - margin * 2, 300);
    const int symbolWidth = Scale(window, 28);
    const int panelWidth = (std::max)((width - gap * 4 - symbolWidth * 2) / 3,
        Scale(window, 180));
    const int labelHeight = Scale(window, 24);
    MoveWindow(Item(window, Header), margin, Scale(window, 12), width, labelHeight, TRUE);
    MoveWindow(Item(window, Operation), margin, Scale(window, 40), width,
        labelHeight, TRUE);
    const int top = Scale(window, 76);
    const int actionY = client.bottom - Scale(window, 46);
    const int validationLimitY = actionY - Scale(window, 54);
    const int footerReserve = Scale(window, 126);
    const int maximumGridHeight = (std::max)(Scale(window, 86),
        (std::min)(Scale(window, 366), validationLimitY - top - footerReserve));
    std::size_t rows = 0;
    if (state)
    {
        if (state->sourceMode)
        {
            const auto* source = state->store
                ? state->store->FindMatrixSource(state->nodeId) : nullptr;
            if (source) rows = source->matrix.Rows();
        }
        else
        {
            const auto& step = state->projection.step;
            rows = step.inputA.Rows();
            if (step.inputB) rows = (std::max)(rows, step.inputB->Rows());
            if (step.result) rows = (std::max)(rows, step.result->Rows());
        }
    }
    int gridHeight = MatrixEditor::CalculateGridViewport(rows,
        Scale(window, kCellHeight), Scale(window, 86), maximumGridHeight).height;
    if (state && state->sourceMode)
    {
        const int sourceTop = Scale(window, 94);
        const int sourceControlsHeight = Scale(window, 106);
        gridHeight = (std::min)(gridHeight,
            (std::max)(Scale(window, 86),
                validationLimitY - sourceTop - sourceControlsHeight));
    }
    for (int panel = 0; panel < 3; ++panel)
    {
        const int x = margin + panel * (panelWidth + gap * 2 + symbolWidth);
        const int labels[]{ALabel, BLabel, ResultLabel};
        const int grids[]{AGrid, BGrid, ResultGrid};
        const int dimensions[]{ADimensions, BDimensions, ResultDimensions};
        MoveWindow(Item(window, labels[panel]), x, top, panelWidth,
            labelHeight, TRUE);
        MoveWindow(Item(window, grids[panel]), x, top + labelHeight,
            panelWidth, gridHeight, TRUE);
        MoveWindow(Item(window, dimensions[panel]), x,
            top + labelHeight + gridHeight + Scale(window, 5),
            panelWidth, labelHeight, TRUE);
        if (panel == 0)
            MoveWindow(Item(window, MultiplySymbol), x + panelWidth + gap,
                top + labelHeight + gridHeight / 2 - labelHeight / 2,
                symbolWidth, labelHeight, TRUE);
        else if (panel == 1)
            MoveWindow(Item(window, EqualsSymbol), x + panelWidth + gap,
                top + labelHeight + gridHeight / 2 - labelHeight / 2,
                symbolWidth, labelHeight, TRUE);
    }
    const int controlsTop = top + labelHeight * 2 + gridHeight + Scale(window, 10);
    const int bX = margin + panelWidth + gap * 2 + symbolWidth;
    MoveWindow(Item(window, BRowsLabel), bX, controlsTop,
        Scale(window, 46), Scale(window, 26), TRUE);
    MoveWindow(Item(window, BRows), bX + Scale(window, 48), controlsTop,
        Scale(window, 58), Scale(window, 26), TRUE);
    MoveWindow(Item(window, BColumnsLabel), bX + Scale(window, 114), controlsTop,
        Scale(window, 62), Scale(window, 26), TRUE);
    MoveWindow(Item(window, BColumns), bX + Scale(window, 178), controlsTop,
        Scale(window, 58), Scale(window, 26), TRUE);
    MoveWindow(Item(window, ResizeB), bX, controlsTop + Scale(window, 32),
        panelWidth, Scale(window, 28), TRUE);
    const int validationY = (std::min)(validationLimitY,
        controlsTop + Scale(window, 66));
    MoveWindow(Item(window, Validation), margin, validationY,
        width, Scale(window, 40), TRUE);
    const int historyWidth = Scale(window, 150);
    const int actionWidth = Scale(window, 120);
    const int actionGap = Scale(window, 10);
    const int actionGroupWidth = historyWidth + actionWidth * 3 + actionGap * 3;
    const int actionX = client.right / 2 - actionGroupWidth / 2;
    MoveWindow(Item(window, History), actionX, actionY, historyWidth,
        Scale(window, 30), TRUE);
    MoveWindow(Item(window, Previous), actionX + historyWidth + actionGap,
        actionY, actionWidth,
        Scale(window, 30), TRUE);
    MoveWindow(Item(window, Apply), actionX + historyWidth + actionWidth +
        actionGap * 2, actionY,
        actionWidth, Scale(window, 30), TRUE);
    MoveWindow(Item(window, Next), actionX + historyWidth + actionGap +
        (actionWidth + actionGap) * 2,
        actionY, actionWidth, Scale(window, 30), TRUE);
    if (state && state->sourceMode)
    {
        MoveWindow(Item(window, SourceInfo), margin, Scale(window, 40), width,
            labelHeight, TRUE);
        MoveWindow(Item(window, ALabel), margin, Scale(window, 66), width,
            labelHeight, TRUE);
        const int sourceTop = Scale(window, 94);
        MoveWindow(Item(window, AGrid), margin, sourceTop, width, gridHeight, TRUE);
        MoveWindow(Item(window, ADimensions), client.right - margin - Scale(window, 120),
            Scale(window, 66), Scale(window, 120), Scale(window, 24), TRUE);
        const int summaryY = sourceTop + gridHeight + Scale(window, 6);
        MoveWindow(Item(window, SourceEquation), margin, summaryY, width,
            Scale(window, 26), TRUE);
        const int sourceControlsY = summaryY + Scale(window, 32);
        MoveWindow(Item(window, BRowsLabel), margin, sourceControlsY,
            Scale(window, 46), Scale(window, 26), TRUE);
        MoveWindow(Item(window, BRows), margin + Scale(window, 48),
            sourceControlsY, Scale(window, 58), Scale(window, 26), TRUE);
        MoveWindow(Item(window, BColumnsLabel), margin + Scale(window, 116),
            sourceControlsY, Scale(window, 62), Scale(window, 26), TRUE);
        MoveWindow(Item(window, BColumns), margin + Scale(window, 180),
            sourceControlsY, Scale(window, 58), Scale(window, 26), TRUE);
        MoveWindow(Item(window, OptimizeDimensions), margin + Scale(window, 252),
            sourceControlsY, Scale(window, 165), Scale(window, 28), TRUE);
        MoveWindow(Item(window, UseConnectedData), margin + Scale(window, 252),
            sourceControlsY, Scale(window, 165), Scale(window, 28), TRUE);
        MoveWindow(Item(window, SwapDimensions), margin + Scale(window, 427),
            sourceControlsY, Scale(window, 170), Scale(window, 28), TRUE);
        const int suggestionsY = sourceControlsY + Scale(window, 34);
        MoveWindow(Item(window, ShapeSuggestionLabel), margin,
            suggestionsY, Scale(window, 95), Scale(window, 26), TRUE);
        MoveWindow(Item(window, ShapeSuggestionCombo), margin + Scale(window, 101),
            suggestionsY, Scale(window, 145), Scale(window, 180), TRUE);
        MoveWindow(Item(window, ResizeB), margin + Scale(window, 256),
            suggestionsY, Scale(window, 130),
            Scale(window, 28), TRUE);
        MoveWindow(Item(window, BuildMatrix), margin + Scale(window, 396),
            suggestionsY, Scale(window, 130),
            Scale(window, 28), TRUE);
        MoveWindow(Item(window, ImportMatrix), margin + Scale(window, 536),
            suggestionsY, Scale(window, 145),
            Scale(window, 28), TRUE);
    }
    (void)layoutTransaction.Commit();
    InvalidateRect(window, nullptr, FALSE);
}

void ApplyModeVisibility(HWND window)
{
    const auto* state = State(window);
    if (!state) return;
    const int sourceControls[]{Header, ALabel, AGrid, ADimensions,
        BRowsLabel, BRows, BColumnsLabel, BColumns, ResizeB};
    const int operationOnly[]{Operation, BLabel, BGrid,
        BDimensions, ResultLabel, ResultGrid, ResultDimensions, Validation,
        Previous, History, Next, Apply, MultiplySymbol, EqualsSymbol};
    for (int id : sourceControls) ShowWindow(Item(window, id), SW_SHOW);
    for (int id : operationOnly)
        ShowWindow(Item(window, id), state->sourceMode ? SW_HIDE : SW_SHOW);
    for (int id : {SourceInfo, SourceEquation, ShapeSuggestionLabel,
        ShapeSuggestionCombo, OptimizeDimensions, SwapDimensions,
        UseConnectedData, BuildMatrix, ImportMatrix})
        ShowWindow(Item(window, id), state->sourceMode ? SW_SHOW : SW_HIDE);
    if (!state->sourceMode)
    {
        const int visibility = state->projection.bConnected ? SW_HIDE : SW_SHOW;
        for (int id : {BRowsLabel, BRows, BColumnsLabel, BColumns, ResizeB})
            ShowWindow(Item(window, id), visibility);
    }
    ShowWindow(Item(window, ASource), SW_HIDE);
    ShowWindow(Item(window, BSource), SW_HIDE);
}

std::wstring ReplaceTokens(std::wstring text, std::size_t a, std::size_t b)
{
    const auto first = text.find(L"{0}");
    if (first != std::wstring::npos) text.replace(first, 3, std::to_wstring(a));
    const auto second = text.find(L"{1}");
    if (second != std::wstring::npos) text.replace(second, 3, std::to_wstring(b));
    return text;
}

std::wstring ValidationText(const MatrixOperations::MatrixValidation& validation)
{
    using MatrixOperations::MatrixValidationCode;
    switch (validation.code)
    {
    case MatrixValidationCode::Valid: return std::wstring(GetString(UIStringKey::Valid));
    case MatrixValidationCode::MissingA: return std::wstring(GetString(UIStringKey::MissingMatrixA));
    case MatrixValidationCode::MissingB: return std::wstring(GetString(UIStringKey::MissingMatrixB));
    case MatrixValidationCode::DimensionMismatch:
        return ReplaceTokens(std::wstring(GetString(UIStringKey::MatrixDimensionMismatch)),
            validation.aColumns, validation.bRows);
    case MatrixValidationCode::InvalidShape: return std::wstring(GetString(UIStringKey::InvalidMatrixShape));
    case MatrixValidationCode::NonFiniteInput: return std::wstring(GetString(UIStringKey::NonFiniteMatrixInput));
    case MatrixValidationCode::NonFiniteResult: return std::wstring(GetString(UIStringKey::NonFiniteMatrixResult));
    default: return std::wstring(GetString(UIStringKey::UnableToMultiply));
    }
}

std::wstring Dimensions(std::size_t rows, std::size_t columns)
{
    return rows && columns ? std::to_wstring(rows) + L" x " +
        std::to_wstring(columns) : L"--";
}

std::wstring NamedDimensions(std::wstring_view name, std::size_t rows,
    std::size_t columns)
{
    return std::wstring(name) + L": " + Dimensions(rows, columns);
}

std::wstring HeaderStatus(std::wstring_view name, std::wstring_view status)
{
    return std::wstring(name) + L" \u00b7 " + std::wstring(status);
}

std::wstring ShapeText(const MatrixShapeSuggestion& shape)
{
    return std::to_wstring(shape.rows) + L" \u00d7 " +
        std::to_wstring(shape.columns);
}

std::size_t SourceValueCount(const EditorState& editor,
    const Workflow::MatrixSourceNodeState& source)
{
    if (!editor.pendingOneDimensionalImport.empty())
        return editor.pendingOneDimensionalImport.size();
    if (source.mode == Workflow::MatrixSourceMode::ConnectedData &&
        editor.store && editor.runtime)
    {
        const auto connected = Workflow::ResolveConnectedMatrixSource(
            editor.nodeId, *editor.store, *editor.runtime);
        return connected && connected->resource
            ? connected->resource->series.points.size() : 0;
    }
    return source.mode == Workflow::MatrixSourceMode::Imported &&
        source.importedOneDimensional ? source.matrix.ValueCount() : 0;
}

bool UsesShapeSuggestions(const EditorState& editor,
    const Workflow::MatrixSourceNodeState& source)
{
    return !editor.pendingOneDimensionalImport.empty() ||
        source.mode == Workflow::MatrixSourceMode::ConnectedData ||
        (source.mode == Workflow::MatrixSourceMode::Imported &&
            source.importedOneDimensional);
}

void UpdateShapeGuidance(HWND window, EditorState& editor,
    std::size_t valueCount)
{
    std::size_t rows = 0, columns = 0;
    const bool dimensionsPresent = PositiveSize(Item(window, BRows), rows) &&
        PositiveSize(Item(window, BColumns), columns);
    const MatrixShapeEvaluation evaluation = dimensionsPresent
        ? EvaluateMatrixShape(valueCount, rows, columns)
        : MatrixShapeEvaluation{valueCount};
    std::wstring text = std::wstring(GetString(UIStringKey::DataCount)) +
        L": " + std::to_wstring(valueCount) + L" " +
        std::wstring(GetString(UIStringKey::ValuesUnit));
    if (dimensionsPresent)
    {
        text += L"  \u00b7  " + std::to_wstring(rows) + L" \u00d7 " +
            std::to_wstring(columns) + L" = " +
            std::to_wstring(evaluation.capacity) + L" / " +
            std::to_wstring(valueCount);
        if (evaluation.valid)
            text += L"  \u2713  " +
                std::wstring(GetString(UIStringKey::ValidMatrixShape));
        else
            text += L"  \u26a0  " +
                std::wstring(GetString(UIStringKey::ShapeRequiresValues)) +
                L" " + std::to_wstring(evaluation.capacity) + L" " +
                std::wstring(GetString(UIStringKey::ValuesUnit)) + L"; " +
                std::wstring(GetString(UIStringKey::SourceContains)) + L" " +
                std::to_wstring(valueCount) + L" " +
                std::wstring(GetString(UIStringKey::ValuesUnit));
    }
    SetWindowTextW(Item(window, SourceEquation), text.c_str());
    EnableWindow(Item(window, OptimizeDimensions), valueCount > 0 &&
        !editor.shapeSuggestions.empty());
    EnableWindow(Item(window, SwapDimensions), dimensionsPresent);
}

void SetProposedDimensions(HWND window, EditorState& editor,
    std::size_t rows, std::size_t columns, std::size_t valueCount)
{
    editor.proposedRows = rows;
    editor.proposedColumns = columns;
    editor.proposedDimensionsInitialized = rows > 0 && columns > 0;
    SetNumber(Item(window, BRows), rows);
    SetNumber(Item(window, BColumns), columns);
    UpdateShapeGuidance(window, editor, valueCount);
}

void PopulateShapeSuggestions(HWND window, EditorState& editor,
    std::size_t valueCount)
{
    editor.shapeSuggestions = BuildMatrixShapeSuggestions(valueCount);
    const HWND combo = Item(window, ShapeSuggestionCombo);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    std::size_t rows = 0, columns = 0;
    const bool hasCurrent = PositiveSize(Item(window, BRows), rows) &&
        PositiveSize(Item(window, BColumns), columns);
    int selected = -1;
    for (std::size_t index = 0; index < editor.shapeSuggestions.size(); ++index)
    {
        const auto& shape = editor.shapeSuggestions[index];
        const int item = static_cast<int>(SendMessageW(combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(ShapeText(shape).c_str())));
        if (item >= 0)
            SendMessageW(combo, CB_SETITEMDATA, item,
                static_cast<LPARAM>(index));
        if (hasCurrent && shape.rows == rows && shape.columns == columns)
            selected = item;
    }
    if (selected < 0 && !editor.shapeSuggestions.empty()) selected = 0;
    SendMessageW(combo, CB_SETCURSEL, selected, 0);
}

void ApplyStrings(HWND window)
{
    SetWindowTextW(window, GetString(UIStringKey::MatrixEditor).data());
    SetWindowTextW(Item(window, Operation), GetString(UIStringKey::MatrixMultiplication).data());
    SetWindowTextW(Item(window, ALabel), GetString(UIStringKey::InputA).data());
    SetWindowTextW(Item(window, BLabel), GetString(UIStringKey::MatrixB).data());
    SetWindowTextW(Item(window, ResultLabel),
        HeaderStatus(GetString(UIStringKey::Result),
            GetString(UIStringKey::ReadOnly)).c_str());
    SetWindowTextW(Item(window, ResizeB), GetString(UIStringKey::CreateMatrix).data());
    SetWindowTextW(Item(window, BRowsLabel), GetString(UIStringKey::Rows).data());
    SetWindowTextW(Item(window, BColumnsLabel), GetString(UIStringKey::Columns).data());
    SetWindowTextW(Item(window, Previous), GetString(UIStringKey::PreviousStep).data());
    SetWindowTextW(Item(window, Next), GetString(UIStringKey::NextStep).data());
    SetWindowTextW(Item(window, Apply), GetString(UIStringKey::Apply).data());
    SetWindowTextW(Item(window, BuildMatrix), GetString(UIStringKey::BuildMatrix).data());
    SetWindowTextW(Item(window, ImportMatrix), GetString(UIStringKey::ImportMatrix).data());
    SetWindowTextW(Item(window, ShapeSuggestionLabel),
        GetString(UIStringKey::SuggestedShapes).data());
    SetWindowTextW(Item(window, OptimizeDimensions),
        GetString(UIStringKey::OptimizeDimensions).data());
    SetWindowTextW(Item(window, SwapDimensions),
        GetString(UIStringKey::SwapRowsColumns).data());
    SetWindowTextW(Item(window, UseConnectedData),
        GetString(UIStringKey::UseConnectedData).data());
}

void Refresh(HWND window)
{
    auto* state = State(window);
    if (!state || !state->store) return;
    if (state->sourceMode)
    {
        const auto* source = state->store->FindMatrixSource(state->nodeId);
        if (!source) return;
        state->projectedRevision = source->revision;
        SetWindowTextW(Item(window, Header),
            (std::wstring(GetString(UIStringKey::MatrixSource)) + L"  >  " +
                state->nodeName).c_str());
        const auto modeText = !state->pendingOneDimensionalImport.empty()
            ? GetString(UIStringKey::ImportedMatrix)
            : source->mode == Workflow::MatrixSourceMode::Manual
            ? GetString(UIStringKey::ManualMatrix)
            : source->mode == Workflow::MatrixSourceMode::Imported
                ? GetString(UIStringKey::ImportedMatrix)
                : GetString(UIStringKey::ConnectedData);
        SetWindowTextW(Item(window, ALabel), HeaderStatus(
            GetString(UIStringKey::MatrixSource), modeText).c_str());
        const auto connected = state->runtime
            ? Workflow::ResolveConnectedMatrixSource(state->nodeId,
                *state->store, *state->runtime) : std::nullopt;
        state->projectedConnectedResourceId = connected
            ? std::optional<Workflow::ResourceId>{connected->resourceId} : std::nullopt;
        state->projectedConnectedRevision = connected && connected->resource
            ? connected->resource->revision : 0;
        const bool suggestShapes = UsesShapeSuggestions(*state, *source);
        const std::size_t suggestionValueCount = SourceValueCount(*state, *source);
        const std::size_t displayedValueCount = suggestShapes
            ? suggestionValueCount : source->matrix.ValueCount();
        std::wstring authority = std::wstring(GetString(UIStringKey::SourceAuthority)) +
            L": ";
        if (!state->pendingOneDimensionalImport.empty() ||
            source->mode == Workflow::MatrixSourceMode::Imported)
            authority += std::wstring(GetString(UIStringKey::ImportedMatrix)) +
                L"  \u00b7  " + Dimensions(source->matrix.Rows(),
                    source->matrix.Columns());
        else if (source->mode == Workflow::MatrixSourceMode::Manual)
            authority += std::wstring(GetString(UIStringKey::ManualMatrix)) +
                L"  \u00b7  " + Dimensions(source->matrix.Rows(),
                    source->matrix.Columns());
        else if (connected)
        {
            const Workflow::WorkflowNode* node = state->runtime->Graph().FindNode(
                connected->sourceNodeId);
            const std::wstring sourceName = node
                ? std::wstring(node->Name().begin(), node->Name().end()) : L"--";
            authority += std::wstring(GetString(UIStringKey::ConnectedData)) +
                L"  \u00b7  " + sourceName;
        }
        else
            authority += std::wstring(GetString(UIStringKey::ConnectedData)) +
                L"  \u00b7  " +
                std::wstring(GetString(UIStringKey::ConnectedDataMissing));
        SetWindowTextW(Item(window, SourceInfo), authority.c_str());
        std::size_t requestedRows = state->proposedDimensionsInitialized
            ? state->proposedRows : source->reshape.rows
                ? source->reshape.rows : source->matrix.Rows();
        std::size_t requestedColumns = state->proposedDimensionsInitialized
            ? state->proposedColumns : source->reshape.columns
                ? source->reshape.columns : source->matrix.Columns();
        GridProjection grid{&source->matrix,
            MatrixOperations::MatrixOperand::A,
            MatrixEditor::GridRole::MatrixSource,
            std::wstring(GetString(UIStringKey::MissingMatrixA))};
        SendMessageW(Item(window, AGrid), kGridSetData, 0,
            reinterpret_cast<LPARAM>(&grid));
        EnableWindow(Item(window, AGrid),
            source->mode != Workflow::MatrixSourceMode::ConnectedData);
        SetWindowTextW(Item(window, ADimensions),
            NamedDimensions(L"A", source->matrix.Rows(),
                source->matrix.Columns()).c_str());
        if (suggestShapes)
            PopulateShapeSuggestions(window, *state, suggestionValueCount);
        else
        {
            state->shapeSuggestions.clear();
            SendMessageW(Item(window, ShapeSuggestionCombo), CB_RESETCONTENT, 0, 0);
        }
        ShowWindow(Item(window, ShapeSuggestionLabel), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, ShapeSuggestionCombo), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, OptimizeDimensions), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, SwapDimensions), suggestShapes ? SW_SHOW : SW_HIDE);
        if (requestedRows && requestedColumns)
        {
            state->proposedRows = requestedRows;
            state->proposedColumns = requestedColumns;
            state->proposedDimensionsInitialized = true;
            SetNumber(Item(window, BRows), requestedRows);
            SetNumber(Item(window, BColumns), requestedColumns);
        }
        if (suggestShapes)
            UpdateShapeGuidance(window, *state, displayedValueCount);
        else
        {
            SetWindowTextW(Item(window, SourceEquation),
                NamedDimensions(L"A", source->matrix.Rows(),
                    source->matrix.Columns()).c_str());
            EnableWindow(Item(window, OptimizeDimensions), FALSE);
            EnableWindow(Item(window, SwapDimensions), FALSE);
        }
        EnableWindow(Item(window, BuildMatrix),
            !state->pendingOneDimensionalImport.empty() ||
            (source->mode == Workflow::MatrixSourceMode::ConnectedData &&
                connected.has_value()) ||
            (source->mode == Workflow::MatrixSourceMode::Imported &&
                source->importedOneDimensional));
        const bool hasDataConnection = state->runtime &&
            Workflow::HasConnectedMatrixSource(state->nodeId, *state->runtime);
        EnableWindow(Item(window, ImportMatrix), !hasDataConnection);
        const bool canReactivateConnected = hasDataConnection &&
            source->mode != Workflow::MatrixSourceMode::ConnectedData;
        ShowWindow(Item(window, UseConnectedData),
            canReactivateConnected ? SW_SHOW : SW_HIDE);
        if (hasDataConnection)
        {
            authority += L"  \u00b7  " +
                std::wstring(GetString(UIStringKey::DisconnectToImport));
            SetWindowTextW(Item(window, SourceInfo), authority.c_str());
        }
        SetWindowTextW(Item(window, ResizeB), source->mode !=
            Workflow::MatrixSourceMode::Manual
            ? GetString(UIStringKey::UseManualMatrix).data()
            : GetString(UIStringKey::CreateMatrix).data());
        ApplyModeVisibility(window);
        ShowWindow(Item(window, ShapeSuggestionLabel), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, ShapeSuggestionCombo), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, OptimizeDimensions), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, SwapDimensions), suggestShapes ? SW_SHOW : SW_HIDE);
        ShowWindow(Item(window, UseConnectedData),
            canReactivateConnected ? SW_SHOW : SW_HIDE);
        Layout(window);
        return;
    }
    const auto* matrixState = state->store->FindMatrix(state->nodeId);
    if (!matrixState)
    {
        SetWindowTextW(Item(window, Validation), GetString(UIStringKey::MissingMatrixA).data());
        return;
    }
    state->projection = MatrixEditor::Project(*matrixState);
    state->projectedRevision = matrixState->revision;
    SetWindowTextW(Item(window, Header), (L"MATRIX  >  " + state->nodeName).c_str());
    SetWindowTextW(Item(window, ALabel), HeaderStatus(
        GetString(UIStringKey::InputA), state->projection.aConnected
            ? GetString(UIStringKey::Connected) : GetString(UIStringKey::Local)).c_str());
    SetWindowTextW(Item(window, BLabel), HeaderStatus(
        GetString(UIStringKey::MatrixB), state->projection.bConnected
            ? GetString(UIStringKey::Connected) : GetString(UIStringKey::Local)).c_str());
    SetWindowTextW(Item(window, ResultLabel), HeaderStatus(
        GetString(UIStringKey::Result), GetString(UIStringKey::ReadOnly)).c_str());
    const auto& step = state->projection.step;
    GridProjection a{&step.inputA, MatrixOperations::MatrixOperand::A,
        MatrixEditor::GridRole::InputA,
        std::wstring(GetString(UIStringKey::MissingMatrixA))};
    GridProjection b{step.inputB ? &*step.inputB : nullptr,
        MatrixOperations::MatrixOperand::B,
        state->projection.bConnected ? MatrixEditor::GridRole::ConnectedB
            : MatrixEditor::GridRole::LocalB,
        std::wstring(GetString(UIStringKey::MissingMatrixB))};
    GridProjection result{step.result ? &*step.result : nullptr,
        MatrixOperations::MatrixOperand::A, MatrixEditor::GridRole::Result,
        std::wstring(GetString(UIStringKey::UnableToMultiply))};
    SendMessageW(Item(window, AGrid), kGridSetData, 0, reinterpret_cast<LPARAM>(&a));
    SendMessageW(Item(window, BGrid), kGridSetData, 0, reinterpret_cast<LPARAM>(&b));
    SendMessageW(Item(window, ResultGrid), kGridSetData, 0, reinterpret_cast<LPARAM>(&result));
    SetWindowTextW(Item(window, ADimensions), NamedDimensions(L"A",
        step.dimensions.aRows, step.dimensions.aColumns).c_str());
    SetWindowTextW(Item(window, BDimensions), NamedDimensions(L"B",
        step.dimensions.bRows, step.dimensions.bColumns).c_str());
    SetWindowTextW(Item(window, ResultDimensions), step.result ? NamedDimensions(
        L"R", step.dimensions.resultRows, step.dimensions.resultColumns).c_str()
        : L"R: --");
    if (step.inputB)
    {
        SetNumber(Item(window, BRows), step.inputB->Rows());
        SetNumber(Item(window, BColumns), step.inputB->Columns());
    }
    const std::wstring validation = step.validation.IsValid()
        ? L"\u2713 " + NamedDimensions(L"A", step.dimensions.aRows,
            step.dimensions.aColumns) + L"  \u00b7  " +
            NamedDimensions(L"B", step.dimensions.bRows,
                step.dimensions.bColumns) + L"  \u2192  " +
            NamedDimensions(L"R", step.dimensions.resultRows,
                step.dimensions.resultColumns)
        : L"\u26a0 " + std::wstring(GetString(UIStringKey::UnableToMultiply)) +
            L"\r\n" + ValidationText(step.validation);
    SetWindowTextW(Item(window, Validation), validation.c_str());
    SetWindowTextW(Item(window, History), (std::wstring(GetString(UIStringKey::Step)) +
        L" " + std::to_wstring(state->projection.stepIndex + 1) + L" / " +
        std::to_wstring(state->projection.stepCount)).c_str());
    EnableWindow(Item(window, Previous), state->projection.canPrevious);
    EnableWindow(Item(window, Next), state->projection.canNext);
    EnableWindow(Item(window, Apply), state->projection.canApply);
    EnableWindow(Item(window, BRows), !state->projection.bConnected);
    EnableWindow(Item(window, BColumns), !state->projection.bConnected);
    EnableWindow(Item(window, ResizeB), !state->projection.bConnected);
    ApplyModeVisibility(window);
    Layout(window);
}

Workflow::MatrixNodeController Controller(EditorState& state)
{
    return Workflow::MatrixNodeController(state.nodeId, *state.store, *state.runtime);
}

Workflow::MatrixSourceController SourceController(EditorState& state)
{
    return Workflow::MatrixSourceController(
        state.nodeId, *state.store, *state.runtime);
}

bool ImportMatrixFile(HWND window, EditorState& state)
{
    if (state.runtime && Workflow::HasConnectedMatrixSource(
        state.nodeId, *state.runtime)) return false;
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = window;
    dialog.lpstrFile = path;
    dialog.nMaxFile = static_cast<DWORD>(std::size(path));
    dialog.lpstrFilter = L"CSV / TSV / Text\0*.csv;*.tsv;*.txt\0All Files\0*.*\0";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&dialog)) return false;
    std::ifstream input(std::filesystem::path(path), std::ios::binary);
    if (!input) return false;
    const std::string text((std::istreambuf_iterator<char>(input)), {});
    const auto parsed = DataImport::ParseDelimitedText(text);
    if (!parsed.Succeeded()) return false;
    if (parsed.table.rows.empty() || parsed.table.rows.front().empty()) return false;
    const std::size_t sourceRows = parsed.table.rows.size();
    const std::size_t sourceColumns = parsed.table.rows.front().size();
    if (sourceRows == 1 || sourceColumns == 1)
    {
        if (sourceRows > (std::numeric_limits<std::size_t>::max)() / sourceColumns)
            return false;
        const std::size_t count = sourceRows * sourceColumns;
        const MatrixImportResult flattened = BuildMatrixImport(parsed.table,
            std::pair<std::size_t, std::size_t>{1, count});
        if (!flattened.Succeeded()) return false;
        state.pendingOneDimensionalImport = flattened.matrix.Values();
        state.shapeSuggestions = BuildMatrixShapeSuggestions(count);
        if (!state.shapeSuggestions.empty())
        {
            state.proposedRows = state.shapeSuggestions.front().rows;
            state.proposedColumns = state.shapeSuggestions.front().columns;
            state.proposedDimensionsInitialized = true;
            SetNumber(Item(window, BRows), state.proposedRows);
            SetNumber(Item(window, BColumns), state.proposedColumns);
        }
        return true;
    }
    const MatrixImportResult imported = BuildMatrixImport(parsed.table);
    if (!imported.Succeeded() ||
        !SourceController(state).Import(imported.matrix, false)) return false;
    state.pendingOneDimensionalImport.clear();
    state.proposedRows = 0;
    state.proposedColumns = 0;
    state.proposedDimensionsInitialized = false;
    return true;
}

bool BuildProposedSourceMatrix(HWND window, EditorState& editor)
{
    const auto* source = SourceController(editor).State();
    std::size_t rows = 0, columns = 0;
    if (!source || !PositiveSize(Item(window, BRows), rows) ||
        !PositiveSize(Item(window, BColumns), columns)) return false;
    if (!editor.pendingOneDimensionalImport.empty())
    {
        const auto evaluation = EvaluateMatrixShape(
            editor.pendingOneDimensionalImport.size(), rows, columns);
        if (!evaluation.valid) return false;
        const bool committed = SourceController(editor).Import(
            MatrixData(rows, columns, editor.pendingOneDimensionalImport), true);
        if (committed) editor.pendingOneDimensionalImport.clear();
        return committed;
    }
    if (source->mode == Workflow::MatrixSourceMode::Imported &&
        source->importedOneDimensional)
    {
        const auto evaluation = EvaluateMatrixShape(
            source->matrix.ValueCount(), rows, columns);
        return evaluation.valid && SourceController(editor).Import(
            MatrixData(rows, columns, source->matrix.Values()), true);
    }
    return source->mode == Workflow::MatrixSourceMode::ConnectedData &&
        SourceController(editor).BuildConnected(rows, columns);
}

void CreateControls(HWND window)
{
    Add(window, L"STATIC", Header, SS_LEFT);
    Add(window, L"STATIC", Operation, SS_CENTER);
    Add(window, L"STATIC", ALabel, SS_CENTER);
    Add(window, L"STATIC", BLabel, SS_CENTER);
    Add(window, L"STATIC", ResultLabel, SS_CENTER);
    Add(window, L"STATIC", ASource, SS_CENTER);
    Add(window, L"STATIC", BSource, SS_CENTER);
    Add(window, kGridClass, AGrid, WS_HSCROLL | WS_VSCROLL);
    Add(window, kGridClass, BGrid, WS_HSCROLL | WS_VSCROLL);
    Add(window, kGridClass, ResultGrid, WS_HSCROLL | WS_VSCROLL);
    Add(window, L"STATIC", ADimensions, SS_CENTER);
    Add(window, L"STATIC", BDimensions, SS_CENTER);
    Add(window, L"STATIC", ResultDimensions, SS_CENTER);
    Add(window, L"STATIC", BRowsLabel, SS_LEFT);
    Add(window, L"EDIT", BRows, ES_NUMBER | ES_AUTOHSCROLL, L"2");
    Add(window, L"STATIC", BColumnsLabel, SS_LEFT);
    Add(window, L"EDIT", BColumns, ES_NUMBER | ES_AUTOHSCROLL, L"2");
    Add(window, L"BUTTON", ResizeB, BS_PUSHBUTTON);
    Add(window, L"STATIC", SourceInfo, SS_LEFT);
    Add(window, L"STATIC", SourceEquation, SS_LEFT);
    Add(window, L"STATIC", ShapeSuggestionLabel, SS_LEFT);
    Add(window, L"COMBOBOX", ShapeSuggestionCombo,
        CBS_DROPDOWNLIST | WS_VSCROLL);
    Add(window, L"BUTTON", OptimizeDimensions, BS_PUSHBUTTON);
    Add(window, L"BUTTON", SwapDimensions, BS_PUSHBUTTON);
    Add(window, L"BUTTON", UseConnectedData, BS_PUSHBUTTON);
    Add(window, L"BUTTON", BuildMatrix, BS_PUSHBUTTON);
    Add(window, L"BUTTON", ImportMatrix, BS_PUSHBUTTON);
    Add(window, L"STATIC", Validation, SS_CENTER);
    Add(window, L"BUTTON", Previous, BS_PUSHBUTTON);
    Add(window, L"STATIC", History, SS_CENTER);
    Add(window, L"BUTTON", Next, BS_PUSHBUTTON);
    Add(window, L"BUTTON", Apply, BS_DEFPUSHBUTTON);
    Add(window, L"STATIC", MultiplySymbol, SS_CENTER, L"\u00d7");
    Add(window, L"STATIC", EqualsSymbol, SS_CENTER, L"=");
}

LRESULT CALLBACK EditorProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* state = State(window);
    switch (message)
    {
    case WM_NCCREATE:
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }
    case WM_CREATE:
        if (state)
        {
            state->backgroundBrush = CreateSolidBrush(
                Workflow::WorkspaceUI::Current::Background);
            state->inputBrush = CreateSolidBrush(Workflow::WorkspaceUI::Current::Input);
        }
        CreateControls(window); ApplyEditorFont(window); ApplyStrings(window);
        Layout(window); Refresh(window); SetTimer(window, kRevisionTimer, 400, nullptr);
        return 0;
    case WM_SIZE: Layout(window); return 0;
    case WM_GETMINMAXINFO:
    {
        auto* bounds = reinterpret_cast<MINMAXINFO*>(lParam);
        bounds->ptMinTrackSize.x = Scale(window, 820);
        bounds->ptMinTrackSize.y = Scale(window, 560);
        return 0;
    }
    case WM_DPICHANGED:
    {
        const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top,
            suggested->right - suggested->left, suggested->bottom - suggested->top,
            SWP_NOACTIVATE | SWP_NOZORDER);
        ApplyEditorFont(window); Layout(window); return 0;
    }
    case kGridCellCommit:
        if (state)
        {
            const auto* request = reinterpret_cast<const CellCommit*>(lParam);
            const bool changed = request && (state->sourceMode
                ? SourceController(*state).SetCell(request->row,
                    request->column, request->value)
                : Controller(*state).SetCell(request->operand,
                    request->row, request->column, request->value));
            if (changed) Refresh(window);
            else MessageBeep(MB_ICONWARNING);
        }
        return 0;
    case kGridMove:
        if (state)
        {
            const auto* request = reinterpret_cast<const MoveRequest*>(lParam);
            const bool changed = request && (state->sourceMode
                ? (request->row
                    ? SourceController(*state).MoveRow(request->from, request->to)
                    : SourceController(*state).MoveColumn(request->from, request->to))
                : (request->row
                    ? Controller(*state).MoveRow(request->operand, request->from, request->to)
                    : Controller(*state).MoveColumn(request->operand, request->from, request->to)));
            if (changed) Refresh(window); else MessageBeep(MB_ICONWARNING);
        }
        return 0;
    case WM_COMMAND:
        if (!state) break;
        if (LOWORD(wParam) == ShapeSuggestionCombo &&
            HIWORD(wParam) == CBN_SELCHANGE)
        {
            const LRESULT selected = SendMessageW(Item(window, ShapeSuggestionCombo),
                CB_GETCURSEL, 0, 0);
            if (selected != CB_ERR)
            {
                const LRESULT itemData = SendMessageW(Item(window,
                    ShapeSuggestionCombo), CB_GETITEMDATA, selected, 0);
                std::size_t rows = 0, columns = 0;
                if (itemData != CB_ERR && ApplyMatrixShapeSuggestion(
                    state->shapeSuggestions, static_cast<std::size_t>(itemData),
                    rows, columns))
                {
                    SetNumber(Item(window, BRows), rows);
                    SetNumber(Item(window, BColumns), columns);
                    state->proposedRows = rows;
                    state->proposedColumns = columns;
                    state->proposedDimensionsInitialized = true;
                    const auto* source = SourceController(*state).State();
                    if (source) UpdateShapeGuidance(window, *state,
                        SourceValueCount(*state, *source));
                }
            }
            return 0;
        }
        if ((LOWORD(wParam) == BRows || LOWORD(wParam) == BColumns) &&
            HIWORD(wParam) == EN_CHANGE && state->sourceMode)
        {
            const auto* source = SourceController(*state).State();
            std::size_t rows = 0, columns = 0;
            if (PositiveSize(Item(window, BRows), rows) &&
                PositiveSize(Item(window, BColumns), columns))
            {
                state->proposedRows = rows;
                state->proposedColumns = columns;
                state->proposedDimensionsInitialized = true;
            }
            if (source && UsesShapeSuggestions(*state, *source))
                UpdateShapeGuidance(window, *state,
                    SourceValueCount(*state, *source));
            return 0;
        }
        if (HIWORD(wParam) != BN_CLICKED) break;
        switch (LOWORD(wParam))
        {
        case OptimizeDimensions:
        {
            std::size_t rows = 0, columns = 0;
            const auto* source = SourceController(*state).State();
            if (source && OptimizeMatrixDimensions(state->shapeSuggestions,
                rows, columns))
                SetProposedDimensions(window, *state, rows, columns,
                    SourceValueCount(*state, *source));
            else MessageBeep(MB_ICONWARNING);
            return 0;
        }
        case SwapDimensions:
        {
            std::size_t rows = 0, columns = 0;
            const auto* source = SourceController(*state).State();
            if (source && PositiveSize(Item(window, BRows), rows) &&
                PositiveSize(Item(window, BColumns), columns) &&
                SwapMatrixDimensions(rows, columns))
                SetProposedDimensions(window, *state, rows, columns,
                    SourceValueCount(*state, *source));
            else MessageBeep(MB_ICONWARNING);
            return 0;
        }
        case UseConnectedData:
            if (state->sourceMode && SourceController(*state).ActivateConnectedData())
            {
                state->proposedDimensionsInitialized = false;
                Refresh(window);
            }
            else MessageBeep(MB_ICONWARNING);
            return 0;
        case ResizeB:
        {
            std::size_t rows = 0, columns = 0;
            if (PositiveSize(Item(window, BRows), rows) &&
                PositiveSize(Item(window, BColumns), columns) &&
                (state->sourceMode
                    ? (SourceController(*state).State()->mode !=
                            Workflow::MatrixSourceMode::Manual
                        ? SourceController(*state).SwitchToManual(rows, columns)
                        : SourceController(*state).Resize(rows, columns))
                    : Controller(*state).ResizeLocalB(rows, columns))) Refresh(window);
            else MessageBeep(MB_ICONWARNING);
            return 0;
        }
        case BuildMatrix:
            if (state->sourceMode && BuildProposedSourceMatrix(window, *state))
                Refresh(window);
            else MessageBeep(MB_ICONWARNING);
            return 0;
        case ImportMatrix:
            if (state->sourceMode && ImportMatrixFile(window, *state)) Refresh(window);
            else MessageBeep(MB_ICONWARNING);
            return 0;
        case Previous: if (Controller(*state).Previous()) Refresh(window); return 0;
        case Next: if (Controller(*state).Next()) Refresh(window); return 0;
        case Apply:
        {
            const bool history = BeginWorkflowHostedMutation("Apply Matrix editor");
            if (Controller(*state).Apply())
            {
                if (state->commitCallback)
                    state->commitCallback(state->nodeId, state->callbackContext);
                if (history) (void)CommitWorkflowHostedMutation();
                Refresh(window);
            }
            else if (history) CancelWorkflowHostedMutation();
            return 0;
        }
        }
        break;
    case WM_ACTIVATE:
        if (state && LOWORD(wParam) != WA_INACTIVE)
        {
            const std::uint64_t revision = state->sourceMode
                ? (state->store->FindMatrixSource(state->nodeId)
                    ? state->store->FindMatrixSource(state->nodeId)->revision : 0)
                : (state->store->FindMatrix(state->nodeId)
                    ? state->store->FindMatrix(state->nodeId)->revision : 0);
            if (revision != state->projectedRevision) Refresh(window);
        }
        return 0;
    case WM_TIMER:
        if (state && wParam == kRevisionTimer)
        {
            const std::uint64_t revision = state->sourceMode
                ? (state->store->FindMatrixSource(state->nodeId)
                    ? state->store->FindMatrixSource(state->nodeId)->revision : 0)
                : (state->store->FindMatrix(state->nodeId)
                    ? state->store->FindMatrix(state->nodeId)->revision : 0);
            bool sourceChanged = false;
            if (state->sourceMode && state->store && state->runtime)
            {
                const auto connected = Workflow::ResolveConnectedMatrixSource(
                    state->nodeId, *state->store, *state->runtime);
                const std::optional<Workflow::ResourceId> resourceId = connected
                    ? std::optional<Workflow::ResourceId>{connected->resourceId}
                    : std::nullopt;
                const std::uint64_t sourceRevision = connected && connected->resource
                    ? connected->resource->revision : 0;
                sourceChanged = resourceId != state->projectedConnectedResourceId ||
                    sourceRevision != state->projectedConnectedRevision;
            }
            if (revision != state->projectedRevision || sourceChanged) Refresh(window);
        }
        return 0;
    case WM_DRAWITEM:
        if (const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam))
        {
            if (item->CtlType == ODT_BUTTON)
            {
                DrawWorkspaceButton(*item);
                return TRUE;
            }
            if (item->CtlType == ODT_COMBOBOX)
            {
                DrawWorkspaceCombo(*item);
                return TRUE;
            }
        }
        break;
    case WM_MEASUREITEM:
        if (auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            item && item->CtlType == ODT_COMBOBOX)
        {
            item->itemHeight = static_cast<UINT>(Scale(window, 22));
            return TRUE;
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        SetBkMode(reinterpret_cast<HDC>(wParam), TRANSPARENT);
        SetTextColor(reinterpret_cast<HDC>(wParam),
            IsWindowEnabled(reinterpret_cast<HWND>(lParam)) ?
                Workflow::WorkspaceUI::Current::Text :
                Workflow::WorkspaceUI::Current::DisabledText);
        SetBkColor(reinterpret_cast<HDC>(wParam), Workflow::WorkspaceUI::Current::Background);
        return reinterpret_cast<LRESULT>(state ? state->backgroundBrush : nullptr);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(reinterpret_cast<HDC>(wParam), Workflow::WorkspaceUI::Current::Text);
        SetBkColor(reinterpret_cast<HDC>(wParam), Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(state ? state->inputBrush : nullptr);
    case WM_ERASEBKGND:
    {
        RECT client{}; GetClientRect(window, &client);
        FillRect(reinterpret_cast<HDC>(wParam), &client,
            state && state->backgroundBrush ? state->backgroundBrush :
                GetSysColorBrush(COLOR_WINDOW));
        return 1;
    }
    case WM_CLOSE: ShowWindow(window, SW_HIDE); return 0;
    case WM_NCDESTROY:
        KillTimer(window, kRevisionTimer);
        if (state)
        {
            if (state->font) DeleteObject(state->font);
            if (state->backgroundBrush) DeleteObject(state->backgroundBrush);
            if (state->inputBrush) DeleteObject(state->inputBrush);
            delete state;
        }
        SetWindowLongPtrW(window, GWLP_USERDATA, 0);
        if (g_window == window) g_window = nullptr;
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

void RegisterClasses()
{
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW grid{}; grid.lpfnWndProc = GridProc; grid.hInstance = instance;
    grid.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); grid.lpszClassName = kGridClass;
    grid.style = CS_DBLCLKS; RegisterClassW(&grid);
    WNDCLASSW editor{}; editor.lpfnWndProc = EditorProc; editor.hInstance = instance;
    editor.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); editor.lpszClassName = kEditorClass;
    RegisterClassW(&editor);
}
}

void ShowMatrixEditorImpl(HWND owner, const RECT* hostedBounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName, MatrixEditorCommitCallback commitCallback,
    void* callbackContext)
{
    if (!context.activeNodeId || context.activeNodeKind != Workflow::NodeKind::Matrix)
        return;
    RegisterClasses();
    const bool hosted = hostedBounds != nullptr;
    if (g_window)
    {
        const auto* existing = State(g_window);
        if (!existing || existing->hosted != hosted ||
            (hosted && GetParent(g_window) != owner))
        {
            DestroyWindow(g_window);
            g_window = nullptr;
        }
    }
    if (g_window)
    {
        auto* state = State(g_window);
        if (state)
        {
            state->store = &store; state->runtime = &runtime;
            state->nodeId = *context.activeNodeId; state->nodeName = nodeName;
            state->hosted = hosted;
            state->commitCallback = commitCallback;
            state->callbackContext = callbackContext;
            state->sourceMode = store.FindMatrixSource(*context.activeNodeId) != nullptr;
            state->pendingOneDimensionalImport.clear();
            state->shapeSuggestions.clear();
            state->proposedRows = 0;
            state->proposedColumns = 0;
            state->proposedDimensionsInitialized = false;
            ApplyStrings(g_window); Refresh(g_window);
        }
    }
    else
    {
        auto state = std::make_unique<EditorState>();
        state->store = &store; state->runtime = &runtime;
        state->nodeId = *context.activeNodeId; state->nodeName = nodeName;
        state->sourceMode = store.FindMatrixSource(*context.activeNodeId) != nullptr;
        state->hosted = hosted;
        state->commitCallback = commitCallback;
        state->callbackContext = callbackContext;
        const DWORD extended = hosted ? WS_EX_CONTROLPARENT :
            WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT;
        const DWORD style = hosted
            ? WS_CHILD | WS_CLIPCHILDREN | WS_TABSTOP
            : WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
        const int x = hosted ? hostedBounds->left : CW_USEDEFAULT;
        const int y = hosted ? hostedBounds->top : CW_USEDEFAULT;
        const int width = hosted ? (std::max)(hostedBounds->right - hostedBounds->left, 1L) : 1120;
        const int height = hosted ? (std::max)(hostedBounds->bottom - hostedBounds->top, 1L) : 680;
        g_window = CreateWindowExW(extended,
            kEditorClass, GetString(UIStringKey::MatrixEditor).data(),
            style, x, y, width, height, owner, nullptr,
            GetModuleHandleW(nullptr), state.get());
        if (g_window) state.release();
    }
    if (!g_window) return;
    ShowWindow(g_window, SW_SHOW);
    if (hosted) InstallWorkflowHostedShortcutForwarding(g_window);
    if (!hosted) SetForegroundWindow(g_window);
}

void ShowMatrixEditor(HWND owner, const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName, MatrixEditorCommitCallback commitCallback,
    void* callbackContext)
{
    ShowMatrixEditorImpl(owner, nullptr, context, store, runtime, nodeName,
        commitCallback, callbackContext);
}

void ShowMatrixEditorHosted(HWND parent, const RECT& bounds,
    const Workflow::WorkflowEditorContext& context,
    Workflow::WorkflowInstanceStore& store, Workflow::WorkflowRuntime& runtime,
    std::wstring_view nodeName, MatrixEditorCommitCallback commitCallback,
    void* callbackContext)
{
    ShowMatrixEditorImpl(parent, &bounds, context, store, runtime, nodeName,
        commitCallback, callbackContext);
}

void SetMatrixEditorHostedBounds(const RECT& bounds)
{
    if (!g_window) return;
    const auto* state = State(g_window);
    if (!state || !state->hosted) return;
    MoveWindow(g_window, bounds.left, bounds.top,
        (std::max)(bounds.right - bounds.left, 1L),
        (std::max)(bounds.bottom - bounds.top, 1L), TRUE);
}

void HideMatrixEditor() { if (g_window) ShowWindow(g_window, SW_HIDE); }
void SynchronizeMatrixEditor() { if (g_window) Refresh(g_window); }
void RelocalizeMatrixEditor()
{
    if (g_window) { ApplyStrings(g_window); Refresh(g_window); }
}
void CloseMatrixEditor() { if (g_window) DestroyWindow(g_window); g_window = nullptr; }
bool IsMatrixEditorOpen() noexcept { return g_window && IsWindow(g_window); }
