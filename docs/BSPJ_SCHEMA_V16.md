# BSPJ schema v16

Schema v16 extends the v15 Dashboard workspace record with two optional,
normalized split ratios:

- `columnSplitRatio`
- `rowSplitRatio`

An absent value preserves the selected layout preset's historical default.
The values are independent of window size and are validated as finite values
within the supported normalized range. No CardId, DatasetId, mapping, or chart
state is duplicated by these fields.

The decoder continues to accept v1-v15. A v15 Dashboard is migrated by leaving
both ratios absent. Compatibility export to v15 rejects a document containing
either ratio instead of silently discarding the resized layout.
