# Sector Rendering Analysis

## 1. Current sector construction

A `PolarSector` contains only start/end angle, inner/outer radius, colour, and border settings. `PolarChart::DrawChart()` converts normalized radii to pixels and sends the visible sectors to `DrawPolarSectors()`.

`DrawPolarSectors()` does **not** construct a triangle fan, polygon, or triangle list for fill. It increments the angle by a fixed `0.02` radians and calls `ChartRenderer::DrawLine()` from the inner radius to the outer radius for every increment.

## 2. Current tessellation count

For an angular span `S`, the fill invokes approximately `ceil(abs(S) / 0.02)` radial lines. Each `DrawLine()` becomes one four-vertex quad in `ChartRenderer`; `AviUtlRenderBackend::DrawPolygon()` expands that quad into two triangles. Therefore each sector produces roughly `2 * ceil(abs(S) / 0.02)` independently submitted fill triangles, with one D3D11 draw call per radial line.

## 3. Fill submission

Fill is not a single draw. It is one draw per angular sample. The backend reuses its dynamic buffer, but every sample still maps it and submits a separate triangle-list draw.

## 4. Border submission

The outer arc, optional donut inner arc, and two radial edges are drawn only after the fill loop. They are not drawn per fill triangle. The border is therefore not the cause of the interior pattern.

## 5. Vertex sharing and precision

The current fill has no shared sector vertex array. Each radial `DrawLine()` independently calculates `cos` and `sin`, and `ChartRenderer` creates a new quad. Adjacent strokes can differ slightly due to floating-point evaluation, but this is secondary to the much larger sampling gap.

## 6. Alpha blending and overlap

The D3D11 blend state is normal source-alpha blending (`SRC_ALPHA`, `INV_SRC_ALPHA`). Adjacent radial quads can overlap near the centre, and semi-transparent Fade rendering can accumulate there. However the observed strong radial gaps occur even for opaque colour: at radius `R`, the fixed angular sampling distance is approximately `R * 0.02` pixels, while each stroke is only 1px thick. For a typical 150px radius this is about 3px between strokes. Thus insufficient fill coverage is the direct cause.

## 7. Confirmed root cause and fix

The root cause is the use of sparsely sampled, 1px radial line quads as a sector fill. It is not per-triangle border rendering, D3D11 rasterizer state, or the vertex buffer.

The public rendering interface intentionally exposes lines and rectangles only, and this PR must not modify it. The minimal compatible fix is to build one shared polygon boundary per sector, then fill it using contiguous horizontal scanline spans. Each scanline is one 1px `DrawLine()`; neighbouring rows meet without the radius-dependent angular gaps. The same shared boundary is used for the sector border, eliminating repeated trigonometric evaluation for adjacent boundary edges.
