# Polar Controls Plan

## Current geometry

`PolarChart::BuildSectors()` converts each value to `value / total * 2π` and accumulates it from `0` radians. Coordinates are emitted as `(cos(angle), sin(angle))`; because AviUtl output Y increases downward, the current increasing-angle path is visually clockwise. Pie sectors currently have normalized outer radius `1`, while Rose sectors use `value / maxValue`. During drawing, Pie becomes a full-radius sector and Rose retains its value-scaled outer radius. Every sector currently has an inner radius of zero.

`PolarChart::DrawChart()` applies `RenderState::reveal` by taking the first `floor(reveal * sectorCount)` sectors. Thus the existing Polar animation is a data-order reveal of complete sectors, not angular clipping.

## Pie and Rose

Both styles share data-order angle allocation, colours (first sector from Series Color, remaining sectors from the palette), slice borders, centre, padding, and reveal. Their difference is only outer radius: Pie is constant and Rose is value scaled.

The new Start Angle and Direction apply before sector construction, so they affect both styles equally. Direction changes the sign of the angle increment. The sector vector remains in source-data order; therefore reveal always exposes the same data sequence, while its visual expansion follows the selected direction.

## Inner Radius scope

Inner Radius is a 0–95 percent control. It is applied to Pie as a fraction of the available outer radius, creating a donut without allowing an inner radius equal to or larger than the outer radius. Rose deliberately continues to use zero inner radius in this PR. A constant percentage would create rings with different absolute hole sizes on its value-scaled petals, and that is not part of the existing Rose geometry contract.

## Minimal implementation

- Add three Polar FilterItems at the end of the existing Polar group, leaving all existing items in their current order.
- Add `PolarDirection`, Start Angle, Direction, and Inner Radius configuration to `PolarChart`; it remains independent of `FilterItems`.
- Inject those values only in the Polar branch of `FrameProcessor`.
- Make `PolarRenderer` support ascending and descending angular spans and draw the donut inner border arc when needed.
- Keep the renderer, D3D11 backend, animation system, palette rule, and all non-Polar charts unchanged.

## Default compatibility

Start Angle defaults to `0`, Direction defaults to Clockwise (the current positive screen-angle direction), and Inner Radius defaults to `0`. Therefore default Pie and Rose sector positions and appearance remain unchanged.
