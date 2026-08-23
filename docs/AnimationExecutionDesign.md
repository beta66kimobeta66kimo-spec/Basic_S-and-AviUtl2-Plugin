# Animation Execution Design

This document describes the design for the first executable animation pipeline without implementing animation behavior.

## 1. AnimationContext flow through the rendering pipeline

`AnimationContext` is created at the start of rendering, typically by `FrameProcessor` or a future animation coordinator.
It carries progress, curve, and strategy metadata without changing geometry.

Flow:

- `FrameProcessor` obtains animation settings and populates `AnimationContext`
- `FrameProcessor` calls `Chart`
- `Chart` produces immutable `Geometry`
- animation execution uses `AnimationContext` to drive render-time state
- final `RenderState` is passed to `Renderer`

```mermaid
flowchart TD
    FP[FrameProcessor] --> AC[AnimationContext]
    FP --> Chart
    Chart --> Geometry[Geometry (Immutable)]
    AC --> AnimationEngine[Animation Strategy / Execution]
    Geometry --> AnimationEngine
    AnimationEngine --> RS[RenderState]
    RS --> Renderer
    Geometry --> Renderer
```

## 2. How AnimationCurve transforms progress

`AnimationCurve` is a metadata enum that describes how raw progress should be interpreted.

- `Linear`: progress is used as-is.
- `EaseIn`: progress accelerates from slow to fast.
- `EaseOut`: progress decelerates from fast to slow.
- `EaseInOut`: progress eases both into and out of the movement.

In the design, `AnimationCurve` does not implement a function yet.
It is a future hook for curve transformation.

## 3. How AnimationStrategy consumes the curved progress

`AnimationStrategy` selects the animation type for the current rendering pass.
The strategy is evaluated after the curve has transformed raw progress.

- `None`: no animation is applied; render state remains default.
- `Grow`: the curved progress is interpreted as a growth factor.
- `Sweep`: the curved progress is interpreted as a sweep fraction.
- `LeftToRight`: the curved progress is interpreted as a horizontal reveal.
- `Fade`: the curved progress is interpreted as opacity change.

The strategy consumes the curved progress and maps it into `RenderState` values.

## 4. How RenderState is generated

`RenderState` is derived from the combination of:

- `AnimationContext.progress`
- `AnimationContext.curve`
- `AnimationContext.strategy`

A future execution layer will use the strategy and curve metadata to produce a `RenderState`.
For example:

- `reveal` is determined by the curved progress for visibility-based strategies
- `alpha` is determined by progress for fade strategies

This design ensures `RenderState` remains minimal and renderer-facing.

## 5. How Renderer consumes Geometry and RenderState without modifying Geometry

The renderer receives two separate inputs:

- immutable `Geometry`
- immutable or read-only `RenderState`

The renderer uses `Geometry` to draw shapes and uses `RenderState` to adjust the drawing parameters.
It does not alter geometry data.

Example responsibilities:

- `Geometry` describes points, lines, shapes, and layout
- `RenderState` describes how much of the geometry should be visible and with what alpha

The renderer may apply `RenderState.alpha` when setting color opacity.
It may use `RenderState.reveal` to clip or limit drawing, but it never mutates the geometry objects themselves.

## 6. Why Geometry remains immutable

Immutable geometry keeps the animation layer separate from the charting layer.

Benefits:

- Charts continue producing stable, reusable geometry
- Renderers remain focused on drawing, not data mutation
- Animation can be applied as a render-time overlay
- Future strategies can reuse the same geometry without copy semantics

This design enforces a clean separation between data generation and animated presentation.

## 7. Why Grow animation is selected as the first implementation

`Grow` is the most natural first step because it maps directly to existing chart reveal concepts.

- bars, lines, and sectors already have a notion of partial visibility or size
- it can be implemented by adjusting render parameters rather than geometry
- it is easier to test without changing the chart or renderer contracts

This makes `Grow` a strong candidate for the first executable animation strategy.

## 8. Future extension plan for Sweep, Fade and LeftToRight

### Sweep

- use curved progress to reveal geometry along an angle or timeline
- keep geometry immutable and apply reveal logic at render time

### Fade

- use curved progress to set alpha in `RenderState`
- renderer uses alpha to modulate color opacity

### LeftToRight

- use curved progress to define a horizontal reveal boundary
- renderers interpret `RenderState.reveal` as a left-to-right cutoff

All future strategies should:

- consume `AnimationContext`
- produce `RenderState`
- leave geometry unchanged
- leave renderer interfaces unchanged

## Summary

This design keeps the existing rendering pipeline untouched while introducing a minimal animation metadata and state layer.
The first executable implementation can be built around `AnimationContext`, `AnimationCurve`, `AnimationStrategy`, and `RenderState` without implementing animation behavior yet.
