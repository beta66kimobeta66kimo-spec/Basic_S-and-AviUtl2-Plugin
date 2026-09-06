# PR #57 Gate C — Legacy to Workflow Coverage

This audit describes the post-Gate-C ownership boundary. `EditorState` remains
the canonical chart/editor state carried by `VisualNodeState::editorSnapshot`.
Workflow pages project that state through the existing Draft → Live Preview →
Apply pipeline; they do not introduce a second renderer or persistence model.

| Feature | Legacy location | Canonical owner/runtime | Workflow location | Status | Reason / next architecture |
|---|---|---|---|---|---|
| Dynamic Data, Explicit X, import | Data / Import | Data resource + existing EditorState bridge | Data projection / Import | Migrated | Existing typed data resource and import transaction reused. |
| Difference, Change Rate, Difference From Mean | Data | EditorState transformation mode + existing runtime | Data projection | Migrated | Existing formulas and renderer path unchanged. |
| Chart Type, size, Bar spacing/baseline | Chart | EditorState + existing renderer | Chart projection | Migrated | Contextual Cartesian group. |
| Polar/Pie/Rose geometry | Chart | EditorState polar fields + Polar renderer | Chart projection | Migrated | Style/direction/start angle/inner radius; no renderer changes. |
| Box Plot geometry | Chart | EditorState box fields + Box renderer | Chart projection | Migrated | Orientation, whisker mode and width. |
| Heatmap matrix structure | Chart | EditorState heatmap fields + Heatmap renderer | Chart projection | Migrated | Rows/columns, spacing and default value. |
| Distribution model/KDE structure | Chart | EditorState distribution fields + existing runtime | Chart projection | Migrated | Fit mode, extent and KDE bandwidth. |
| Primary fill, opacity, border | Style | EditorState typed colors/numbers | Style projection | Migrated | Existing typed color and Apply bridge. |
| Line and marker appearance | Style | EditorState line/marker fields | Style projection | Migrated | Line-only line controls; Line/Scatter marker controls. Marker color follows existing primary/unified-color contract. |
| Axis visibility, ticks, labels and titles | Style / Chart contextual | EditorState axis fields + formal axis renderer | Style projection / Axis | Migrated in Gate C | Full existing axis authority projected, including typed colors, sizes and title text. |
| Grid presentation | Legacy chart renderer | No independent complete canonical Grid state | None | Dormant / incomplete implementation | Existing grid behavior is renderer-derived. A Workflow control would require new canonical state/schema, so Gate C does not fake it. |
| Background image | Style / Background | EditorState Background Image + proven formal WIC/cache/runtime | Style projection / Background | Migrated in Gate C | Enable/path/fit/opacity/scale use the existing production bridge; no WIC or link changes. |
| Solid chart background color/opacity | Legacy renderer defaults | No independent complete chart-background canonical authority | None | Dormant / incomplete implementation | Requires a future canonical background state; not aliased to primary color. |
| Bar semantic positive/negative colors | Style / Bar | EditorState color mode and typed colors + Bar renderer | Style projection / Bar | Migrated in Gate C | Preserves existing Unified/semantic color contract. |
| Polar slice border | Style / Polar | EditorState slice-border state + Polar renderer | Style projection / Polar | Migrated in Gate C | No geometry changes. |
| Box fill, border, median, whisker | Style / Box Plot | EditorState box style fields + Box renderer | Style projection / Box Plot | Migrated in Gate C | Typed color swatches and numeric widths. |
| Box outlier markers | Former Box style | Shared statistics still calculate outliers; Box presentation intentionally removed | None | Obsolete / superseded | Product policy removed Box outlier presentation; future Scatter statistical highlighting owns it. |
| Heatmap colors, value labels, category labels, legend | Style / Heatmap | EditorState heatmap presentation + Heatmap renderer | Style projection / Heatmap | Migrated in Gate C | Existing label/legend semantics only; no new delay/order behavior. |
| Heatmap row/column label text editors | Legacy Heatmap editor | EditorState row/column label vectors | Legacy UI | Legacy-only intentionally | Multiline collection editing needs a dedicated native collection editor; Gate C keeps the existing renderer/state and does not add a second parser. |
| Distribution curve and KDE appearance | Style / Distribution | EditorState distribution/KDE style + runtime | Style projection / Distribution | Migrated | Existing Gate B projection retained. |
| Distribution baseline/mean/sigma/fill/percentage details | Style / Distribution | Existing EditorState/runtime | Legacy UI | Legacy-only intentionally | Safe but dense specialist controls remain available in Legacy; a later distribution-page UX pass can project them without changing authority. |
| Mean, Above/Below Mean, Mean Area | Statistics | Upstream VisualNodeState editorSnapshot + existing formal runtime | Statistical Analysis modifier | Migrated | Pure VisualOutput modifier; no analytical state duplication. |
| Standard Deviation | Statistics | Same upstream snapshot/runtime | Statistical Analysis modifier | Migrated | Existing calculation and host fields reused. |
| Regression, residuals, outliers | Statistics | Same upstream snapshot/runtime | Statistical Analysis modifier | Migrated | Scatter-only contextual visibility retained. |
| Curve Fitting | Statistics | Requires EvaluableCurve authority | None | Deferred — needs new architecture | Gate B STOP RULE retained. |
| Function Plotting / Math | Function editor | Requires a Function Visual Producer | None | Deferred — needs new architecture | Out of PR #57 scope. |
| Animation common/reveal/grow/preview | Animation | Existing EditorState/Animation runtime | Animation projection | Migrated | Existing Preview/Apply/Formal calculation reused. |
| Matrix Source / Operation | Matrix editor | Matrix instance/workflow runtime | Hosted Matrix editor | Migrated | Existing editor hosted; no clone/state rewrite. |
| Composite | Composite editor | Composite instance/bounded transport/runtime | Hosted Composite editor | Migrated | Existing editor and formal authority retained. |
| Output | Workflow Output | Output node/formal authority | Output node/workspace tools | Migrated | Existing Formal Apply/Clear pipeline. |
| Language, theme, preferences, global defaults | Settings | Process/global settings | None | Legacy-only intentionally | Ownership is Global Settings, not Chart/Style nodes; future global settings page. |
| Workflow export, sections, connection style | Workflow | Workflow presentation state | Workspace tools | Migrated | Existing Workflow-native tools retained. |
| Visual Transition / Temporal / Dashboard / 3D | None/current future scope | No current canonical/runtime authority | None | Deferred — needs new architecture | Explicitly outside Gate C. |

## Presentation contracts

- Node Library category animation remains 150 ms cubic ease-out.
- Library scroll/animation performs library-local presentation updates only.
- Child rows are shown, hidden and moved in one deferred-window batch with
  copied bits disabled, followed by one dark, no-erase viewport repaint.
- Workflow-native projection buttons, checkboxes and color swatches use the
  shared semantic palette in `WorkflowWorkspaceUI.h`.
- Disabled text has a distinct readable color; typed colors remain
  `0x00RRGGBB` and are converted to/from Win32 `COLORREF` only at the UI edge.

## Compatibility contract

Legacy and Workflow editors both read/write the same canonical state. A
Workflow preview change updates only the draft; Apply uses the existing host
write transaction and Refresh/synchronization path. No Workflow-only Axis,
Grid, Heatmap or Box renderer was added.
