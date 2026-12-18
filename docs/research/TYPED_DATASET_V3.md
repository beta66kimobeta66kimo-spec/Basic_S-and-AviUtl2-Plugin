# TypedDataset schema 3 — Phase G incremental contract

This is an internal Dataset payload revision, not a replacement Dataset authority or a new project container. Existing schema 1 and 2 remain readable. Newly constructed Dataset values use schema 3; loaded old values retain their version. The project container remains BSPJ 24. Old applications reject an unsupported inner Dataset schema rather than reinterpret new enum values. Forward opening schema 3 in an old application is not supported; retain original project backups when testing this development build.

## Representation and semantics

Enum values are appended, leaving existing numeric values unchanged. `DatasetValueType::Int64` and `Boolean` require corresponding payload tags. The existing serialized signed 64-bit slot (`temporalValue`) is reused through `IntegerValue()` / `BooleanValue()` accessors; no double conversion and no serialized field insertion occurs. The legacy field name is retained for source/binary layout compatibility; it does not assign temporal semantics to the new tags. Float64 access (`HasFiniteValue`) intentionally rejects Int64 and Boolean.

- Int64: exact signed [-2^63, 2^63-1], including values outside double's consecutive-integer range.
- Boolean: signed slot exactly 0 or 1; arbitrary integers are invalid Boolean payloads. False is a valid value, not missing.
- Missing: existing clean missing cell, no payload.
- Empty text: valid Text payload with an empty string; distinct at the model layer from Missing. Configurable CSV empty-string/missing policy is not completed by this change.
- NaN: existing Numeric `Undefined` status. Infinities remain their separate signed statuses.
- Invalid: new explicit `Invalid` status, original input lexeme in textValue, Numeric inactive tag, zero numeric/signed slots. It is not NaN or Missing. Invalid parser input is still rejected atomically by the current editor/importer; it is not silently committed as an Invalid cell.

Schema 1/2 reject new physical types and Invalid status. Validation rejects cross-type payloads, malformed Boolean values and nonzero inactive payloads.

## Parsing, presentation and publication

Draft Int64 editing uses `from_chars<int64_t>`; overflow, fractional and trailing input fail without mutating the cell. Boolean editing/import accepts only lowercase `true`, `false`, `1`, `0`. Missing remains an explicit separate operation. Formatting uses integer decimal conversion and canonical true/false strings.

Typed CSV import has explicit Int64/Boolean overrides. Auto inference selects Int64 when a fully integral column requires precision beyond 2^53 and fits Int64; mixed decimal/large-integer or out-of-range columns retain text. Existing small-integer auto inference stays Numeric for compatibility. Explicit Numeric import rejects integer lexemes beyond the consecutive-double range instead of silently rounding; this conservative rule also rejects some individually representable large integers. Scientific notation and broader exact-decimal inference are not covered by the integer-lexeme rule and need a separate policy.

The import dialog exposes these overrides. Registry draft/Apply and serializer preserve new values through the existing authority. New types are not automatically eligible for every existing Float64-only statistics/chart operator: those adapters require explicit lossless conversion/unsupported-result coverage before G.1/G.5 can be called complete. No statistical formula was changed.

## Evidence and remaining work

Focused tests cover a value above 2^53, INT64_MIN, overflow, fractional edit rejection, Boolean rejection, schema 2 acceptance/rejection, invalid-vs-NaN-vs-missing and project round-trip. Full workflow/operation/export adapters, configurable missing policy, additional dataset metadata, column-batch contracts, COW and UI runtime checks remain pending. This contract is Basic_S-specific implementation work; no external algorithm/library adoption or new literature claim accompanies it.
