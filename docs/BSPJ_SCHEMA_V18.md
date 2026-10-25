# BSPJ schema v18

Schema v18 appends document-owned Dataset transformation definitions to the
existing DatasetRegistry record. A definition contains stable pipeline,
source, output and step identities plus explicit typed parameters. The
materialized output remains an ordinary derived Registry Dataset and is
recomputed and validated from the source when a document is reconstructed.

The decoder continues to accept v1-v17; those documents have no transformation
definitions. Compatibility export to v17 or earlier rejects documents with
pipelines instead of silently discarding their provenance or dependency graph.
No transient preview result or UI draft is serialized.
