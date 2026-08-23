#include "FunctionEditorWindow.h"

#include "FunctionEditorCore.h"
#include "FunctionEditorLayout.h"
#include "FunctionExpression.h"
#include "UIStrings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <commctrl.h>
#include <memory>
#include <vector>

namespace
{
constexpr wchar_t kClassName[] = L"DataVisualizationFunctionEditor";
enum ControlId
{
    Mode = kFunctionEditorLocalControlIdBase, Expression, BranchList, BranchEnabled,
    BranchExpression, HasLower, Lower, LowerInclusive,
    HasUpper, Upper, UpperInclusive, AddBranch,
    RemoveBranch, MoveUp, MoveDown, OutputEnabled,
    OutputHasMin, OutputMin, OutputMinInclusive,
    OutputHasMax, OutputMax, OutputMaxInclusive,
    Status, ApplyEditing, Close, ModeLabel,
    MathPadLabel, SpecialConstantsLabel, ModeDescription,
    MathFirst = kFunctionEditorLocalControlIdBase + 100,
    ContextNumber = kFunctionEditorLocalControlIdBase + 170, Coefficient, Exponent
};
static_assert(Exponent < kFunctionEditorLocalControlIdEnd);

struct EditorWindowState
{
    FunctionEditorDocument document;
    FunctionEditorApplyCallback callback = nullptr;
    void* context = nullptr;
    std::size_t selectedBranch = 0;
    HFONT font = nullptr;
    bool initialized = false;
};

HWND g_window = nullptr;

unsigned WindowDpi(HWND window)
{
    const UINT dpi = GetDpiForWindow(window);
    return dpi == 0 ? USER_DEFAULT_SCREEN_DPI : dpi;
}

HWND Item(HWND window, int id) { return GetDlgItem(window, id); }

std::wstring Text(HWND control)
{
    const int length = GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>((std::max)(length, 0)) + 1, L'\0');
    const int copied = GetWindowTextW(control, value.data(), length + 1);
    value.resize(static_cast<std::size_t>((std::max)(copied, 0))); return value;
}

bool Number(HWND control, double& value)
{
    const std::wstring text = Text(control); wchar_t* end = nullptr;
    value = std::wcstod(text.c_str(), &end);
    return end != text.c_str() && *end == L'\0' && std::isfinite(value);
}

void SetNumber(HWND control, double value)
{
    wchar_t buffer[48]{}; swprintf_s(buffer, L"%.12g", value);
    SetWindowTextW(control, buffer);
}

HWND Add(HWND window, const wchar_t* cls, int id, DWORD style,
    const wchar_t* text = L"")
{
    const HWND control = CreateWindowExW(wcscmp(cls, L"EDIT") == 0 ?
        WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | WS_VISIBLE | style,
        0, 0, 1, 1, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE)), nullptr);
    if (control != nullptr) SendMessageW(control, WM_SETFONT,
        reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return control;
}

void SetCheck(HWND window, int id, bool checked)
{ SendMessageW(Item(window, id), BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0); }
bool Checked(HWND window, int id)
{ return SendMessageW(Item(window, id), BM_GETCHECK, 0, 0) == BST_CHECKED; }

EditorWindowState* State(HWND window)
{ return reinterpret_cast<EditorWindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA)); }

void ApplyEditorFont(HWND window)
{
    auto* state = State(window);
    if (state == nullptr) return;
    NONCLIENTMETRICSW metrics{sizeof(metrics)};
    if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(metrics),
        &metrics, 0, WindowDpi(window))) return;
    HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
    if (font == nullptr) return;
    EnumChildWindows(window, [](HWND child, LPARAM parameter) -> BOOL
    {
        SendMessageW(child, WM_SETFONT, static_cast<WPARAM>(parameter), TRUE);
        return TRUE;
    }, reinterpret_cast<LPARAM>(font));
    if (state->font != nullptr) DeleteObject(state->font);
    state->font = font;
}

void SaveCurrentBranch(HWND window)
{
    auto* state = State(window);
    if (!state || state->selectedBranch >= state->document.piecewise.branches.size()) return;
    auto& branch = state->document.piecewise.branches[state->selectedBranch];
    branch.enabled = Checked(window, BranchEnabled);
    branch.expression = Text(Item(window, BranchExpression));
    branch.domain.hasLowerBound = Checked(window, HasLower);
    Number(Item(window, Lower), branch.domain.lowerBound);
    branch.domain.lowerInclusive = Checked(window, LowerInclusive);
    branch.domain.hasUpperBound = Checked(window, HasUpper);
    Number(Item(window, Upper), branch.domain.upperBound);
    branch.domain.upperInclusive = Checked(window, UpperInclusive);
}

void LoadCurrentBranch(HWND window)
{
    auto* state = State(window);
    const bool valid = state && state->selectedBranch < state->document.piecewise.branches.size();
    for (const int id : {BranchEnabled, BranchExpression, HasLower, Lower,
        LowerInclusive, HasUpper, Upper, UpperInclusive, RemoveBranch, MoveUp, MoveDown})
        EnableWindow(Item(window, id), valid);
    if (!valid) return;
    const auto& branch = state->document.piecewise.branches[state->selectedBranch];
    SetCheck(window, BranchEnabled, branch.enabled);
    SetWindowTextW(Item(window, BranchExpression), branch.expression.c_str());
    SetCheck(window, HasLower, branch.domain.hasLowerBound);
    SetNumber(Item(window, Lower), branch.domain.lowerBound);
    SetCheck(window, LowerInclusive, branch.domain.lowerInclusive);
    SetCheck(window, HasUpper, branch.domain.hasUpperBound);
    SetNumber(Item(window, Upper), branch.domain.upperBound);
    SetCheck(window, UpperInclusive, branch.domain.upperInclusive);
    EnableWindow(Item(window, Lower), branch.domain.hasLowerBound);
    EnableWindow(Item(window, LowerInclusive), branch.domain.hasLowerBound);
    EnableWindow(Item(window, Upper), branch.domain.hasUpperBound);
    EnableWindow(Item(window, UpperInclusive), branch.domain.hasUpperBound);
}

void RefreshBranchList(HWND window)
{
    auto* state = State(window); if (!state) return;
    SendMessageW(Item(window, BranchList), LB_RESETCONTENT, 0, 0);
    for (std::size_t index = 0; index < state->document.piecewise.branches.size(); ++index)
    {
        const auto& branch = state->document.piecewise.branches[index];
        const std::wstring row = std::to_wstring(index + 1) + L". " +
            branch.expression + L"   " + FormatFunctionDomain(branch.domain);
        SendMessageW(Item(window, BranchList), LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(row.c_str()));
    }
    if (!state->document.piecewise.branches.empty())
    {
        state->selectedBranch = (std::min)(state->selectedBranch,
            state->document.piecewise.branches.size() - 1);
        SendMessageW(Item(window, BranchList), LB_SETCURSEL,
            state->selectedBranch, 0);
    }
    LoadCurrentBranch(window);
}

void LoadDocument(HWND window)
{
    auto* state = State(window); if (!state) return;
    SendMessageW(Item(window, Mode), CB_SETCURSEL,
        state->document.inputMode == FunctionInputMode::Piecewise ? 1 : 0, 0);
    SetWindowTextW(Item(window, Expression), state->document.expression.c_str());
    SetCheck(window, OutputEnabled, state->document.outputRange.enabled);
    SetCheck(window, OutputHasMin, state->document.outputRange.hasMinimum);
    SetNumber(Item(window, OutputMin), state->document.outputRange.minimum);
    SetCheck(window, OutputMinInclusive, state->document.outputRange.minimumInclusive);
    SetCheck(window, OutputHasMax, state->document.outputRange.hasMaximum);
    SetNumber(Item(window, OutputMax), state->document.outputRange.maximum);
    SetCheck(window, OutputMaxInclusive, state->document.outputRange.maximumInclusive);
    RefreshBranchList(window);
}

void UpdateOutputRangeControls(HWND window)
{
    const bool enabled = Checked(window, OutputEnabled);
    for (const int id : {OutputHasMin, OutputHasMax}) EnableWindow(Item(window,id),enabled);
    EnableWindow(Item(window,OutputMin),enabled&&Checked(window,OutputHasMin));
    EnableWindow(Item(window,OutputMinInclusive),enabled&&Checked(window,OutputHasMin));
    EnableWindow(Item(window,OutputMax),enabled&&Checked(window,OutputHasMax));
    EnableWindow(Item(window,OutputMaxInclusive),enabled&&Checked(window,OutputHasMax));
}

void SetStatus(HWND window, const std::wstring& text)
{ SetWindowTextW(Item(window, Status), text.c_str()); }

bool CollectDocument(HWND window, FunctionEditorDocument& document)
{
    auto* state = State(window); if (!state) return false;
    SaveCurrentBranch(window);
    document = state->document;
    document.inputMode = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0) == 1 ?
        FunctionInputMode::Piecewise : FunctionInputMode::Expression;
    document.expression = Text(Item(window, Expression));
    document.outputRange.enabled = Checked(window, OutputEnabled);
    document.outputRange.hasMinimum = Checked(window, OutputHasMin);
    document.outputRange.minimumInclusive = Checked(window, OutputMinInclusive);
    document.outputRange.hasMaximum = Checked(window, OutputHasMax);
    document.outputRange.maximumInclusive = Checked(window, OutputMaxInclusive);
    if ((document.outputRange.enabled && document.outputRange.hasMinimum &&
            !Number(Item(window, OutputMin), document.outputRange.minimum)) ||
        (document.outputRange.enabled && document.outputRange.hasMaximum &&
            !Number(Item(window, OutputMax), document.outputRange.maximum)))
    { SetStatus(window, GetString(UIStringKey::InvalidOutputRange).data()); return false; }
    if (document.inputMode == FunctionInputMode::Expression)
    {
        const auto parsed = FunctionExpression::ParseExpression(document.expression);
        if (!parsed.valid)
        {
            SetStatus(window, std::wstring(GetString(UIStringKey::InvalidExpression)) +
                L" (" + std::to_wstring(parsed.errorPosition) + L")"); return false;
        }
        PiecewiseFunctionDefinition single{{{true, document.expression, {}}}};
        if (!ValidatePiecewiseDefinition(single, document.outputRange).valid)
        { SetStatus(window, GetString(UIStringKey::InvalidOutputRange).data()); return false; }
    }
    else
    {
        const auto result = ValidatePiecewiseDefinition(document.piecewise,
            document.outputRange);
        if (!result.valid)
        {
            const UIStringKey key = result.error == PiecewiseValidationError::OverlappingDomain ?
                UIStringKey::OverlappingDomain : result.error == PiecewiseValidationError::InvalidDomain ?
                UIStringKey::InvalidDomain : result.error == PiecewiseValidationError::InvalidOutputRange ?
                UIStringKey::InvalidOutputRange : UIStringKey::InvalidPiecewiseFunction;
            std::wstring detail = std::wstring(GetString(key)) + L" (" +
                std::wstring(GetString(UIStringKey::Branch)) + L" " +
                std::to_wstring(result.branchIndex + 1);
            if (result.error == PiecewiseValidationError::InvalidExpression)
                detail += L", " + std::wstring(GetString(UIStringKey::Position)) +
                    L" " + std::to_wstring(result.expressionErrorPosition);
            detail += L")";
            SetStatus(window, detail); return false;
        }
    }
    return true;
}

void ApplyMath(HWND window, const MathPadAction& action)
{
    auto* state = State(window); if (!state) return;
    const bool piecewise = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0) == 1;
    const HWND edit = piecewise ? Item(window, BranchExpression) : Item(window, Expression);
    DWORD start = 0, end = 0; SendMessageW(edit, EM_GETSEL,
        reinterpret_cast<WPARAM>(&start), reinterpret_cast<LPARAM>(&end));
    const std::wstring current = Text(edit);
    const auto result = ApplyMathPadAction(current, start, end, action);
    const std::size_t suffixLength = current.size() - (std::min<std::size_t>)(end,
        current.size());
    const std::size_t replacementLength = result.text.size() -
        (std::min<std::size_t>)(start, current.size()) - suffixLength;
    const std::wstring replacement = result.text.substr(start, replacementLength);
    SendMessageW(edit, EM_SETSEL, start, end);
    SendMessageW(edit, EM_REPLACESEL, TRUE,
        reinterpret_cast<LPARAM>(replacement.c_str()));
    SendMessageW(edit, EM_SETSEL, result.selectionStart, result.selectionEnd);
    SetFocus(edit);
}

void PublishExpressionDraft(HWND window)
{
    auto* state = State(window); if (!state || !state->initialized) return;
    state->document.inputMode = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0) == 1 ?
        FunctionInputMode::Piecewise : FunctionInputMode::Expression;
    if (state->document.inputMode == FunctionInputMode::Expression)
        state->document.expression = Text(Item(window, Expression));
    else
    {
        SaveCurrentBranch(window);
    }
    if (state->callback) state->callback(state->document, state->context);
}

void LayoutFunctionEditor(HWND window);

void UpdateModeVisibility(HWND window)
{
    const bool piecewise = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0) == 1;
    SetWindowTextW(Item(window, ModeDescription), GetString(piecewise ?
        UIStringKey::PiecewiseModeDescription :
        UIStringKey::ExpressionModeDescription).data());
    LayoutFunctionEditor(window);
}

int ControlIdForLayoutItem(FunctionEditorLayoutItem item)
{
    const int value = static_cast<int>(item);
    const int mathFirst = static_cast<int>(FunctionEditorLayoutItem::MathButtonFirst);
    const int specialConstants = static_cast<int>(FunctionEditorLayoutItem::SpecialConstantsLabel);
    if (value >= mathFirst && value < specialConstants)
        return MathFirst + value - mathFirst;
    switch (item)
    {
    case FunctionEditorLayoutItem::ModeLabel: return ModeLabel;
    case FunctionEditorLayoutItem::Mode: return Mode;
    case FunctionEditorLayoutItem::ModeDescription: return ModeDescription;
    case FunctionEditorLayoutItem::Expression: return Expression;
    case FunctionEditorLayoutItem::BranchList: return BranchList;
    case FunctionEditorLayoutItem::BranchEnabled: return BranchEnabled;
    case FunctionEditorLayoutItem::BranchExpression: return BranchExpression;
    case FunctionEditorLayoutItem::HasLower: return HasLower;
    case FunctionEditorLayoutItem::Lower: return Lower;
    case FunctionEditorLayoutItem::LowerInclusive: return LowerInclusive;
    case FunctionEditorLayoutItem::HasUpper: return HasUpper;
    case FunctionEditorLayoutItem::Upper: return Upper;
    case FunctionEditorLayoutItem::UpperInclusive: return UpperInclusive;
    case FunctionEditorLayoutItem::AddBranch: return AddBranch;
    case FunctionEditorLayoutItem::RemoveBranch: return RemoveBranch;
    case FunctionEditorLayoutItem::MoveUp: return MoveUp;
    case FunctionEditorLayoutItem::MoveDown: return MoveDown;
    case FunctionEditorLayoutItem::MathPadLabel: return MathPadLabel;
    case FunctionEditorLayoutItem::SpecialConstantsLabel: return SpecialConstantsLabel;
    case FunctionEditorLayoutItem::ContextNumber: return ContextNumber;
    case FunctionEditorLayoutItem::Coefficient: return Coefficient;
    case FunctionEditorLayoutItem::Exponent: return Exponent;
    case FunctionEditorLayoutItem::OutputEnabled: return OutputEnabled;
    case FunctionEditorLayoutItem::OutputHasMin: return OutputHasMin;
    case FunctionEditorLayoutItem::OutputMin: return OutputMin;
    case FunctionEditorLayoutItem::OutputMinInclusive: return OutputMinInclusive;
    case FunctionEditorLayoutItem::OutputHasMax: return OutputHasMax;
    case FunctionEditorLayoutItem::OutputMax: return OutputMax;
    case FunctionEditorLayoutItem::OutputMaxInclusive: return OutputMaxInclusive;
    case FunctionEditorLayoutItem::Status: return Status;
    case FunctionEditorLayoutItem::ApplyEditing: return ApplyEditing;
    case FunctionEditorLayoutItem::Close: return Close;
    default: return 0;
    }
}

int WrappedLineCount(HWND window, int controlId, int width)
{
    const HWND control = Item(window, controlId);
    if (control == nullptr || width <= 0) return 1;
    const std::wstring text = Text(control);
    HDC dc = GetDC(window);
    if (dc == nullptr) return 1;
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0));
    HGDIOBJ oldFont = nullptr;
    if (font != nullptr) oldFont = SelectObject(dc, font);
    RECT measured{0, 0, width, 0};
    DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &measured,
        DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    if (oldFont != nullptr) SelectObject(dc, oldFont);
    ReleaseDC(window, dc);
    const int textHeight = (std::max)(static_cast<int>(metrics.tmHeight), 1);
    return (std::max)(1, (static_cast<int>(measured.bottom) + textHeight - 1) /
        textHeight);
}

#ifdef _DEBUG
void ReportLayoutFailure(int id, const wchar_t* reason,
    const FunctionEditorLayoutRect& expected, const RECT& actual,
    const RECT& client, unsigned dpi, bool piecewise, HWND parent)
{
    wchar_t message[512]{};
    swprintf_s(message,
        L"[FUNCTION_EDITOR_LAYOUT_INVALID] id=%d reason=%s expected=%d,%d,%d,%d actual=%ld,%ld,%ld,%ld client=%ld,%ld dpi=%u mode=%s parent=%p\n",
        id, reason, expected.x, expected.y, expected.width, expected.height,
        actual.left, actual.top, actual.right - actual.left,
        actual.bottom - actual.top, client.right, client.bottom, dpi,
        piecewise ? L"Piecewise" : L"Expression", parent);
    OutputDebugStringW(message);
}

RECT ActualClientRect(HWND window, HWND control)
{
    RECT actual{};
    GetWindowRect(control, &actual);
    MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&actual), 2);
    return actual;
}
#endif

void LayoutFunctionEditor(HWND window)
{
    RECT client{};
    GetClientRect(window, &client);
    const unsigned dpi = WindowDpi(window);
    const bool piecewise = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0) == 1;
    FunctionEditorLayoutInput input;
    input.clientWidth = client.right;
    input.clientHeight = client.bottom;
    input.dpi = dpi;
    input.mode = piecewise ? FunctionEditorLayoutMode::Piecewise :
        FunctionEditorLayoutMode::Expression;
    const auto preliminary = CalculateFunctionEditorLayout(input);
    const int measuredWidth = preliminary.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::ModeDescription)].width;
    input.modeDescriptionLines = WrappedLineCount(window, ModeDescription,
        measuredWidth);
    input.specialConstantsLines = WrappedLineCount(window, SpecialConstantsLabel,
        measuredWidth);
    const auto layout = CalculateFunctionEditorLayout(input);
    for (std::size_t index = 0; index < layout.items.size(); ++index)
    {
        const auto item = static_cast<FunctionEditorLayoutItem>(index);
        const int id = ControlIdForLayoutItem(item);
        if (id == 0) continue;
        const HWND control = Item(window, id);
        if (control == nullptr) continue;
        const auto& rect = layout.items[index];
        ShowWindow(control, rect.visible ? SW_SHOWNA : SW_HIDE);
        if (rect.visible)
            SetWindowPos(control, nullptr,
                rect.x, rect.y, rect.width, rect.height,
                SWP_NOACTIVATE | SWP_NOZORDER);
#ifdef _DEBUG
        if (rect.visible)
        {
            const RECT actual = ActualClientRect(window, control);
            const int tolerance = 2;
            if (GetParent(control) != window)
                ReportLayoutFailure(id, L"invalid-parent", rect, actual, client,
                    dpi, piecewise, GetParent(control));
            if (actual.right <= actual.left || actual.bottom <= actual.top)
                ReportLayoutFailure(id, L"non-positive-size", rect, actual, client,
                    dpi, piecewise, GetParent(control));
            if (actual.left < 0 || actual.top < 0 || actual.right > client.right ||
                actual.bottom > client.bottom)
                ReportLayoutFailure(id, L"outside-client", rect, actual, client,
                    dpi, piecewise, GetParent(control));
            if (std::abs(actual.left - rect.x) > tolerance ||
                std::abs(actual.top - rect.y) > tolerance ||
                std::abs((actual.right - actual.left) - rect.width) > tolerance ||
                std::abs((actual.bottom - actual.top) - rect.height) > tolerance)
                ReportLayoutFailure(id, L"expected-actual-mismatch", rect, actual,
                    client, dpi, piecewise, GetParent(control));
        }
#endif
    }
#ifdef _DEBUG
    const auto overlaps = [](const FunctionEditorLayoutRect& first,
        const FunctionEditorLayoutRect& second)
    {
        return first.x < second.x + second.width &&
            second.x < first.x + first.width &&
            first.y < second.y + second.height &&
            second.y < first.y + first.height;
    };
    for (std::size_t first = 0; first < layout.items.size(); ++first)
    {
        if (first == static_cast<std::size_t>(FunctionEditorLayoutItem::Mode) ||
            !layout.items[first].visible) continue;
        for (std::size_t second = first + 1; second < layout.items.size(); ++second)
        {
            if (second == static_cast<std::size_t>(FunctionEditorLayoutItem::Mode) ||
                !layout.items[second].visible) continue;
            if (overlaps(layout.items[first], layout.items[second]))
            {
                const int id = ControlIdForLayoutItem(
                    static_cast<FunctionEditorLayoutItem>(second));
                const HWND control = Item(window, id);
                const RECT actual = control != nullptr ? ActualClientRect(window, control) : RECT{};
                ReportLayoutFailure(id, L"unexpected-overlap", layout.items[second],
                    actual, client, dpi, piecewise,
                    control != nullptr ? GetParent(control) : nullptr);
            }
        }
    }
#endif
}

struct PadButton { const wchar_t* label; MathPadActionKind kind; const wchar_t* token; };
constexpr PadButton kPad[] = {
    {L"7",MathPadActionKind::InsertToken,L"7"},{L"8",MathPadActionKind::InsertToken,L"8"},{L"9",MathPadActionKind::InsertToken,L"9"},{L"/",MathPadActionKind::InsertOperator,L"/"},{L"sin",MathPadActionKind::InsertFunction,L"sin"},{L"asin",MathPadActionKind::InsertFunction,L"asin"},
    {L"4",MathPadActionKind::InsertToken,L"4"},{L"5",MathPadActionKind::InsertToken,L"5"},{L"6",MathPadActionKind::InsertToken,L"6"},{L"*",MathPadActionKind::InsertOperator,L"*"},{L"cos",MathPadActionKind::InsertFunction,L"cos"},{L"acos",MathPadActionKind::InsertFunction,L"acos"},
    {L"1",MathPadActionKind::InsertToken,L"1"},{L"2",MathPadActionKind::InsertToken,L"2"},{L"3",MathPadActionKind::InsertToken,L"3"},{L"-",MathPadActionKind::InsertOperator,L"-"},{L"tan",MathPadActionKind::InsertFunction,L"tan"},{L"atan",MathPadActionKind::InsertFunction,L"atan"},
    {L"0",MathPadActionKind::InsertToken,L"0"},{L".",MathPadActionKind::InsertToken,L"."},{L"x",MathPadActionKind::InsertToken,L"x"},{L"+",MathPadActionKind::InsertOperator,L"+"},{L"sqrt",MathPadActionKind::InsertFunction,L"sqrt"},{L"abs",MathPadActionKind::InsertFunction,L"abs"},
    {L"(",MathPadActionKind::InsertToken,L"("},{L")",MathPadActionKind::InsertToken,L")"},{L"^",MathPadActionKind::InsertOperator,L"^"},{L"( )",MathPadActionKind::WrapParentheses,L""},{L"exp",MathPadActionKind::Exponential,L""},{L"ln",MathPadActionKind::InsertFunction,L"ln"},
    {L"\u03c0",MathPadActionKind::InsertConstant,L"\u03c0"},{L"e",MathPadActionKind::InsertConstant,L"e"},{L"x^2",MathPadActionKind::Square,L""},{L"x^3",MathPadActionKind::Cube,L""},{L"a/b",MathPadActionKind::Fraction,L""},{L"log",MathPadActionKind::InsertFunction,L"log"},
    {L"[ ]",MathPadActionKind::WrapBrackets,L""},{L"{ }",MathPadActionKind::WrapBraces,L""},{L"Smart",MathPadActionKind::SmartGroup,L""}
};

LRESULT CALLBACK ExpressionEditSubclass(HWND edit, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_CHAR && (wParam == L'(' || wParam == L')' ||
        wParam == L'[' || wParam == L']' || wParam == L'{' || wParam == L'}'))
    {
        DWORD start = 0, end = 0;
        SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&start),
            reinterpret_cast<LPARAM>(&end));
        const std::wstring current = Text(edit);
        const auto action = BuildDelimiterKeyEdit(current, start, end,
            static_cast<wchar_t>(wParam));
        if (action.handled)
        {
            if (action.edit.text != current)
            {
                const std::size_t suffix = current.size() -
                    (std::min<std::size_t>)(end, current.size());
                const std::size_t length = action.edit.text.size() -
                    (std::min<std::size_t>)(start, current.size()) - suffix;
                const std::wstring replacement = action.edit.text.substr(start, length);
                SendMessageW(edit, EM_SETSEL, start, end);
                SendMessageW(edit, EM_REPLACESEL, TRUE,
                    reinterpret_cast<LPARAM>(replacement.c_str()));
            }
            SendMessageW(edit, EM_SETSEL, action.edit.selectionStart,
                action.edit.selectionEnd);
            return 0;
        }
    }
    if (message == WM_NCDESTROY)
        RemoveWindowSubclass(edit, ExpressionEditSubclass, 1);
    return DefSubclassProc(edit, message, wParam, lParam);
}

void Localize(HWND window)
{
    const LRESULT previousMode = SendMessageW(Item(window, Mode), CB_GETCURSEL, 0, 0);
    SetWindowTextW(window, GetString(UIStringKey::FunctionEditor).data());
    SetWindowTextW(Item(window, ModeLabel), GetString(UIStringKey::FunctionEditor).data());
    SetWindowTextW(Item(window, MathPadLabel), GetString(UIStringKey::MathPad).data());
    SetWindowTextW(Item(window, SpecialConstantsLabel), GetString(UIStringKey::SpecialConstants).data());
    SendMessageW(Item(window, Mode), CB_RESETCONTENT, 0, 0);
    for (const auto key : {UIStringKey::ExpressionMode, UIStringKey::PiecewiseMode})
        SendMessageW(Item(window, Mode), CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(key).data()));
    if (previousMode == 0 || previousMode == 1)
        SendMessageW(Item(window, Mode), CB_SETCURSEL, previousMode, 0);
    SetWindowTextW(Item(window, BranchEnabled), GetString(UIStringKey::Enabled).data());
    SetWindowTextW(Item(window, HasLower), GetString(UIStringKey::LowerBound).data());
    SetWindowTextW(Item(window, LowerInclusive), GetString(UIStringKey::Inclusive).data());
    SetWindowTextW(Item(window, HasUpper), GetString(UIStringKey::UpperBound).data());
    SetWindowTextW(Item(window, UpperInclusive), GetString(UIStringKey::Inclusive).data());
    SetWindowTextW(Item(window, AddBranch), GetString(UIStringKey::AddBranch).data());
    SetWindowTextW(Item(window, RemoveBranch), GetString(UIStringKey::RemoveBranch).data());
    SetWindowTextW(Item(window, MoveUp), GetString(UIStringKey::MoveUp).data());
    SetWindowTextW(Item(window, MoveDown), GetString(UIStringKey::MoveDown).data());
    SetWindowTextW(Item(window, OutputEnabled), GetString(UIStringKey::OutputRange).data());
    SetWindowTextW(Item(window, OutputHasMin), GetString(UIStringKey::Minimum).data());
    SetWindowTextW(Item(window, OutputMinInclusive), GetString(UIStringKey::Inclusive).data());
    SetWindowTextW(Item(window, OutputHasMax), GetString(UIStringKey::Maximum).data());
    SetWindowTextW(Item(window, OutputMaxInclusive), GetString(UIStringKey::Inclusive).data());
    SetWindowTextW(Item(window, ApplyEditing), GetString(UIStringKey::ApplyToEditingState).data());
    SetWindowTextW(Item(window, Close), GetString(UIStringKey::Close).data());
    SetWindowTextW(Item(window, Coefficient), GetString(UIStringKey::Coefficient).data());
    SetWindowTextW(Item(window, Exponent), GetString(UIStringKey::Exponent).data());
    SetWindowTextW(Item(window, MathFirst + static_cast<int>(std::size(kPad)) - 1),
        GetString(UIStringKey::SmartGroup).data());
}

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        Add(window,L"STATIC",ModeLabel,0);
        Add(window,L"COMBOBOX",Mode,CBS_DROPDOWNLIST|WS_TABSTOP);
        Add(window,L"STATIC",ModeDescription,SS_LEFT);
        Add(window,L"EDIT",Expression,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"LISTBOX",BranchList,LBS_NOTIFY|WS_TABSTOP|WS_BORDER);
        Add(window,L"BUTTON",BranchEnabled,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",BranchExpression,ES_AUTOHSCROLL|WS_TABSTOP);
        SetWindowSubclass(Item(window, Expression), ExpressionEditSubclass, 1, 0);
        SetWindowSubclass(Item(window, BranchExpression), ExpressionEditSubclass, 1, 0);
        Add(window,L"BUTTON",HasLower,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",Lower,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"BUTTON",LowerInclusive,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"BUTTON",HasUpper,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",Upper,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"BUTTON",UpperInclusive,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"BUTTON",AddBranch,WS_TABSTOP);
        Add(window,L"BUTTON",RemoveBranch,WS_TABSTOP);
        Add(window,L"BUTTON",MoveUp,WS_TABSTOP);
        Add(window,L"BUTTON",MoveDown,WS_TABSTOP);
        Add(window,L"STATIC",MathPadLabel,0);
        for (std::size_t index=0; index<std::size(kPad); ++index)
            Add(window,L"BUTTON",MathFirst+static_cast<int>(index),WS_TABSTOP,
                kPad[index].label);
        Add(window,L"STATIC",SpecialConstantsLabel,SS_LEFT);
        Add(window,L"EDIT",ContextNumber,ES_AUTOHSCROLL|WS_TABSTOP,L"2");
        Add(window,L"BUTTON",Coefficient,WS_TABSTOP);
        Add(window,L"BUTTON",Exponent,WS_TABSTOP);
        Add(window,L"BUTTON",OutputEnabled,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"BUTTON",OutputHasMin,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",OutputMin,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"BUTTON",OutputMinInclusive,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"BUTTON",OutputHasMax,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",OutputMax,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"BUTTON",OutputMaxInclusive,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"STATIC",Status,SS_LEFT);
        Add(window,L"BUTTON",ApplyEditing,WS_TABSTOP);
        Add(window,L"BUTTON",Close,WS_TABSTOP);
        ApplyEditorFont(window);
        Localize(window); LoadDocument(window); UpdateModeVisibility(window);
        UpdateOutputRangeControls(window);
        LayoutFunctionEditor(window); State(window)->initialized = true; return 0;
    }
    case WM_GETMINMAXINFO:
    {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        FunctionEditorLayoutInput measurement{800, 600, WindowDpi(window),
            FunctionEditorLayoutMode::Expression, 2, 2};
        if (Item(window, ModeDescription) != nullptr)
        {
            const auto preliminary = CalculateFunctionEditorLayout(measurement);
            const int width = preliminary.items[static_cast<std::size_t>(
                FunctionEditorLayoutItem::ModeDescription)].width;
            measurement.modeDescriptionLines = WrappedLineCount(window,
                ModeDescription, width);
            measurement.specialConstantsLines = WrappedLineCount(window,
                SpecialConstantsLabel, width);
        }
        const auto expressionMinimum = CalculateFunctionEditorLayout(measurement);
        measurement.mode = FunctionEditorLayoutMode::Piecewise;
        const auto piecewiseMinimum = CalculateFunctionEditorLayout(measurement);
        RECT windowRect{}, clientRect{};
        GetWindowRect(window, &windowRect); GetClientRect(window, &clientRect);
        info->ptMinTrackSize.x = (std::max)(expressionMinimum.minimumClientWidth,
            piecewiseMinimum.minimumClientWidth) +
            (windowRect.right - windowRect.left) - clientRect.right;
        info->ptMinTrackSize.y = (std::max)(expressionMinimum.minimumClientHeight,
            piecewiseMinimum.minimumClientHeight) +
            (windowRect.bottom - windowRect.top) - clientRect.bottom;
        return 0;
    }
    case WM_SIZE: LayoutFunctionEditor(window); return 0;
    case WM_DPICHANGED:
    {
        const auto* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(window, nullptr, suggested->left, suggested->top,
            suggested->right - suggested->left,
            suggested->bottom - suggested->top,
            SWP_NOACTIVATE | SWP_NOZORDER);
        ApplyEditorFont(window);
        LayoutFunctionEditor(window);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT paint{}; HDC dc=BeginPaint(window,&paint);
        FillRect(dc,&paint.rcPaint,GetSysColorBrush(COLOR_BTNFACE)); EndPaint(window,&paint); return 0;
    }
    case WM_COMMAND:
    {
        const int id=LOWORD(wParam), notification=HIWORD(wParam); auto* state=State(window);
        if (id==Close) { DestroyWindow(window); return 0; }
        if (id==Mode && notification==CBN_SELCHANGE)
        { UpdateModeVisibility(window); PublishExpressionDraft(window); return 0; }
        if ((id==Expression||id==BranchExpression) && notification==EN_CHANGE &&
            state!=nullptr && state->initialized)
        { PublishExpressionDraft(window); return 0; }
        if (id==BranchList && notification==LBN_SELCHANGE)
        {
            SaveCurrentBranch(window); const LRESULT selected=SendMessageW(Item(window,BranchList),LB_GETCURSEL,0,0);
            if (selected!=LB_ERR) state->selectedBranch=static_cast<std::size_t>(selected);
            LoadCurrentBranch(window); return 0;
        }
        if (id==AddBranch)
        {
            SaveCurrentBranch(window); if(state->document.piecewise.branches.size()<kMaximumPiecewiseBranches)
            { state->document.piecewise.branches.push_back({}); state->selectedBranch=state->document.piecewise.branches.size()-1; RefreshBranchList(window); }
            return 0;
        }
        if (id==RemoveBranch && state->selectedBranch<state->document.piecewise.branches.size())
        { state->document.piecewise.branches.erase(state->document.piecewise.branches.begin()+state->selectedBranch); RefreshBranchList(window); return 0; }
        if ((id==MoveUp||id==MoveDown) && state->selectedBranch<state->document.piecewise.branches.size())
        {
            SaveCurrentBranch(window); const std::size_t other=id==MoveUp ? (state->selectedBranch==0?0:state->selectedBranch-1) :
                (std::min)(state->selectedBranch+1,state->document.piecewise.branches.size()-1);
            if(other!=state->selectedBranch){std::swap(state->document.piecewise.branches[other],state->document.piecewise.branches[state->selectedBranch]);state->selectedBranch=other;RefreshBranchList(window);} return 0;
        }
        if (id==HasLower||id==HasUpper) { EnableWindow(Item(window,id==HasLower?Lower:Upper),Checked(window,id)); EnableWindow(Item(window,id==HasLower?LowerInclusive:UpperInclusive),Checked(window,id)); return 0; }
        if (id==OutputEnabled||id==OutputHasMin||id==OutputHasMax)
        { UpdateOutputRangeControls(window); return 0; }
        if (id>=MathFirst && id<MathFirst+static_cast<int>(std::size(kPad)))
        { const auto& pad=kPad[id-MathFirst]; ApplyMath(window,{pad.kind,pad.token}); PublishExpressionDraft(window); return 0; }
        if (id==Coefficient||id==Exponent)
        { ApplyMath(window,{id==Coefficient?MathPadActionKind::Coefficient:MathPadActionKind::Exponent,Text(Item(window,ContextNumber))}); PublishExpressionDraft(window); return 0; }
        if (id==ApplyEditing)
        {
            FunctionEditorDocument document;
            if(CollectDocument(window,document)){state->document=document;if(state->callback)state->callback(document,state->context);SetStatus(window,GetString(UIStringKey::Applied).data());RefreshBranchList(window);} return 0;
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(window); return 0;
    case WM_NCDESTROY:
    { auto* state = State(window); if (state != nullptr && state->font != nullptr)
        DeleteObject(state->font); delete state; SetWindowLongPtrW(window,GWLP_USERDATA,0); g_window=nullptr; return 0; }
    }
    return DefWindowProcW(window,message,wParam,lParam);
}
}

void ShowFunctionEditor(HWND owner, const FunctionEditorDocument& document,
    FunctionEditorApplyCallback callback, void* context)
{
    if (g_window != nullptr && IsWindow(g_window))
    { SynchronizeFunctionEditor(document); ShowWindow(g_window,SW_SHOW); SetForegroundWindow(g_window); return; }
    const HINSTANCE instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
    WNDCLASSW cls{}; cls.lpfnWndProc=WndProc; cls.hInstance=instance;
    cls.lpszClassName=kClassName; cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    cls.hbrBackground=nullptr; RegisterClassW(&cls);
    auto* state=new EditorWindowState{document,callback,context};
    const unsigned dpi = WindowDpi(owner);
    g_window=CreateWindowExW(WS_EX_CONTROLPARENT|WS_EX_TOOLWINDOW,kClassName,L"",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_THICKFRAME,
        CW_USEDEFAULT,CW_USEDEFAULT,
        MulDiv(760, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI),
        MulDiv(620, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI),
        owner,nullptr,instance,state);
    if(g_window==nullptr){delete state;return;}
    ShowWindow(g_window,SW_SHOW); UpdateWindow(g_window);
}

void SynchronizeFunctionEditor(const FunctionEditorDocument& document)
{
    if(g_window==nullptr||!IsWindow(g_window))return;
    if(auto* state=State(g_window)){state->initialized=false;state->document=document;state->selectedBranch=0;Localize(g_window);LoadDocument(g_window);UpdateModeVisibility(g_window);UpdateOutputRangeControls(g_window);state->initialized=true;}
}

bool IsFunctionEditorOpen() noexcept { return g_window!=nullptr&&IsWindow(g_window); }

void RelocalizeFunctionEditor()
{
    if (g_window != nullptr && IsWindow(g_window))
    { Localize(g_window); UpdateModeVisibility(g_window); }
}

void CloseFunctionEditor()
{
    if (g_window != nullptr && IsWindow(g_window)) DestroyWindow(g_window);
}
