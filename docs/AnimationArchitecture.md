# Animation Architecture

## Overview

This document defines the minimal animation architecture foundation for the project.
The goal is to introduce architecture only, without implementing any animation behavior.

## Architecture Pipeline

```mermaid
flowchart TD
    FrameProcessor --> Chart
    Chart --> Geometry[Geometry (Immutable)]
    Geometry --> Strategy[AnimationStrategy]
    Strategy --> RenderState
    RenderState --> Renderer
```

## Responsibilities

- FrameProcessor
  - Provides the entry point for rendering.
  - May supply animation-related settings in the future.
  - Does not perform animation logic.

- Chart
  - Generates geometry for rendering.
  - Does not know about animation.
  - Does not mutate geometry for animation.

- Geometry
  - Remains immutable.
  - Represents the final data passed to rendering.

- AnimationStrategy
  - Selects how animation may be applied in the future.
  - Defined only as an enum in this PR.

- AnimationContext
  - Carries progress, curve, and strategy metadata.
  - Does not implement animation behavior.

- RenderState
  - Holds rendering parameters such as reveal and alpha.
  - Keeps renderer-facing state minimal.

- Renderer
  - Draws geometry only.
  - Remains unaware of animation.

## Immutable Geometry Principle

Geometry objects must never be mutated by animation code.
Animation architecture should operate on metadata and render state, not by changing geometry data.

## Core Types

### AnimationContext

```cpp
struct AnimationContext
{
    float progress = 1.0f;
    AnimationCurve curve = AnimationCurve::Linear;
    AnimationStrategy strategy = AnimationStrategy::None;
};
```

### AnimationCurve

```cpp
enum class AnimationCurve
{
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut
};
```

### AnimationStrategy

```cpp
enum class AnimationStrategy
{
    None,
    Grow,
    Sweep,
    LeftToRight,
    Fade
};
```

### RenderState

```cpp
struct RenderState
{
    float reveal = 1.0f;
    float alpha = 1.0f;
};
```

## Future Extension Notes

- Actual animation algorithms will be implemented in later PRs.
- This PR introduces only the shared foundation and type definitions.
- Future work may add animation execution layers, but only after this minimal architecture is accepted.
