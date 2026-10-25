# BSPJ schema v12

Schema v12 appends presentation-only animation refinement state:

- chart reveal mask angle in degrees;
- normalized stagger fraction and stable ordering mode;
- Dashboard card stagger fraction and ordering mode.

The project envelope and canonical Dataset/Workflow/Dashboard ownership are
unchanged. Video frames, encoder paths, temporary output and export progress
are never serialized. Readers retain v1-v11 support and initialize the new
fields to their legacy-compatible defaults. Compatibility export to v1-v11
rejects non-default v12 animation state instead of discarding it.
