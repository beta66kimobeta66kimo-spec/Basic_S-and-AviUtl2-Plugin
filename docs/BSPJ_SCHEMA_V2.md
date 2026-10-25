# Basic_S Project (`.bspj`) schema v2

Schema v2 keeps the v1 BSPJ envelope, primitive encodings, bounds, explicit
field codecs, transactional decode, and sibling-temporary save contract.  The
envelope version is now `2`; the project/workflow records remain version `1`
because their layouts did not change.

The only v2 record extension is the Workflow Data resource.  It now stores:

1. stable `ResourceId`;
2. Data-resource record version (`2`);
3. explicit discriminator (`DataSeries` or `TypedDataset`);
4. exactly the selected payload;
5. the existing tagged editor snapshot.

The discriminator is authoritative.  Numeric arrays are never inspected to
guess whether a resource is a legacy Series or a Dataset.  A schema-v1 file is
decoded by the frozen v1 Data-resource layout and remains a `DataSeries`.
New files are written only as schema v2.

## TypedDataset payload

The Dataset codec writes semantic values in a fixed little-endian field order,
never C++ aggregate bytes:

- TypedDataset schema version, source ID, Raw/Derived origin;
- stable column IDs, display names, semantic roles and physical types;
- optional unit, category stable IDs/labels and explicit vector order;
- temporal subtype (`InstantUnixNanoseconds`, `DateDaysSinceUnixEpoch`, or
  `DurationNanoseconds`);
- stable row IDs and row provenance;
- per-cell status, payload kind, numeric/text/category/temporal payload;
- lineage entries and optional original observation count.

Current record count and derived record count remain deterministic values of
the canonical rows/origin (`TypedDataset::Cardinality()`), rather than a
second stored authority.  Unknown original observation count is encoded by an
absent optional value.

Undefined and positive/negative infinity are explicit cell-status tags.  They
do not serialize a non-finite IEEE value.  Malformed enum tags, mismatched
physical types/payloads, invalid category references, duplicate identities,
unsupported Dataset schema versions and dirty inactive payloads fail decode.

## Compatibility and commit boundary

- v1 BSPJ files continue to load as unchanged legacy `DataSeries` resources.
- v2 readers reject unknown envelope and Data-resource versions.
- A decoded Dataset is validated before the candidate Workflow snapshot is
  built.
- Graph/resource/reference consistency is validated on a complete replacement
  model before the caller's snapshot changes.
- Live document restore continues rebuilding into the existing
  `WorkflowCanvasModel`, `WorkflowRuntime`, and `WorkflowInstanceStore`
  objects, preserving evaluator non-owning pointer validity.

Schema v1's complete unchanged field inventory remains documented in
`BSPJ_SCHEMA_V1.md`.
