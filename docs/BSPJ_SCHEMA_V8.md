# BSPJ project schema v8

Schema v8 appends reproducible Dataset analysis provenance to the v7 project
envelope. Existing v1-v7 readers in the current application remain supported.

For Standalone Dataset Chart state and Workflow TypedDataset resources, v8
stores these optional fields after the existing Dataset/mapping payload:

- one typed row-filter specification;
- one typed grouping/explicit-aggregation specification;
- an ordered list of derived-column operation specifications.

Each derived-column record contains its stable operation ID, operation kind,
input stable Column IDs, finite constant, missing-value policy, output stable
Column ID, display name and optional unit. Result observations remain in the
single canonical `TypedDataset`; provenance records never contain a duplicate
Dataset.

Decoding is transactional through the existing `ProjectSerializer` and
`BasicSDocumentSnapshot` replacement boundary. Invalid enum values, missing
identities, incompatible references, malformed payloads or unsupported schema
versions reject the candidate document before live state changes.

Compatibility export to v1-v7 rejects documents containing v8 analysis state
instead of silently discarding it. A document without v8 state can still be
exported through the existing frozen compatibility codecs; Workflow Data
resource record version is downgraded to v2 for those exports.
