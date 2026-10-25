# BSPJ project schema v9

Schema v9 appends an explicit chart-source selector to each persisted
`DatasetChartMapping`.  The selector identifies which transient analysis
result is presented:

- original Dataset;
- Dataset with ordered derived columns;
- filtered Dataset;
- grouped/aggregated result.

The selector stores only a typed enum.  The selected result is rebuilt from
the canonical `TypedDataset` plus the schema-v8 operation, filter and grouping
specifications; no derived presentation Dataset is serialized.

Schemas v1-v8 remain readable.  Older documents default to Original, except
that a schema-v8 mapping which unambiguously references an operation output is
migrated to Derived.  Compatibility export to a schema before v9 rejects a
non-Original selector instead of silently changing the chart's meaning.

Decode remains transactional.  Invalid selector values and unavailable
analysis results reject the candidate document before the live document is
replaced.
