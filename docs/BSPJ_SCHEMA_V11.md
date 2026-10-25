# BSPJ schema v11

Schema v11 appends optional Standalone Dashboard state after the existing
Workflow record. Older v1-v10 readers remain unchanged; the v11 reader resets
Dashboard to absent when loading an older envelope.

The Dashboard record persists only presentation configuration: fixed layout,
canvas dimensions/background, stable card IDs, slots, visibility, optional
titles, per-card `EditorState`, and per-card `DatasetChartMapping`. It does not
duplicate `TypedDataset` observations or persist derived statistical results.

Compatibility export to v1-v10 rejects Dashboard state and the new exploratory
chart type ordinals rather than silently discarding them.
