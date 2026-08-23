# Basic_S UI Status

## SDK capability result

`FilterItems.cpp` does not exist in this project; all FilterItem declarations and the fixed `ItemList` are inline in `include/FilterItems.h`.

The supplied AviUtl2 SDK does **not** expose a FilterItem runtime visibility API, a FilterItem enable/disable API, or a FilterItem UI refresh API.

- `FILTER_PLUGIN_TABLE::items` is a pointer to the plugin's static, null-terminated item list.
- `FILTER_ITEM_TRACK`, `CHECK`, `COLOR`, and `SELECT` expose a type, name, value, and static configuration only. None contains a visible/enabled state or a host item handle.
- `FILTER_ITEM_GROUP::default_visible` is a constructor-time, const initial display state for a group; it is not a mutable per-chart visibility API.
- `FILTER_ITEM_BUTTON` supplies only a button callback.
- `plugin2.h` layer enable APIs apply to timeline layers, not FilterItem controls.
- Official `MediaObject.cpp` defines one fixed `items[]` list and provides no dynamic FilterItem UI example.

## Strategy used in this PR

Strategy **C**: retain the fixed UI list, names, order, defaults, and serialization layout. No custom UI workaround, runtime hide/show, or disabled-control simulation is introduced.

The existing groups provide the minimal organization: Chart, Data, Appearance (Background/Grid/Axis), Series/Marker, Animation, Bar, Line, and Polar. Chart-specific values remain visible because the SDK cannot safely change their visibility or enabled state at runtime.

To preserve the intended responsibility boundary, existing Line/Scatter reads of FilterItems were moved to `FrameProcessor`. `FilterItems` now remains the UI/value source, and FrameProcessor applies those values to the selected chart. This does not change rendering geometry, animation algorithms, FilterItem values, or UI order.

## Current FilterItem classification

| FilterItem(s) | Classification | Actual consumers |
| --- | --- | --- |
| Type | Common | FrameProcessor selects Bar, Line, Scatter, or Polar. |
| Width, Height | Common | FrameProcessor output size, D3D target, anchor, and Auto Fit layout. |
| Count, Value 1–5 | Common | All four chart types. |
| Color | Common series colour input | Bar, Line, Scatter; Polar receives it but currently renders its fixed palette. |
| Width (Series) | Shared, partial | Bar width factor and Line width; Scatter and Polar intentionally ignore it. |
| Background Color/Opacity/Border Color/Border Thickness/Border Opacity | Common | All chart classes. |
| Grid Visible/Color/Opacity/Rows/Columns/Thickness | Shared, partial | Bar, Line, Scatter layouts; Polar receives values but currently has no Polar-specific grid layout. |
| Axis Color/Thickness/Opacity | Shared, partial | Bar, Line, Scatter; Polar axis opacity is currently overridden to zero by existing FrameProcessor logic. |
| Visible/Shape/Size/Color (Marker) | Line + Scatter | Passed by FrameProcessor to those charts. |
| Animation Enabled/Animation/Progress | Common | FrameProcessor -> AnimationExecutor -> RenderState. |
| Spacing/Grow Mode | Bar only | BarChart. |
| Style | Line only | LineChart. |
| Polar Style/Slice Border/Border Color/Border Width | Polar only | PolarChart. |

## Existing inactive or historical behaviour

- The animation select entry `SectorGrow` and `Grow` both map to Grow; `Left To Right` currently maps to None in FrameProcessor. No value or behavior was changed in this PR.
- Polar `SetSeriesColor()` is currently not reflected by `BuildSectors()`, which uses its fixed palette.
- Polar Grid/Axis configuration is accepted by PolarChart, but PolarChart does not override layout for those components; FrameProcessor also deliberately forces Polar axis opacity to zero. These are pre-existing rendering concerns and are outside this UI-organization PR.

## Future chart-specific controls (not implemented)

- Bar-only value-label options already exposed by BarChart.
- Polar inner radius and start angle.
- Chart title and legend.
- Additional animation modes.

## Manual acceptance checklist

- Switch Bar, Line, Scatter, and Polar one at a time; common controls must remain available.
- Confirm the fixed UI still shows Marker controls for Line/Scatter, Bar controls for Bar, Line Style for Line, and Polar controls for Polar; the SDK cannot hide or disable non-applicable controls.
- Confirm existing values/defaults remain unchanged after changing Chart Type.
- Save and reopen an AviUtl2 project; confirm all Basic_S settings persist.
- Duplicate a Basic_S object and confirm the two objects retain independent settings.
