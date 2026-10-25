# BSPJ schema v15

Schema v15 appends Dashboard workspace placement metadata.

- Existing v1-v14 documents load with their legacy layout enum and slot order.
- New presets derive deterministic grid cells from stable card slots.
- Optional explicit placement stores row, column, row span and column span;
  stable CardId remains independent of position.
- Compatibility export to v14 rejects new presets/explicit placement rather
  than silently changing the Dashboard layout.
