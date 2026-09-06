# PR #59 Gate A — Legacy Migration Final Check

The Gate C matrix in `PR57_GATE_C_COVERAGE.md` was checked against the current
projection callback, EditorState, Preview and Formal mappings.

| Class | Remaining features | Gate A decision |
|---|---|---|
| A — directly projectable | No newly discovered small missing field | Existing Axis, Background Image, Bar, Polar, Box and Heatmap projections are complete for the approved Gate C scope. Gate A changes interaction/layout only. |
| B — canonical authority blocker | Independent Grid presentation; solid chart-background color/opacity | Deferred. Adding controls would require new canonical state/schema. |
| C — new visual producer | Function Plotting / Function Node | Deferred to PR #59 Gate C. |
| D — EvaluableCurve | Curve Fitting and future derivative/integral analysis | Deferred; no curve architecture introduced. |
| E — Global Settings | Language, theme, preferences and global defaults | Intentionally remains global/Legacy until a Global Settings workspace page exists. |
| F — intentionally legacy-only | Heatmap multiline row/column label collection editor; specialist Distribution baseline/mean/sigma/fill/percentage controls | Existing canonical/runtime behavior remains available in Legacy. Projection would be a dedicated UX pass, not a missing scalar binding. |

No Host schema, renderer, statistical algorithm, graph semantic or Formal
authority changed in Gate A.
