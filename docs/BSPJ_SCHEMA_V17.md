# BSPJ schema v17

Schema v17 extends the v16 Dashboard record with an optional, document-owned
timeline:

- global duration in seconds and loop presentation preference;
- one optional animation track per stable Dashboard `CardId`;
- one bounded clip per track, with stable clip identity, start, duration,
  enabled state, animation type, easing, and optional custom Bezier curve.

Time is stored in seconds. The timeline is presentation state and does not
duplicate Dataset, chart, mapping, or card ownership. Preview and animation
export derive frames from this record at an explicit time.

The decoder continues to accept v1-v16. A v16 or older Dashboard receives a
three-second non-looping timeline with no tracks, preserving its static
appearance. Compatibility export to v16 rejects non-default timeline state
instead of silently discarding animation data.
