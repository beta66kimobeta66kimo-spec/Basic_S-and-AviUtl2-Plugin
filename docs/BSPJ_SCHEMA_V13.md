# BSPJ schema v13

Schema v13 extends the existing `EditorState` record with presentation-only
state.  It does not change TypedDataset, DatasetChartMapping, Dashboard, or
Workflow ownership.

Persisted fields are chart title/subtitle typography, legend layout, outer
padding, the Box Plot Tukey-whisker multiplier, and independent visual styles
keyed by stable resolved-series identity.  Each series style stores stroke,
fill, marker, and visibility values; array position and localized names are
not identities.

Readers of v1-v12 supply the established presentation defaults (automatic
legend, no headings, k=1.5, and no custom per-series styles).  Writers reject
requests to encode v13-only values into an older schema.  Gallery search,
selection hover, Preview caches, and the machine-local FFmpeg path are never
stored in `.bspj`.
