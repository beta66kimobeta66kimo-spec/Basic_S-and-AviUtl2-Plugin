# Phase G production storage checkpoint — ADR-G03

## Authority and actual storage

DatasetRegistry remains canonical. TypedDataset metadata and cells retain their logical definitions. `TypedDataset.rows` now uses `DatasetRowStorage<DatasetRow>`, a value-semantic compatibility adapter holding shared row chunks of at most 256 rows. This is a row-COW pilot, **not** a claim to have installed a fully columnar canonical engine. No external library is introduced.

Copying an unborrowed Dataset shares row chunks, including through Registry copies, draft creation, read snapshots and existing document history. Single-cell draft edits copy one row into a local value and replace it through `ReplaceRow`; a shared target chunk is detached, while other chunks stay shared. Metadata vectors remain ordinary values and are copied separately. Existing row-index/range/sort callers use the adapter's iterators.

Legacy mutable references need a conservative rule: obtaining Row& marks its chunk borrowed. A later Dataset copy deep-copies that chunk, so a retained Row& cannot modify the copied version. The newly copied chunk has no escaped references and can subsequently share. This protects references acquired **before** snapshot creation, which ordinary detach-on-write wrappers miss. Non-const read loops can mark chunks borrowed unnecessarily; this is safe but may reduce sharing. `shared_ptr` does not permit concurrent writes; Registry and draft mutation remain owner-thread operations.

Row append detaches a shared tail chunk; row deletion/filter compaction currently rebuild rows with an exception-safe candidate. `EraseIf` may allocate a candidate even if no rows are removed. Sort can touch every chunk. No constant-cost claim for these operations. The old `std::vector<DatasetRow>` representation is retained as the independent benchmark baseline; a runtime-selectable flat backend is **not** implemented yet. This remains a G.2 acceptance gap rather than a hidden fallback claim.

## Batch access and serialization

256 rows is a conservative initial copy bound, not a demonstrated optimum. `DatasetRowStorage::kChunkRows` is one compile-time tuning point; changing it requires rebuilding and measurement but does not change the serialized row format. Runtime chunk-size selection is not implemented. String allocations and row width affect the actual byte cost.

`TypedDatasetTests` retains 64 versions while two background readers scan immutable snapshots and foreground edits cross rows 255/256 and another chunk. It checks unchanged-chunk identity, append, cross-boundary erase, old values, stable row IDs and snapshots after history disposal. This is an isolation/lifetime test, not a long-duration RAM benchmark. Each shared touched chunk copies on its first write; deletion rebuilds rows. Column projections allocate an entire payload/status vector, including string copies, with no cross-version cache.

`DatasetReadSnapshot::Rows(first,count)` now returns at most the remainder of one physical chunk. Callers must advance by the returned span length, not the requested length. `DatasetColumnSnapshot::Capture` walks these spans once and materializes a const typed contiguous vector plus one status per row. Int64/Boolean/Temporal use int64 vectors; Float64 uses double; text/category uses strings. The column metadata identifies the interpretation. Requesting a double span from an Int64 projection fails. Non-valid slots must not be interpreted as observations; Invalid raw lexemes remain in the authoritative row Dataset, not the numeric projection.

Projection construction is O(rows) and separately measured. Repeated scans avoid per-row chunk lookup; there is no persistent mutable second Dataset authority or implicit cross-revision cache. Large projections still need AREM budgeting before background integration.

The serializer emits the same row count and field sequence as the preceding schema-3 implementation. Reading builds chunks privately; writing copies one row at a time so archive APIs do not expose mutable references into shared storage. No additional BSPJ or inner Dataset schema change is caused by this physical storage change. Schema 1/2/3 round-trip and value-preserving migration tests are in DatasetRegistryTests; unknown schema safe rejection already has decoder coverage in ProjectSerializerTests and Registry validation coverage.

## Evidence and attribution

This is Basic_S-specific implementation of conventional COW/immutable snapshot techniques, motivated by ADR-F02 and BENCH-F01; no originality claim for COW itself and no external algorithm copied. No new literature is claimed read. ADR-G01's original deep-copy capture limitation is superseded for unborrowed row chunks; metadata and borrowed chunks still copy.

- TypedDatasetTests checks actual shared addresses, one of four chunks detaching after edit, escaped-reference safety, chunk boundary spans and structural edit isolation.
- DatasetRegistryTests checks real draft/Apply/history sharing and isolation, metadata Undo/Redo, exact int64 projections, schema 1/2/3 and statuses.
- BENCH-G01 uses the production headers, same Row representation, observable modification/readback, optimized build and raw CSVs: [method and limits](benchmarks/phase_g/README.md).

Remaining G.2 acceptance: complete allocator/copy accounting, real Apply/Undo latency and retained-history RAM, flat-backend selection, larger/wider workloads and UI/runtime acceptance. G.3 resource scheduling is not implemented by this storage change.
