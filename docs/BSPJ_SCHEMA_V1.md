# Basic_S Project (`.bspj`) schema v1

This document is the completeness inventory for the first host-independent
Basic_S project codec. The normative field order is the explicit `Io(...)`
sequence in `src/Application/ProjectSerializer.cpp`; no C++ object layout,
padding, pointer, `std::any` storage, HWND, Host descriptor, or render cache is
part of the format.

## Envelope and primitive encoding

- Magic (required): eight bytes `42 53 50 4a 0d 0a 1a 0a` (`BSPJ`).
- Envelope schema (required): little-endian `uint32`, currently `1`.
- Project record schema (required): little-endian `uint32`, currently `1`.
- Integers and enum tags: fixed-width little-endian scalar representation.
- `bool`: exactly one byte, only `0` and `1` are legal.
- `float`/`double`: IEEE bit pattern in little-endian order; non-finite values
  are rejected.
- UTF-8 strings: `uint32 byteCount` plus bytes, at most 1 MiB. Wide strings are
  converted to/from UTF-8 and malformed Unicode fails closed.
- Optional values: legal Boolean presence tag followed by the value.
- Collections: `uint32 count` followed by elements. The general bound is
  10,000; tighter semantic bounds are listed below and checked before resize.
- Entire project: at most 64 MiB. Trailing bytes are rejected.

## Top-level inventory

`BasicSProjectRecord` contains required `schemaVersion`, required Single Chart
`EditorState`, and required `PersistentWorkflowDocumentRecord`. Nested record
versions are required and currently `1`.

## EditorState inventory

All actual persistent fields are encoded. Unless a tighter bound is stated,
numeric legality is enforced by `ValidateEditorState` after decode.

- Identity/layout: `chartType`, `width`, `height`.
- Background resource: enabled, UTF-8 path reference, fit mode, opacity,
  scale, background color/border color/opacity. The path is a reference, not
  embedded asset data.
- Canonical observations: data value/color/opacity, segment-start flags,
  transform/value mode; at most `XData::kCapacity` observations.
- X semantics: ordinal/explicit mode and the complete bounded X array.
- Color/opacity rules: rule tags, unified values, palette, gradient endpoints,
  index/value/center/edge opacity parameters.
- Grid/general chart layout: visibility, color, opacity, thickness, border,
  rows, columns, spacing.
- Bar: baseline mode/custom baseline, color mode, positive/negative colors.
- Line/scatter/polar: line style, marker shape/size, polar style, slice border,
  direction, inner radius, border width, start angle.
- Box plot: orientation, whisker mode, widths/cap size, fill opacity and all
  box/median/whisker colors.
- Heatmap: rows/columns, spacing/default value, label size, low/high/label
  colors, value/category/legend flags, label/reveal timing and pattern, row
  and column label collections (each at most 4,096 strings).
- Distribution/KDE: extent, all widths/opacities/colors, mean/sigma/baseline/
  fill flags, percentage presentation, fit/bandwidth modes, regions,
  boundaries and labels.
- Mean presentation: line/above-below/fill flags, style, widths/opacities and
  mean/above/below colors.
- Standard deviation: enable/mode/boundary style, multiplier, widths,
  opacities and colors.
- Regression/residual/outlier: enable/style flags, formula/R-squared/band
  flags, thresholds/sizes/widths/opacities and colors.
- Curve fitting: enable/model/fit mode, degree/window, six manual
  coefficients, curve presentation, equation/R-squared flags and position.
- Function: enable/asymptotes, input-mode tag, expression, piecewise
  definition, relation system, output range, X/domain viewport, colors,
  widths and opacities. Piecewise and relation values use their existing
  stable versioned semantic text codecs and their own branch/relation bounds.
- Axis/text: title enables/text, axis/tick/label enables, label/title color
  modes, X/Y/title positions, custom axis values, widths/opacities/sizes and
  colors.
- Animation: enabled/mode/progress/easing/reveal/grow, start/end values,
  temporal-source tag, preview duration, Host range and the complete validated
  serialized custom curve. Playback clock/frame/play-pause state is absent.

## Workflow inventory

- Document: version, required stable workflow ID, node records, connection
  records, instance records and presentation document.
- Node record: factory-kind tag, stable node ID, label and name.
- Connection: stable connection/source/target/port IDs, connection-style tag,
  route-mode tag, curve control/end points or orthogonal interior points and
  orientation flags.
- Presentation: node positions/sizes, pan/zoom, sections, membership,
  section colors/opacities/borders/title styling/collapse, connection routes,
  selection and the other fields owned by the existing explicit
  `WorkflowPresentationPersistence` codec. Its payload remains bounded by
  `kMaximumWorkflowPresentationBytes` and is decoded by that authority.
- Graph and instance consistency is verified by
  `BuildWorkflowDocumentReplacement` before a decoded snapshot is returned.

## Instance/value records

- Editor snapshot: version plus explicit tag `None` or `EditorState`. Unknown
  `std::any` values cannot be captured; unknown tags cannot be restored.
- Data resource: stable resource ID, canonical `DataSeries` X/Y points and
  optional tagged editor snapshot. Imported CSV/TSV/TXT values are therefore
  project-owned; the source file is not required after load.
- Data node: stable node ID and resource ID.
- Visual: stable node ID, chart state, style state, animation state, optional
  data/matrix bindings, dataset mapping, tagged editor snapshot and serialized
  mathematical relation.
- Chart state: chart type, width, height, polar style.
- Style state: color mode, palette, primary/border colors, border width and
  opacity.
- Animation state: enable/mode/easing/reveal/grow, start/end, temporal source,
  duration, Host range and curve.
- Matrix source: IDs, explicit matrix cells, source-mode tag, one-dimensional
  import flag and reshape source/revision/rows/columns/validation.
- Matrix operation: IDs, upstream values/references, local B and the versioned
  history. History stores operation tags, input operands, current index and
  optional latest-applied matrix; results/validation/dimensions are rebuilt.
  A `0 x 0` empty matrix is legal only as the existing missing-operand value.
  Other matrices require positive valid dimensions, finite cells and at most
  10,000 cells. History has at most 4,096 entries.
- Composite: version, stable node ID, positive canvas size and at most
  `kMaximumCompositeElements`; each element stores stable connection/source
  IDs, finite positive rectangle, z-order, visibility and 0..100 background
  opacity.
- Transition: version, stable ID, mode/progress/easing, point/integral ranges,
  duration, strategy, appearance (mode/fluidity/quality/split event/spatial
  color interaction), motion grammar and mathematical animation.
- Relation Sampling: version, stable ID and finite start/end, sampling mode,
  step/count and endpoint policy; count is bounded by
  `kMaximumRelationDatasetSamples`.

## Mathematical Animation inventory

The codec stores semantic configuration only: mode, formula construction
style, duration and step delays, frame offset, cell order, easing, temporal
2x2 transformation, presentation/view flags, object/vector/function/image
parameters, expression-valued matrices, transformation sequence and bounded
steps, calculation sequence and bounded operations, scalar/matrix/vector
sources and presentation font size. Current time/frame, timer, playback state,
evaluated geometry and render caches are never encoded.

## Resource policy

Canonical numeric/text data is embedded as semantic values. External images
remain path references in schema v1. Relative references are preserved and
are preferred when supplied relative to the project; absolute paths remain a
documented fallback. Asset embedding/packaging is not part of schema v1.

## Load and write contract

Decode builds local persistent records, then a local snapshot, then validates
the complete workflow replacement. The caller's snapshot is assigned only
after every stage succeeds. Save encodes completely before creating a unique
sibling temporary, flushes/closes it, preserves an existing destination as a
sibling backup during replacement, and restores that backup if replacement
fails. Document UI and dirty lifecycle are deliberately outside PR #97-C.
