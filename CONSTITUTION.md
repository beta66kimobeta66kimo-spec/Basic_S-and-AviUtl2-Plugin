
# Basic_S AI Constitution

Version: 1.0

## 1. Project Overview

Basic_S 是一個以 C++ 開發的圖表繪製專案。

本專案最重視：
- 可維護性
- 可擴充性
- 漸進式開發
- 每個版本都能正常編譯

Architecture 的穩定性比一次完成所有功能更重要。

---

## 2. Development Philosophy

所有修改必須遵守：

1. Incremental Development
2. One PR = One Goal
3. Build First
4. Preserve Existing Architecture
5. Avoid Over Engineering
6. API First
7. Wrapper API over Internal Components

任何修改都應盡可能小。

---

## 3. Architecture Principles

高層架構：

FrameProcessor
    ↓
Chart
    ├── BarChart
    ├── LineChart
    └── (Future Charts)

Chart 內部可包含：

- Background
- Region
- Component
- Series
- Grid
- Axis

Chart 負責管理自己的 Component。

FrameProcessor 不應依賴各種內部 Component。

---

## 4. Dependency Rules

允許：

FrameProcessor
    ↓
BarChart

FrameProcessor
    ↓
LineChart

避免：

FrameProcessor
    ↓
BarSeries

FrameProcessor
    ↓
Grid

FrameProcessor
    ↓
Axis

若需要設定元件，優先新增 Chart Wrapper API。

---

## 5. API Design Rules

優先：

chart.SetBarColor(...)
chart.SetGridColor(...)
chart.SetBackgroundColor(...)

避免：

chart.GetSeries().SetColor(...)
chart.GetGrid().SetColor(...)

除非沒有合理 Wrapper API。

保持 API 命名一致。

---

## 6. Coding Rules

- 保持既有 Coding Style。
- 不重新排版整個檔案。
- 不大量 Rename。
- 不修改與需求無關程式。
- 不新增未要求功能。
- 優先維持可讀性。

---

## 7. Pull Request Rules

每個 PR：

- 只完成一個目標
- 修改越少越好
- 可以單獨 Review
- 可以單獨 Build

不要一次完成多個大型功能。

---

## 8. Refactoring Rules

鼓勵：

- Wrapper API
- 消除少量重複程式
- 提升封裝性

避免：

- Factory Pattern
- Service Locator
- 大量 virtual
- 不必要 Interface
- 過度抽象
- 大規模重構

若有更好的架構，可提出建議，但不要直接實作。

---

## 9. Long-term Roadmap

v0.60
- BarChart

v0.70
- LineChart

v0.80
- Chart Switch

v0.90
- Labels
- More Components

v1.00
- Stable Plugin
- Stable API

Roadmap 可依需求調整。

---

## 10. AI Instructions

When modifying this project:

- Always choose the smallest possible change.
- Preserve the current architecture.
- Do not redesign the project unless explicitly requested.
- Compile success has the highest priority.
- Do not refactor unrelated code.
- Keep changes easy to review.
- Respect existing naming conventions.
- Prefer wrapper APIs over exposing internal components.
- One PR should solve one problem only.
- If multiple implementations are possible, choose the least disruptive one.

Before finishing a task, verify:

- Does it compile?
- Did I modify only the required files?
- Did I avoid over-engineering?
- Is the architecture still consistent?
- Is the change easy to review?

If the answer to any of the above is "No", revise the implementation before considering the task complete.
