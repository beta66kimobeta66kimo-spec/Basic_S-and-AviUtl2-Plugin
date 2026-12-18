#include "Workflow/WorkspaceAppearance.h"
#include "FunctionEditorWindow.h"

#include "FunctionEditorCore.h"
#include "FunctionEditorLayout.h"
#include "FunctionExpression.h"
#include "MathematicalRelation.h"
#include "MathPresentation.h"
#include "UIStrings.h"
#include "Workflow/WorkflowWorkspaceUI.h"
#include "Workflow/WorkflowWin32Layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cwchar>
#include <commctrl.h>
#include <windowsx.h>
#include <memory>
#include <vector>

namespace
{
constexpr wchar_t kClassName[] = L"DataVisualizationFunctionEditor";
constexpr wchar_t kMathGroupClassName[] = L"DataVisualizationMathBraceGroup";
constexpr UINT kCommitContextualEditMessage = WM_APP + 0x373;
constexpr UINT kCancelContextualEditMessage = WM_APP + 0x374;
enum ControlId
{
    Mode = kFunctionEditorLocalControlIdBase, Expression, BranchList, BranchEnabled,
    BranchExpression, BranchCondition, HasLower, Lower, LowerInclusive,
    HasUpper, Upper, UpperInclusive, AddBranch,
    RemoveBranch, MoveUp, MoveDown, OutputEnabled,
    OutputHasMin, OutputMin, OutputMinInclusive,
    OutputHasMax, OutputMax, OutputMaxInclusive,
    Status, ApplyEditing, Close, ModeLabel,
    MathPadLabel, SpecialConstantsLabel, ModeDescription,
    MathFirst = kFunctionEditorLocalControlIdBase + 100,
    ContextNumber = kFunctionEditorLocalControlIdBase + 170, Coefficient, Exponent,
    MathPresentation
};
static_assert(Exponent < kFunctionEditorLocalControlIdEnd);

struct EditorWindowState
{
    enum class EditingRegion { None, Expression, Condition };
    struct SystemDraft { std::uint64_t id = 0; std::wstring source; };
    FunctionEditorDocument document;
    FunctionEditorApplyCallback callback = nullptr;
    void* context = nullptr;
    std::size_t selectedBranch = 0;
    std::vector<SystemDraft> systemDrafts;
    std::vector<std::wstring> piecewiseConditionDrafts;
    Mathematics::MathBraceGroupLayout braceLayout;
    EditingRegion editingRegion = EditingRegion::None;
    std::wstring editingOriginalText;
    bool changingContextFocus = false;
    bool statusError = false;
    bool adjustingSize = false;
    bool definitionOnly = false;
    HFONT font = nullptr;
    HBRUSH backgroundBrush = nullptr;
    HBRUSH panelBrush = nullptr;
    HBRUSH inputBrush = nullptr;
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
    if (wcscmp(cls, L"COMBOBOX") == 0)
        style |= CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
    if (wcscmp(cls, L"BUTTON") == 0 &&
        (style & BS_TYPEMASK) != BS_AUTOCHECKBOX)
        style = (style & ~BS_TYPEMASK) | BS_OWNERDRAW;
    const HWND control = CreateWindowExW(wcscmp(cls, L"EDIT") == 0 ?
        WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | WS_VISIBLE | style,
        0, 0, 1, 1, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window, GWLP_HINSTANCE)), nullptr);
    if (control != nullptr) Workflow::WorkspaceUI::Native::ApplyControl(control);
    return control;
}

void SetCheck(HWND window, int id, bool checked)
{ SendMessageW(Item(window, id), BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0); }
bool Checked(HWND window, int id)
{ return SendMessageW(Item(window, id), BM_GETCHECK, 0, 0) == BST_CHECKED; }

EditorWindowState* State(HWND window)
{ return reinterpret_cast<EditorWindowState*>(GetWindowLongPtrW(window, GWLP_USERDATA)); }

void SaveCurrentBranch(HWND window);
void LayoutFunctionEditor(HWND window);

FunctionInputMode SelectedMode(HWND window)
{
    const LRESULT selected = SendMessageW(Item(window, Mode),
        CB_GETCURSEL, 0, 0);
    return selected == 1 ? FunctionInputMode::Piecewise : selected == 2 ?
        FunctionInputMode::RelationSystem : FunctionInputMode::Expression;
}

void ResetSystemDrafts(EditorWindowState& state)
{
    state.systemDrafts.clear();
    state.systemDrafts.reserve(state.document.relationSystem.relations.size());
    for (const auto& entry : state.document.relationSystem.relations)
        state.systemDrafts.push_back({entry.id,
            entry.relation.sourceRepresentation});
}

void ResetPiecewiseDrafts(EditorWindowState& state)
{
    NormalizePiecewiseBranchIds(state.document.piecewise);
    state.piecewiseConditionDrafts.clear();
    state.piecewiseConditionDrafts.reserve(
        state.document.piecewise.branches.size());
    for (const auto& branch : state.document.piecewise.branches)
        state.piecewiseConditionDrafts.push_back(
            FormatFunctionDomainCondition(branch.domain));
}

void UpdateMathPresentation(HWND window)
{
    auto* state = State(window);
    if (!state) return;
    Mathematics::MathPresentationTree presentation;
    const auto mode = SelectedMode(window);
    if (mode == FunctionInputMode::Expression)
    {
        const auto parsed = Mathematics::ParseMathematicalRelation(Text(Item(window,
            Expression)));
        if (parsed.valid) presentation = Mathematics::BuildMathPresentation(parsed.relation);
    }
    else if (mode == FunctionInputMode::Piecewise)
    {
        SaveCurrentBranch(window);
        const auto parsed = Mathematics::BuildPiecewiseMathematicalRelation(
            state->document.piecewise, state->document.outputRange);
        if (parsed.valid) presentation = Mathematics::BuildMathPresentation(parsed.relation);
    }
    else
    {
        if (state->selectedBranch < state->systemDrafts.size())
            state->systemDrafts[state->selectedBranch].source = Text(Item(window,
                BranchExpression));
        Mathematics::RelationSystem candidate;
        for (std::size_t index = 0; index < state->systemDrafts.size(); ++index)
        {
            auto parsed = Mathematics::ParseMathematicalRelation(
                state->systemDrafts[index].source);
            if (!parsed.valid) continue;
            const std::uint64_t id = state->systemDrafts[index].id;
            candidate.relations.emplace_back(id == 0 ? index + 1 : id,
                std::move(parsed.relation));
        }
        presentation = Mathematics::BuildMathPresentation(candidate);
    }
    const std::wstring text = presentation.valid ?
        Mathematics::FlattenMathPresentation(presentation.root) : L"\u2014";
    SetWindowTextW(Item(window, MathPresentation), text.c_str());
}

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
    if (state && SelectedMode(window) == FunctionInputMode::RelationSystem)
    {
        if (state->selectedBranch < state->systemDrafts.size())
            state->systemDrafts[state->selectedBranch].source = Text(Item(window,
                BranchExpression));
        return;
    }
    if (!state || state->selectedBranch >= state->document.piecewise.branches.size()) return;
    auto& branch = state->document.piecewise.branches[state->selectedBranch];
    branch.enabled = Checked(window, BranchEnabled);
    branch.expression = Text(Item(window, BranchExpression));
    if (state->selectedBranch < state->piecewiseConditionDrafts.size())
    {
        auto& draft = state->piecewiseConditionDrafts[state->selectedBranch];
        draft = Text(Item(window, BranchCondition));
        FunctionDomain parsed;
        if (ParseFunctionDomainCondition(draft, parsed))
        {
            branch.domain = parsed;
            draft = FormatFunctionDomainCondition(parsed);
        }
    }
}

void LoadCurrentBranch(HWND window)
{
    auto* state = State(window);
    const bool system = state && SelectedMode(window) ==
        FunctionInputMode::RelationSystem;
    const bool valid = state && state->selectedBranch < (system ?
        state->systemDrafts.size() : state->document.piecewise.branches.size());
    for (const int id : {BranchEnabled, BranchExpression, BranchCondition,
        RemoveBranch, MoveUp, MoveDown})
        EnableWindow(Item(window, id), valid);
    if (!valid) return;
    if (system)
    {
        SetWindowTextW(Item(window, BranchExpression),
            state->systemDrafts[state->selectedBranch].source.c_str());
        EnableWindow(Item(window, RemoveBranch), state->systemDrafts.size() > 2);
        return;
    }
    const auto& branch = state->document.piecewise.branches[state->selectedBranch];
    SetCheck(window, BranchEnabled, branch.enabled);
    SetWindowTextW(Item(window, BranchExpression), branch.expression.c_str());
    if (state->selectedBranch < state->piecewiseConditionDrafts.size())
        SetWindowTextW(Item(window, BranchCondition),
            state->piecewiseConditionDrafts[state->selectedBranch].c_str());
    EnableWindow(Item(window, RemoveBranch),
        state->document.piecewise.branches.size() > 1);
}

void RefreshBranchListLegacy(HWND window)
{
    auto* state = State(window); if (!state) return;
    SendMessageW(Item(window, BranchList), LB_RESETCONTENT, 0, 0);
    const bool system = SelectedMode(window) == FunctionInputMode::RelationSystem;
    const std::size_t count = system ? state->systemDrafts.size() :
        state->document.piecewise.branches.size();
    for (std::size_t index = 0; index < count; ++index)
    {
        const std::wstring row = system ?
            (index == 0 ? L"⎧  " : index + 1 == count ? L"⎩  " : L"⎪  ") +
                state->systemDrafts[index].source :
            (index == 0 ? L"y = ⎧  " : index + 1 == count ? L"    ⎩  " :
                L"    ⎪  ") + state->document.piecewise.branches[index].expression +
                L"    " + FormatFunctionDomain(
                    state->document.piecewise.branches[index].domain);
        SendMessageW(Item(window, BranchList), LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(row.c_str()));
    }
    if (count != 0)
    {
        state->selectedBranch = (std::min)(state->selectedBranch,
            count - 1);
        SendMessageW(Item(window, BranchList), LB_SETCURSEL,
            state->selectedBranch, 0);
    }
    LoadCurrentBranch(window);
    UpdateMathPresentation(window);
}

void RefreshBranchList(HWND window)
{
    auto* state = State(window); if (!state) return;
    const bool system = SelectedMode(window) == FunctionInputMode::RelationSystem;
    const std::size_t count = system ? state->systemDrafts.size() :
        state->document.piecewise.branches.size();
    if (count != 0)
        state->selectedBranch = (std::min)(state->selectedBranch, count - 1);
    else state->selectedBranch = 0;
    LoadCurrentBranch(window);
    UpdateMathPresentation(window);
    InvalidateRect(Item(window, BranchList), nullptr, TRUE);
    LayoutFunctionEditor(window);
}

std::wstring NaturalRelationText(std::wstring_view source,
    bool expressionOnly)
{
    const auto parsed = Mathematics::ParseMathematicalRelation(source);
    if (!parsed.valid) return std::wstring(source);
    const auto presentation = Mathematics::BuildMathPresentation(parsed.relation);
    if (!presentation.valid) return std::wstring(source);
    std::wstring formatted = Mathematics::FlattenMathPresentation(
        presentation.root);
    if (expressionOnly)
    {
        const std::size_t relation = formatted.find(L" = ");
        if (relation != std::wstring::npos) formatted.erase(0, relation + 3);
    }
    return formatted;
}

void DrawBrace(HDC dc, const Mathematics::MathPresentationRect& bounds)
{
    if (bounds.Height() < 4 || bounds.Width() < 3) return;
    const int xRight = bounds.right - 2;
    const int xLeft = bounds.left + 2;
    const int xMiddle = bounds.left + bounds.Width() / 2;
    const int middle = bounds.top + bounds.Height() / 2;
    POINT points[13] = {
        {xRight, bounds.top}, {xMiddle, bounds.top},
        {xMiddle, bounds.top + bounds.Height() / 8},
        {xMiddle, middle - bounds.Height() / 8}, {xLeft, middle - 2},
        {xMiddle, middle}, {xLeft, middle + 2},
        {xMiddle, middle + bounds.Height() / 8},
        {xMiddle, bounds.bottom - bounds.Height() / 8},
        {xMiddle, bounds.bottom}, {xRight, bounds.bottom},
        {xRight, bounds.bottom}, {xRight, bounds.bottom}};
    Polyline(dc, points, 11);
}

void PaintMathGroup(HWND view)
{
    const HWND window = GetParent(view);
    auto* state = State(window); if (!state) return;
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(view, &paint);
    RECT client{}; GetClientRect(view, &client);
    HBRUSH surface = CreateSolidBrush(Workflow::WorkspaceUI::Current::Panel);
    FillRect(dc, &client, surface);
    DeleteObject(surface);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, Workflow::WorkspaceUI::Current::Text);
    HFONT font = reinterpret_cast<HFONT>(GetWindowLongPtrW(view,
        GWLP_USERDATA));
    HGDIOBJ previousFont = font ? SelectObject(dc, font) : nullptr;
    TEXTMETRICW metrics{}; GetTextMetricsW(dc, &metrics);
    const int dpi = static_cast<int>(WindowDpi(window));
    const int padding = MulDiv(10, dpi, 96);
    const int braceWidth = MulDiv(24, dpi, 96);
    const int prefixWidth = SelectedMode(window) == FunctionInputMode::Piecewise ?
        MulDiv(42, dpi, 96) : 0;
    const int groupLeft = padding + prefixWidth;
    const int available = (std::max)(1,
        static_cast<int>(client.right) - groupLeft - padding);
    const int expressionWidth = SelectedMode(window) ==
        FunctionInputMode::Piecewise ? available * 55 / 100 :
        available - braceWidth;
    std::vector<std::wstring> expressions, conditions;
    std::vector<Mathematics::MathBraceRowMeasure> measures;
    const bool system = SelectedMode(window) == FunctionInputMode::RelationSystem;
    const std::size_t count = system ? state->systemDrafts.size() :
        state->document.piecewise.branches.size();
    expressions.reserve(count); conditions.reserve(count); measures.reserve(count);
    for (std::size_t index = 0; index < count; ++index)
    {
        const std::wstring expression = NaturalRelationText(system ?
            state->systemDrafts[index].source :
            state->document.piecewise.branches[index].expression, !system);
        const std::wstring condition = system ? L"" :
            index < state->piecewiseConditionDrafts.size() ?
            state->piecewiseConditionDrafts[index] : L"";
        RECT expressionRect{0, 0, (std::max)(1, expressionWidth), 0};
        DrawTextW(dc, expression.c_str(), -1, &expressionRect,
            DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        RECT conditionRect{0, 0, (std::max)(1, available - expressionWidth), 0};
        DrawTextW(dc, condition.c_str(), -1, &conditionRect,
            DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        expressions.push_back(expression); conditions.push_back(condition);
        measures.push_back({system ? state->systemDrafts[index].id :
            state->document.piecewise.branches[index].id,
            expressionRect.right, expressionRect.bottom,
            conditionRect.right, conditionRect.bottom});
    }
    state->braceLayout = Mathematics::LayoutMathBraceGroup(measures,
        groupLeft, padding, available, (std::max)(static_cast<int>(metrics.tmHeight) +
            MulDiv(12, dpi, 96), 1), MulDiv(4, dpi, 96), braceWidth,
        expressionWidth, MulDiv(12, dpi, 96));
    if (!system)
    {
        RECT prefix{padding, state->braceLayout.bounds.top,
            groupLeft - MulDiv(4, dpi, 96), state->braceLayout.bounds.bottom};
        DrawTextW(dc, L"y =", -1, &prefix,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    HPEN pen = CreatePen(PS_SOLID, (std::max)(1, MulDiv(2, dpi, 96)),
        Workflow::WorkspaceUI::Current::Accent);
    HGDIOBJ previousPen = SelectObject(dc, pen);
    DrawBrace(dc, state->braceLayout.braceBounds);
    SelectObject(dc, previousPen); DeleteObject(pen);
    for (std::size_t index = 0; index < state->braceLayout.rows.size(); ++index)
    {
        const auto& row = state->braceLayout.rows[index];
        if (index == state->selectedBranch)
        {
            RECT highlight{row.bounds.left, row.bounds.top, row.bounds.right,
                row.bounds.bottom};
            HBRUSH selected = CreateSolidBrush(Workflow::WorkspaceUI::Current::Selected);
            FillRect(dc, &highlight, selected);
            DeleteObject(selected);
            SetTextColor(dc, Workflow::WorkspaceUI::Current::Text);
        }
        RECT expression{row.expressionBounds.left + padding / 2,
            row.expressionBounds.top, row.expressionBounds.right,
            row.expressionBounds.bottom};
        DrawTextW(dc, expressions[index].c_str(), -1, &expression,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (!system)
        {
            RECT condition{row.conditionBounds.left,
                row.conditionBounds.top, row.conditionBounds.right,
                row.conditionBounds.bottom};
            DrawTextW(dc, conditions[index].c_str(), -1, &condition,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        if (index == state->selectedBranch)
            SetTextColor(dc, Workflow::WorkspaceUI::Current::Text);
    }
    if (previousFont) SelectObject(dc, previousFont);
    EndPaint(view, &paint);
}

void BeginMathGroupEdit(HWND window, std::size_t row,
    EditorWindowState::EditingRegion region)
{
    auto* state = State(window); if (!state) return;
    SaveCurrentBranch(window);
    state->selectedBranch = row;
    state->editingRegion = SelectedMode(window) ==
        FunctionInputMode::RelationSystem ?
        EditorWindowState::EditingRegion::Expression : region;
    LoadCurrentBranch(window);
    const HWND edit = Item(window, state->editingRegion ==
        EditorWindowState::EditingRegion::Condition ? BranchCondition :
        BranchExpression);
    state->editingOriginalText = Text(edit);
    LayoutFunctionEditor(window);
    ShowWindow(edit, SW_SHOW);
    state->changingContextFocus = true;
    SetFocus(edit);
    state->changingContextFocus = false;
    SendMessageW(edit, EM_SETSEL, 0, -1);
    InvalidateRect(Item(window, BranchList), nullptr, TRUE);
}

LRESULT CALLBACK MathGroupProc(HWND view, UINT message, WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintMathGroup(view); return 0;
    case WM_LBUTTONDOWN:
    {
        auto* state = State(GetParent(view)); if (!state) return 0;
        const auto hit = Mathematics::HitTestMathBraceGroup(
            state->braceLayout, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        if (hit.kind != Mathematics::MathBraceHitKind::None)
            BeginMathGroupEdit(GetParent(view), hit.rowIndex,
                hit.kind == Mathematics::MathBraceHitKind::Condition ?
                EditorWindowState::EditingRegion::Condition :
                EditorWindowState::EditingRegion::Expression);
        return 0;
    }
    case WM_SETFONT:
        SetWindowLongPtrW(view, GWLP_USERDATA, static_cast<LONG_PTR>(wParam));
        if (lParam) InvalidateRect(view, nullptr, TRUE);
        return 0;
    case WM_GETFONT:
        return GetWindowLongPtrW(view, GWLP_USERDATA);
    }
    return DefWindowProcW(view, message, wParam, lParam);
}

void LoadDocument(HWND window)
{
    auto* state = State(window); if (!state) return;
    SendMessageW(Item(window, Mode), CB_SETCURSEL,
        static_cast<int>(state->document.inputMode), 0);
    SetWindowTextW(Item(window, Expression), state->document.expression.c_str());
    ResetPiecewiseDrafts(*state);
    SetCheck(window, OutputEnabled, state->document.outputRange.enabled);
    SetCheck(window, OutputHasMin, state->document.outputRange.hasMinimum);
    SetNumber(Item(window, OutputMin), state->document.outputRange.minimum);
    SetCheck(window, OutputMinInclusive, state->document.outputRange.minimumInclusive);
    SetCheck(window, OutputHasMax, state->document.outputRange.hasMaximum);
    SetNumber(Item(window, OutputMax), state->document.outputRange.maximum);
    SetCheck(window, OutputMaxInclusive, state->document.outputRange.maximumInclusive);
    RefreshBranchList(window);
    UpdateMathPresentation(window);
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

void SetStatus(HWND window, const std::wstring& text, bool error = true)
{
    if (auto* state = State(window)) state->statusError = error && !text.empty();
    SetWindowTextW(Item(window, Status), text.c_str());
    InvalidateRect(Item(window, Status), nullptr, TRUE);
}

bool CollectDocument(HWND window, FunctionEditorDocument& document)
{
    auto* state = State(window); if (!state) return false;
    SaveCurrentBranch(window);
    document = state->document;
    document.inputMode = SelectedMode(window);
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
        const auto parsed = Mathematics::ParseMathematicalRelation(
            document.expression);
        if (!parsed.valid)
        {
            SetStatus(window, std::wstring(GetString(UIStringKey::InvalidExpression)) +
                L" (" + std::to_wstring(parsed.errorPosition) + L")"); return false;
        }
        if (!IsValidFunctionOutputRange(document.outputRange))
        { SetStatus(window, GetString(UIStringKey::InvalidOutputRange).data()); return false; }
    }
    else if (document.inputMode == FunctionInputMode::Piecewise)
    {
        PiecewiseFunctionDefinition committed;
        const auto result = BuildPiecewiseDefinitionFromConditionDrafts(
            document.piecewise, state->piecewiseConditionDrafts,
            document.outputRange, committed);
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
        document.piecewise = std::move(committed);
    }
    else
    {
        if (state->systemDrafts.size() < 2 ||
            state->systemDrafts.size() > Mathematics::kMaximumRelationSystemSize)
        {
            SetStatus(window, GetString(UIStringKey::RelationSystemRequires).data());
            return false;
        }
        Mathematics::RelationSystem candidate;
        for (std::size_t index = 0; index < state->systemDrafts.size(); ++index)
        {
            auto parsed = Mathematics::ParseMathematicalRelation(
                state->systemDrafts[index].source);
            if (!parsed.valid)
            {
                SetStatus(window, std::wstring(GetString(
                    UIStringKey::InvalidExpression)) + L" (" +
                    std::to_wstring(index + 1) + L")");
                return false;
            }
            const auto context = Mathematics::ResolveRelationProjectionContext(
                parsed.relation);
            if (!context.scalarAnalysisSupported)
            {
                SetStatus(window, GetString(UIStringKey::RelationSystemUnsupported).data());
                return false;
            }
            const std::uint64_t id = state->systemDrafts[index].id;
            candidate.relations.emplace_back(id == 0 ? index + 1 : id,
                std::move(parsed.relation));
        }
        document.relationSystem = std::move(candidate);
    }
    return true;
}

void ApplyMath(HWND window, const MathPadAction& action)
{
    auto* state = State(window); if (!state) return;
    const bool expression = SelectedMode(window) == FunctionInputMode::Expression;
    if (expression)
    {
        if (state->editingRegion != EditorWindowState::EditingRegion::Expression)
            state->editingOriginalText = Text(Item(window, Expression));
        state->editingRegion = EditorWindowState::EditingRegion::Expression;
        LayoutFunctionEditor(window);
    }
    else if (state->editingRegion == EditorWindowState::EditingRegion::None)
    {
        state->editingRegion = EditorWindowState::EditingRegion::Expression;
        state->editingOriginalText = Text(Item(window, BranchExpression));
        LayoutFunctionEditor(window);
    }
    const HWND edit = expression ? Item(window, Expression) :
        Item(window, BranchExpression);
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
    state->document.inputMode = SelectedMode(window);
    if (state->document.inputMode == FunctionInputMode::Expression)
        state->document.expression = Text(Item(window, Expression));
    else
    {
        SaveCurrentBranch(window);
    }
    UpdateMathPresentation(window);
    // A relation-system draft is intentionally editor-local until Apply has
    // validated every row.  Invalid intermediate text must not replace the
    // last canonical system used by Preview/Formal rendering.
    if (state->document.inputMode == FunctionInputMode::Expression &&
        state->callback)
        state->callback(state->document, state->context);
    if (state->definitionOnly)
        PostMessageW(GetParent(window), kNaturalFunctionEditorChangedMessage,
            reinterpret_cast<WPARAM>(window), 0);
}

void NotifyHostedDocumentChanged(HWND window)
{
    auto* state = State(window);
    if (state && state->initialized && state->definitionOnly)
        PostMessageW(GetParent(window), kNaturalFunctionEditorChangedMessage,
            reinterpret_cast<WPARAM>(window), 0);
}

void LayoutFunctionEditor(HWND window);

void UpdateModeVisibility(HWND window)
{
    auto* state = State(window);
    const auto mode = SelectedMode(window);
    if (state) state->editingRegion = EditorWindowState::EditingRegion::None;
    if (state && mode == FunctionInputMode::RelationSystem &&
        state->systemDrafts.empty())
        state->systemDrafts = {{1, L"y=x"}, {2, L"y=-x"}};
    if (state && mode == FunctionInputMode::Piecewise &&
        state->document.piecewise.branches.empty())
    {
        FunctionDomain negative; negative.hasUpperBound = true;
        FunctionDomain nonnegative; nonnegative.hasLowerBound = true;
        nonnegative.lowerInclusive = true;
        state->document.piecewise.branches = {
            {true, L"x", negative, 1},
            {true, L"x", nonnegative, 2}};
        ResetPiecewiseDrafts(*state);
    }
    SetWindowTextW(Item(window, ModeDescription), mode ==
        FunctionInputMode::Piecewise ? GetString(UIStringKey::PiecewiseModeDescription).data() :
        mode == FunctionInputMode::RelationSystem ?
            GetString(UIStringKey::RelationSystemDescription).data() :
            GetString(UIStringKey::ExpressionModeDescription).data());
    RefreshBranchList(window);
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
    case FunctionEditorLayoutItem::MathPresentation: return MathPresentation;
    case FunctionEditorLayoutItem::BranchList: return BranchList;
    case FunctionEditorLayoutItem::BranchEnabled: return BranchEnabled;
    case FunctionEditorLayoutItem::BranchExpression: return BranchExpression;
    case FunctionEditorLayoutItem::BranchCondition: return BranchCondition;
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
    const auto selectedMode = SelectedMode(window);
    const bool piecewise = selectedMode == FunctionInputMode::Piecewise;
    FunctionEditorLayoutInput input;
    input.clientWidth = client.right;
    input.clientHeight = client.bottom;
    input.dpi = dpi;
    input.mode = selectedMode == FunctionInputMode::Piecewise ?
        FunctionEditorLayoutMode::Piecewise : selectedMode ==
        FunctionInputMode::RelationSystem ?
        FunctionEditorLayoutMode::RelationSystem :
        FunctionEditorLayoutMode::Expression;
    if (auto* state = State(window))
    {
        input.definitionOnly = state->definitionOnly;
        input.mathematicalRowCount = static_cast<int>(selectedMode ==
            FunctionInputMode::RelationSystem ? state->systemDrafts.size() :
            state->document.piecewise.branches.size());
    }
    const auto preliminary = CalculateFunctionEditorLayout(input);
    const int measuredWidth = preliminary.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::ModeDescription)].width;
    input.modeDescriptionLines = WrappedLineCount(window, ModeDescription,
        measuredWidth);
    input.specialConstantsLines = WrappedLineCount(window, SpecialConstantsLabel,
        measuredWidth);
    const auto layout = CalculateFunctionEditorLayout(input);
    if (auto* state = State(window); state && !state->definitionOnly &&
        !state->adjustingSize &&
        layout.minimumClientHeight > client.bottom)
    {
        RECT frame{}; GetWindowRect(window, &frame);
        const int nonClient = (frame.bottom - frame.top) - client.bottom;
        const int desired = layout.minimumClientHeight + nonClient;
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST),
            &monitor);
        const int maximum = monitor.rcWork.bottom - frame.top;
        if (desired > frame.bottom - frame.top && maximum >= desired)
        {
            state->adjustingSize = true;
            SetWindowPos(window, nullptr, 0, 0, frame.right - frame.left,
                desired, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
            state->adjustingSize = false;
            return;
        }
    }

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
                rect.x, rect.y, rect.width,
                Workflow::ComboBoxWindowHeight(control, rect.height),
                SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOCOPYBITS);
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

    // Contextual source editing overrides the idle presentation only after
    // the common layout pass.  Otherwise the hidden idle Expression rect
    // would immediately hide the edit again.
    if (selectedMode == FunctionInputMode::Expression)
    {
        auto* state = State(window);
        const bool editing = state && state->editingRegion ==
            EditorWindowState::EditingRegion::Expression;
        const auto& presentation = layout.items[static_cast<std::size_t>(
            FunctionEditorLayoutItem::MathPresentation)];
        HWND expression = Item(window, Expression);
        HWND formatted = Item(window, MathPresentation);
        ShowWindow(formatted, editing ? SW_HIDE : SW_SHOWNA);
        ShowWindow(expression, editing ? SW_SHOWNA : SW_HIDE);
        if (editing)
            SetWindowPos(expression, HWND_TOP, presentation.x,
                presentation.y, presentation.width,
                (std::max)(presentation.height, MulDiv(28,
                    static_cast<int>(dpi), 96)), SWP_NOACTIVATE);
    }

    if (selectedMode != FunctionInputMode::Expression)
    {
        const HWND view = Item(window, BranchList);
        RedrawWindow(view, nullptr, nullptr,
            RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN);
        auto* state = State(window);
        const bool validRow = state && state->selectedBranch <
            state->braceLayout.rows.size();
        RECT viewRect{};
        if (view) { GetWindowRect(view, &viewRect); MapWindowPoints(nullptr,
            window, reinterpret_cast<POINT*>(&viewRect), 2); }
        const auto placeEditor = [&](int id,
            const Mathematics::MathPresentationRect& bounds, bool visible)
        {
            HWND edit = Item(window, id);
            ShowWindow(edit, visible ? SW_SHOWNA : SW_HIDE);
            if (!visible) return;
            const int inset = MulDiv(2, static_cast<int>(dpi), 96);
            SetWindowPos(edit, HWND_TOP, viewRect.left + bounds.left + inset,
                viewRect.top + bounds.top + inset,
                (std::max)(1, bounds.Width() - inset * 2),
                (std::max)(1, bounds.Height() - inset * 2),
                SWP_NOACTIVATE);
        };
        if (validRow)
        {
            const auto& row = state->braceLayout.rows[state->selectedBranch];
            placeEditor(BranchExpression, row.expressionBounds,
                state->editingRegion == EditorWindowState::EditingRegion::Expression);
            placeEditor(BranchCondition, row.conditionBounds,
                selectedMode == FunctionInputMode::Piecewise &&
                state->editingRegion == EditorWindowState::EditingRegion::Condition);
        }
        else
        {
            ShowWindow(Item(window, BranchExpression), SW_HIDE);
            ShowWindow(Item(window, BranchCondition), SW_HIDE);
        }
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

bool CommitContextualEdit(HWND window)
{
    auto* state = State(window);
    if (!state || state->editingRegion == EditorWindowState::EditingRegion::None)
        return true;
    const auto mode = SelectedMode(window);
    const bool condition = state->editingRegion ==
        EditorWindowState::EditingRegion::Condition;
    const HWND edit = Item(window, mode == FunctionInputMode::Expression ?
        Expression : condition ? BranchCondition : BranchExpression);
    const std::wstring source = Text(edit);

    if (mode == FunctionInputMode::Expression)
    {
        const auto parsed = Mathematics::ParseMathematicalRelation(source);
        if (!parsed.valid)
        {
            SetStatus(window, std::wstring(GetString(
                UIStringKey::InvalidExpression)) + L" (" +
                std::to_wstring(parsed.errorPosition) + L")");
            return false;
        }
        state->document.expression = source;
    }
    else if (mode == FunctionInputMode::Piecewise)
    {
        if (state->selectedBranch >= state->document.piecewise.branches.size() ||
            state->selectedBranch >= state->piecewiseConditionDrafts.size())
            return false;
        auto candidate = state->document.piecewise;
        auto conditions = state->piecewiseConditionDrafts;
        if (condition) conditions[state->selectedBranch] = source;
        else candidate.branches[state->selectedBranch].expression = source;
        PiecewiseFunctionDefinition committed;
        const auto validation = BuildPiecewiseDefinitionFromConditionDrafts(
            candidate, conditions, state->document.outputRange, committed);
        if (!validation.valid)
        {
            const UIStringKey key = validation.error ==
                PiecewiseValidationError::OverlappingDomain ?
                UIStringKey::OverlappingDomain : validation.error ==
                PiecewiseValidationError::InvalidDomain ?
                UIStringKey::InvalidDomain :
                UIStringKey::InvalidPiecewiseFunction;
            SetStatus(window, std::wstring(GetString(key)) + L" (" +
                std::wstring(GetString(UIStringKey::Branch)) + L" " +
                std::to_wstring(validation.branchIndex + 1) + L")");
            return false;
        }
        state->document.piecewise = std::move(committed);
        state->piecewiseConditionDrafts.clear();
        state->piecewiseConditionDrafts.reserve(
            state->document.piecewise.branches.size());
        for (const auto& branch : state->document.piecewise.branches)
            state->piecewiseConditionDrafts.push_back(
                FormatFunctionDomainCondition(branch.domain));
    }
    else
    {
        if (state->selectedBranch >= state->systemDrafts.size()) return false;
        auto drafts = state->systemDrafts;
        drafts[state->selectedBranch].source = source;
        Mathematics::RelationSystem candidate;
        for (std::size_t index = 0; index < drafts.size(); ++index)
        {
            auto parsed = Mathematics::ParseMathematicalRelation(
                drafts[index].source);
            if (!parsed.valid || !Mathematics::ResolveRelationProjectionContext(
                    parsed.relation).scalarAnalysisSupported)
            {
                SetStatus(window, std::wstring(GetString(
                    UIStringKey::InvalidExpression)) + L" (" +
                    std::to_wstring(index + 1) + L")");
                return false;
            }
            candidate.relations.emplace_back(drafts[index].id == 0 ?
                index + 1 : drafts[index].id, std::move(parsed.relation));
        }
        state->systemDrafts = std::move(drafts);
        state->document.relationSystem = std::move(candidate);
    }

    state->editingRegion = EditorWindowState::EditingRegion::None;
    state->editingOriginalText.clear();
    SetStatus(window, L"", false);
    LoadCurrentBranch(window);
    UpdateMathPresentation(window);
    LayoutFunctionEditor(window);
    NotifyHostedDocumentChanged(window);
    return true;
}

void CancelContextualEdit(HWND window)
{
    auto* state = State(window);
    if (!state || state->editingRegion == EditorWindowState::EditingRegion::None)
        return;
    const auto mode = SelectedMode(window);
    const bool condition = state->editingRegion ==
        EditorWindowState::EditingRegion::Condition;
    SetWindowTextW(Item(window, mode == FunctionInputMode::Expression ?
        Expression : condition ? BranchCondition : BranchExpression),
        state->editingOriginalText.c_str());
    state->editingRegion = EditorWindowState::EditingRegion::None;
    state->editingOriginalText.clear();
    SetStatus(window, L"", false);
    LoadCurrentBranch(window);
    UpdateMathPresentation(window);
    LayoutFunctionEditor(window);
}

void CommitAndNavigateContextualEdit(HWND window, int direction)
{
    auto* state = State(window);
    if (!state) return;
    const auto mode = SelectedMode(window);
    const NaturalEditorPosition current{state->selectedBranch,
        state->editingRegion == EditorWindowState::EditingRegion::Condition ?
            NaturalEditorField::Condition : NaturalEditorField::Expression};
    const std::size_t count = mode == FunctionInputMode::RelationSystem ?
        state->systemDrafts.size() : mode == FunctionInputMode::Piecewise ?
        state->document.piecewise.branches.size() : 1;
    if (!CommitContextualEdit(window))
    {
        const HWND edit = Item(window, mode == FunctionInputMode::Expression ?
            Expression : current.field == NaturalEditorField::Condition ?
            BranchCondition : BranchExpression);
        PostMessageW(window, WM_NEXTDLGCTL, reinterpret_cast<WPARAM>(edit), TRUE);
        return;
    }
    if (direction == 0) return;
    const auto navigationMode = mode == FunctionInputMode::Piecewise ?
        NaturalEditorNavigationMode::Piecewise : mode ==
        FunctionInputMode::RelationSystem ?
        NaturalEditorNavigationMode::RelationSystem :
        NaturalEditorNavigationMode::Explicit;
    const auto next = NavigateNaturalEditorField(navigationMode, count,
        current, direction > 0);
    if (next)
        BeginMathGroupEdit(window, next->row,
            next->field == NaturalEditorField::Condition ?
                EditorWindowState::EditingRegion::Condition :
                EditorWindowState::EditingRegion::Expression);
}

LRESULT CALLBACK ExpressionEditSubclass(HWND edit, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_GETDLGCODE)
        return DefSubclassProc(edit, message, wParam, lParam) |
            DLGC_WANTALLKEYS | DLGC_WANTTAB;
    if (message == WM_KEYDOWN)
    {
        const NaturalEditorKey key = wParam == VK_RETURN ?
            NaturalEditorKey::Enter : wParam == VK_ESCAPE ?
            NaturalEditorKey::Escape : wParam == VK_TAB ?
            NaturalEditorKey::Tab : NaturalEditorKey::Other;
        const auto command = ResolveNaturalEditorKeyboardCommand(key,
            (GetKeyState(VK_SHIFT) & 0x8000) != 0,
            (GetKeyState(VK_CONTROL) & 0x8000) != 0);
        switch (command)
        {
        case NaturalEditorKeyboardCommand::Commit:
            SendMessageW(GetParent(edit), kCommitContextualEditMessage, 0, 0);
            return 0;
        case NaturalEditorKeyboardCommand::Cancel:
            SendMessageW(GetParent(edit), kCancelContextualEditMessage, 0, 0);
            return 0;
        case NaturalEditorKeyboardCommand::CommitNext:
        case NaturalEditorKeyboardCommand::CommitPrevious:
            SendMessageW(GetParent(edit), kCommitContextualEditMessage, 0,
                command == NaturalEditorKeyboardCommand::CommitNext ? 1 : -1);
            return 0;
        default:
            break;
        }
    }
    if (message == WM_CHAR && (wParam == VK_ESCAPE || wParam == VK_TAB ||
        (wParam == VK_RETURN && (GetKeyState(VK_CONTROL) & 0x8000) == 0)))
        return 0;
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
    for (const auto key : {UIStringKey::ExpressionMode, UIStringKey::PiecewiseMode,
        UIStringKey::RelationSystemMode})
        SendMessageW(Item(window, Mode), CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(GetString(key).data()));
    if (previousMode >= 0 && previousMode <= 2)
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
    SetWindowTextW(Item(window, MathFirst + static_cast<int>(
        FunctionMathPadButtons().size()) - 1),
        GetString(UIStringKey::SmartGroup).data());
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
    brush = CreateSolidBrush((item.itemState & ODS_FOCUS) != 0 ?
        Workflow::WorkspaceUI::Current::Accent : Workflow::WorkspaceUI::Current::ControlBorder);
    FrameRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    wchar_t text[128]{};
    GetWindowTextW(item.hwndItem, text, static_cast<int>(std::size(text)));
    RECT textRect = item.rcItem;
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, disabled ? Workflow::WorkspaceUI::Current::DisabledText :
        Workflow::WorkspaceUI::Current::Text);
    DrawTextW(item.hDC, text, -1, &textRect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
}

void DrawWorkspaceCombo(const DRAWITEMSTRUCT& item)
{
    HBRUSH brush = CreateSolidBrush((item.itemState & ODS_SELECTED) != 0 ?
        Workflow::WorkspaceUI::Current::Selected : Workflow::WorkspaceUI::Current::Input);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    if (item.itemID == static_cast<UINT>(-1)) return;
    wchar_t text[128]{};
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

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
    {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        State(window)->backgroundBrush = CreateSolidBrush(
            Workflow::WorkspaceUI::Current::Background);
        State(window)->panelBrush = CreateSolidBrush(
            Workflow::WorkspaceUI::Current::Panel);
        State(window)->inputBrush = CreateSolidBrush(
            Workflow::WorkspaceUI::Current::Input);
        Add(window,L"STATIC",ModeLabel,0);
        Add(window,L"COMBOBOX",Mode,CBS_DROPDOWNLIST|WS_TABSTOP);
        Add(window,L"STATIC",ModeDescription,SS_LEFT);
        Add(window,L"EDIT",Expression,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"STATIC",MathPresentation,SS_LEFT|SS_NOTIFY|WS_BORDER);
        Add(window,kMathGroupClassName,BranchList,WS_TABSTOP|WS_BORDER);
        Add(window,L"BUTTON",BranchEnabled,BS_AUTOCHECKBOX|WS_TABSTOP);
        Add(window,L"EDIT",BranchExpression,ES_AUTOHSCROLL|WS_TABSTOP);
        Add(window,L"EDIT",BranchCondition,ES_AUTOHSCROLL|WS_TABSTOP);
        SetWindowSubclass(Item(window, Expression), ExpressionEditSubclass, 1, 0);
        SetWindowSubclass(Item(window, BranchExpression), ExpressionEditSubclass, 1, 0);
        SetWindowSubclass(Item(window, BranchCondition), ExpressionEditSubclass, 1, 0);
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
        for (std::size_t index=0; index<FunctionMathPadButtons().size(); ++index)
            Add(window,L"BUTTON",MathFirst+static_cast<int>(index),WS_TABSTOP,
                std::wstring(FunctionMathPadButtons()[index].label).c_str());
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
        ResetSystemDrafts(*State(window));
        ApplyEditorFont(window);
        Localize(window); LoadDocument(window); UpdateModeVisibility(window);
        UpdateOutputRangeControls(window);
        LayoutFunctionEditor(window); State(window)->initialized = true; return 0;
    }
    case WM_GETMINMAXINFO:
    {
        if (auto* state = State(window); state && state->definitionOnly)
            return DefWindowProcW(window,message,wParam,lParam);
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
        if (auto* state = State(window)) measurement.mathematicalRowCount =
            static_cast<int>(state->document.piecewise.branches.size());
        const auto piecewiseMinimum = CalculateFunctionEditorLayout(measurement);
        measurement.mode = FunctionEditorLayoutMode::RelationSystem;
        if (auto* state = State(window)) measurement.mathematicalRowCount =
            static_cast<int>(state->systemDrafts.size());
        const auto systemMinimum = CalculateFunctionEditorLayout(measurement);
        RECT windowRect{}, clientRect{};
        GetWindowRect(window, &windowRect); GetClientRect(window, &clientRect);
        info->ptMinTrackSize.x = (std::max)({expressionMinimum.minimumClientWidth,
            piecewiseMinimum.minimumClientWidth, systemMinimum.minimumClientWidth}) +
            (windowRect.right - windowRect.left) - clientRect.right;
        info->ptMinTrackSize.y = (std::max)({expressionMinimum.minimumClientHeight,
            piecewiseMinimum.minimumClientHeight, systemMinimum.minimumClientHeight}) +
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
        FillRect(dc,&paint.rcPaint,State(window)->backgroundBrush);
        EndPaint(window,&paint); return 0;
    }
    case WM_DRAWITEM:
    {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (!item) break;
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
        break;
    }
    case WM_MEASUREITEM:
        if (auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            item && item->CtlType == ODT_COMBOBOX)
        {
            item->itemHeight = static_cast<UINT>(MulDiv(22,
                static_cast<int>(WindowDpi(window)), 96));
            return TRUE;
        }
        break;
    case WM_CTLCOLORSTATIC:
    {
        auto* state = State(window);
        const HWND control = reinterpret_cast<HWND>(lParam);
        const int id = GetDlgCtrlID(control);
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, id == Status && state->statusError ?
            Workflow::WorkspaceUI::Current::Error : IsWindowEnabled(control) ?
            Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
        if (id == MathPresentation)
        {
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, Workflow::WorkspaceUI::Current::Panel);
            return reinterpret_cast<LRESULT>(state->panelBrush);
        }
        return reinterpret_cast<LRESULT>(state->backgroundBrush);
    }
    case WM_CTLCOLORBTN:
    {
        auto* state = State(window);
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam)) ?
            Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
        return reinterpret_cast<LRESULT>(state->backgroundBrush);
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    {
        auto* state = State(window);
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, IsWindowEnabled(reinterpret_cast<HWND>(lParam)) ?
            Workflow::WorkspaceUI::Current::Text : Workflow::WorkspaceUI::Current::DisabledText);
        SetBkColor(dc, Workflow::WorkspaceUI::Current::Input);
        return reinterpret_cast<LRESULT>(state->inputBrush);
    }
    case kCommitContextualEditMessage:
        CommitAndNavigateContextualEdit(window, static_cast<int>(lParam));
        return 0;
    case kCancelContextualEditMessage:
        CancelContextualEdit(window);
        return 0;
    case WM_COMMAND:
    {
        const int id=LOWORD(wParam), notification=HIWORD(wParam); auto* state=State(window);
        if (id==Close) { DestroyWindow(window); return 0; }
        if (id==MathPresentation && notification==STN_CLICKED)
        {
            state->editingOriginalText = Text(Item(window, Expression));
            state->editingRegion = EditorWindowState::EditingRegion::Expression;
            LayoutFunctionEditor(window);
            state->changingContextFocus = true;
            SetFocus(Item(window, Expression));
            state->changingContextFocus = false;
            SendMessageW(Item(window, Expression), EM_SETSEL,
                static_cast<WPARAM>(-1), static_cast<LPARAM>(-1));
            return 0;
        }
        if (id==Mode && notification==CBN_SELCHANGE)
        { UpdateModeVisibility(window); PublishExpressionDraft(window); return 0; }
        if ((id==Expression||id==BranchExpression||id==BranchCondition) &&
            notification==EN_KILLFOCUS && state &&
            !state->changingContextFocus &&
            state->editingRegion != EditorWindowState::EditingRegion::None)
        {
            CommitAndNavigateContextualEdit(window, 0);
            return 0;
        }
        if ((id==Expression||id==BranchExpression||id==BranchCondition) &&
            notification==EN_CHANGE &&
            state!=nullptr && state->initialized)
        {
            InvalidateRect(Item(window, BranchList), nullptr, TRUE);
            return 0;
        }
        if (id==AddBranch)
        {
            SaveCurrentBranch(window);
            if (SelectedMode(window) == FunctionInputMode::RelationSystem)
            {
                if (state->systemDrafts.size() < Mathematics::kMaximumRelationSystemSize)
                {
                    std::uint64_t nextId = 1;
                    for (const auto& draft : state->systemDrafts)
                        nextId = (std::max)(nextId, draft.id + 1);
                    state->systemDrafts.push_back({nextId, L"y=0"});
                    state->selectedBranch=state->systemDrafts.size()-1;
                    state->editingRegion=EditorWindowState::EditingRegion::None;
                    RefreshBranchList(window);
                    NotifyHostedDocumentChanged(window);
                }
            }
            else if(state->document.piecewise.branches.size()<kMaximumPiecewiseBranches)
            {
                std::uint64_t nextId = 1;
                for (const auto& branch : state->document.piecewise.branches)
                    nextId = (std::max)(nextId, branch.id + 1);
                PiecewiseBranch branch; branch.id = nextId;
                state->document.piecewise.branches.push_back(std::move(branch));
                state->piecewiseConditionDrafts.push_back(L"x \u2208 \u211d");
                state->selectedBranch=state->document.piecewise.branches.size()-1;
                state->editingRegion = EditorWindowState::EditingRegion::None;
                RefreshBranchList(window);
                NotifyHostedDocumentChanged(window);
            }
            return 0;
        }
        if (id==RemoveBranch)
        {
            if (SelectedMode(window) == FunctionInputMode::RelationSystem &&
                state->systemDrafts.size() > 2 &&
                state->selectedBranch < state->systemDrafts.size())
                state->systemDrafts.erase(state->systemDrafts.begin()+state->selectedBranch);
            else if (SelectedMode(window) == FunctionInputMode::Piecewise &&
                state->document.piecewise.branches.size() > 1 &&
                state->selectedBranch<state->document.piecewise.branches.size())
            {
                state->document.piecewise.branches.erase(state->document.piecewise.branches.begin()+state->selectedBranch);
                state->piecewiseConditionDrafts.erase(
                    state->piecewiseConditionDrafts.begin()+state->selectedBranch);
            }
            state->editingRegion = EditorWindowState::EditingRegion::None;
            RefreshBranchList(window); NotifyHostedDocumentChanged(window);
            return 0;
        }
        if (id==BranchEnabled && notification==BN_CLICKED)
        {
            SaveCurrentBranch(window);
            UpdateMathPresentation(window);
            NotifyHostedDocumentChanged(window);
            return 0;
        }
        const std::size_t activeCount = SelectedMode(window) == FunctionInputMode::RelationSystem ?
            state->systemDrafts.size() : state->document.piecewise.branches.size();
        if ((id==MoveUp||id==MoveDown) && state->selectedBranch<activeCount)
        {
            SaveCurrentBranch(window); const std::size_t other=id==MoveUp ? (state->selectedBranch==0?0:state->selectedBranch-1) :
                (std::min)(state->selectedBranch+1,activeCount-1);
            if(other!=state->selectedBranch){
                if (SelectedMode(window) == FunctionInputMode::RelationSystem)
                    std::swap(state->systemDrafts[other],state->systemDrafts[state->selectedBranch]);
                else
                {
                    std::swap(state->document.piecewise.branches[other],state->document.piecewise.branches[state->selectedBranch]);
                    std::swap(state->piecewiseConditionDrafts[other],
                        state->piecewiseConditionDrafts[state->selectedBranch]);
                }
                state->selectedBranch=other;RefreshBranchList(window);
                NotifyHostedDocumentChanged(window);} return 0;
        }
        if (id==HasLower||id==HasUpper) { EnableWindow(Item(window,id==HasLower?Lower:Upper),Checked(window,id)); EnableWindow(Item(window,id==HasLower?LowerInclusive:UpperInclusive),Checked(window,id)); return 0; }
        if (id==OutputEnabled||id==OutputHasMin||id==OutputHasMax)
        { UpdateOutputRangeControls(window); return 0; }
        if (id>=MathFirst && id<MathFirst+static_cast<int>(FunctionMathPadButtons().size()))
        { const auto& pad=FunctionMathPadButtons()[id-MathFirst]; ApplyMath(window,{pad.kind,std::wstring(pad.token)}); return 0; }
        if (id==Coefficient||id==Exponent)
        { ApplyMath(window,{id==Coefficient?MathPadActionKind::Coefficient:MathPadActionKind::Exponent,Text(Item(window,ContextNumber))}); return 0; }
        if (id==ApplyEditing)
        {
            FunctionEditorDocument document;
            if(CollectDocument(window,document)){state->document=document;ResetPiecewiseDrafts(*state);state->editingRegion=EditorWindowState::EditingRegion::None;if(state->callback)state->callback(document,state->context);SetStatus(window,GetString(UIStringKey::Applied).data(),false);RefreshBranchList(window);} return 0;
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(window); return 0;
    case WM_NCDESTROY:
    { auto* state = State(window); if (state != nullptr && state->font != nullptr)
        DeleteObject(state->font);
        if (state && state->backgroundBrush) DeleteObject(state->backgroundBrush);
        if (state && state->panelBrush) DeleteObject(state->panelBrush);
        if (state && state->inputBrush) DeleteObject(state->inputBrush);
        delete state; SetWindowLongPtrW(window,GWLP_USERDATA,0);
        if (g_window == window) g_window=nullptr; return 0; }
    }
    return DefWindowProcW(window,message,wParam,lParam);
}

bool RegisterEditorClasses(HINSTANCE instance)
{
    WNDCLASSW cls{}; cls.lpfnWndProc=WndProc; cls.hInstance=instance;
    cls.lpszClassName=kClassName;
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    cls.hbrBackground=nullptr;
    if (!RegisterClassW(&cls) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)
        return false;
    WNDCLASSW group{}; group.lpfnWndProc=MathGroupProc; group.hInstance=instance;
    group.lpszClassName=kMathGroupClassName;
    group.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    group.hbrBackground=nullptr;
    return RegisterClassW(&group) || GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
}
}

void ShowFunctionEditor(HWND owner, const FunctionEditorDocument& document,
    FunctionEditorApplyCallback callback, void* context)
{
    if (g_window != nullptr && IsWindow(g_window))
    { SynchronizeFunctionEditor(document); ShowWindow(g_window,SW_SHOW); SetForegroundWindow(g_window); return; }
    const HINSTANCE instance=reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(owner,GWLP_HINSTANCE));
    if (!RegisterEditorClasses(instance)) return;
    auto* state=new EditorWindowState{document,callback,context};
    ResetSystemDrafts(*state); ResetPiecewiseDrafts(*state);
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
    if(auto* state=State(g_window)){state->initialized=false;state->document=document;state->selectedBranch=0;state->editingRegion=EditorWindowState::EditingRegion::None;ResetSystemDrafts(*state);ResetPiecewiseDrafts(*state);Localize(g_window);LoadDocument(g_window);UpdateModeVisibility(g_window);UpdateOutputRangeControls(g_window);state->initialized=true;}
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

HWND CreateNaturalFunctionEditorSurface(HWND parent,
    const FunctionEditorDocument& document)
{
    if (parent == nullptr || !IsWindow(parent)) return nullptr;
    const HINSTANCE instance=reinterpret_cast<HINSTANCE>(
        GetWindowLongPtrW(parent,GWLP_HINSTANCE));
    if (!RegisterEditorClasses(instance)) return nullptr;
    auto* state=new EditorWindowState{document,nullptr,nullptr};
    state->definitionOnly=true;
    ResetSystemDrafts(*state); ResetPiecewiseDrafts(*state);
    HWND surface=CreateWindowExW(WS_EX_CONTROLPARENT,kClassName,L"",
        WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,
        0,0,1,1,parent,nullptr,instance,state);
    if(surface==nullptr) delete state;
    return surface;
}

void SynchronizeNaturalFunctionEditorSurface(HWND surface,
    const FunctionEditorDocument& document)
{
    if(surface==nullptr||!IsWindow(surface))return;
    if(auto* state=State(surface))
    {
        state->initialized=false; state->document=document;
        state->selectedBranch=0;
        state->editingRegion=EditorWindowState::EditingRegion::None;
        ResetSystemDrafts(*state); ResetPiecewiseDrafts(*state);
        Localize(surface); LoadDocument(surface); UpdateModeVisibility(surface);
        state->initialized=true;
    }
}

bool CollectNaturalFunctionEditorSurface(HWND surface,
    FunctionEditorDocument& document)
{
    return surface!=nullptr&&IsWindow(surface)&&CollectDocument(surface,document);
}

int NaturalFunctionEditorSurfacePreferredHeight(HWND surface, int width)
{
    if(surface==nullptr||!IsWindow(surface))return 1;
    auto* state=State(surface); if(!state)return 1;
    FunctionEditorLayoutInput input;
    input.clientWidth=(std::max)(width,1); input.clientHeight=1;
    input.dpi=WindowDpi(surface); input.definitionOnly=true;
    const auto mode=SelectedMode(surface);
    input.mode=mode==FunctionInputMode::Piecewise ?
        FunctionEditorLayoutMode::Piecewise : mode==FunctionInputMode::RelationSystem ?
        FunctionEditorLayoutMode::RelationSystem : FunctionEditorLayoutMode::Expression;
    input.mathematicalRowCount=static_cast<int>(mode==FunctionInputMode::RelationSystem ?
        state->systemDrafts.size() : state->document.piecewise.branches.size());
    const auto preliminary=CalculateFunctionEditorLayout(input);
    const int measuredWidth=preliminary.items[static_cast<std::size_t>(
        FunctionEditorLayoutItem::ModeDescription)].width;
    input.modeDescriptionLines=WrappedLineCount(surface,ModeDescription,measuredWidth);
    input.specialConstantsLines=WrappedLineCount(surface,SpecialConstantsLabel,measuredWidth);
    return CalculateFunctionEditorLayout(input).minimumClientHeight;
}

void RelocalizeNaturalFunctionEditorSurface(HWND surface)
{
    if(surface!=nullptr&&IsWindow(surface))
    { Localize(surface); UpdateModeVisibility(surface); }
}
