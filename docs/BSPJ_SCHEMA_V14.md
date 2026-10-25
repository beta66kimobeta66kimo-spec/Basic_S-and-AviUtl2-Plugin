# BSPJ schema v14

Schema v14 adds the canonical multi-Dataset registry to the existing project
envelope. Each Dataset record stores a stable `DatasetId`, display name,
revision, complete `TypedDataset` payload, deterministic order and derived
consumer dependencies. Consumer bindings cover the Main Chart, Main Analysis,
Statistical Inference, Dashboard cards and Workflow resources.

The Dataset registry is decoded and validated as part of the complete project
candidate before the live document is changed. A malformed Dataset, duplicate
identity, unresolved binding, unsupported typed payload or invalid Workflow
resource reference rejects the entire load.

For v13 and older input, migration assigns identities from legacy storage
locations (`main.dataset` and each distinct Workflow resource identity). It
never deduplicates by label or payload, so two equal legacy payloads remain two
independent Dataset records. Legacy `DataSeries` records remain legacy series.

The chart Dataset snapshot retained by the established editor contract is a
derived presentation/edit candidate. All production commits synchronize its
payload through the registry in the same document-history checkpoint; it is
not an independently committed Dataset authority.
