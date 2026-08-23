# Basic_S AviUtl2 MediaObject Migration Plan

## Scope and decision gate

This document is a migration plan only. No Basic_S C++ source is changed by this step. PR #1 begins only after this plan is accepted.

## Current Basic_S rendering call graph

```text
MediaFilter::func_proc_video
  -> FrameProcessor::Process
    -> LoadImage
    -> Render
      -> Chart / Canvas / Components / Shapes
      -> ChartRenderer
      -> IRenderBackend::DrawPolygon
      -> AviUtlRenderBackend::DrawPolygon
      -> FILTER_PROC_VIDEO::draw_poly
    -> SaveImage
```

`FrameProcessor` constructs `AviUtlRenderBackend` and gives it to `ChartRenderer`. `ChartRenderer` converts rectangles and thick lines to `VERTEX_COLOR` quads. `AviUtlRenderBackend` forwards `VERTEX_TYPE::QUAD_COLOR`, four vertices, and `nullptr` texture to `video->draw_poly()`.

## Existing architecture to preserve

```text
Chart / Canvas / Components
  -> ChartRenderer
  -> IRenderBackend
  -> AviUtl-specific backend
```

Charts own layout and chart-specific geometry. `ChartRenderer` owns primitive construction. `IRenderBackend` owns platform output. This separation is appropriate and must remain unchanged.

## Official SDK paths examined

### MediaFilter.cpp

The filter sample reads an existing image with `get_image_data`, modifies CPU pixels, calls `set_image_data(buffer, width, height)`, and returns `true`. Its dimensions come from an input filter object.

### MediaObject.cpp

The MediaObject sample uses user-owned Width/Height FilterItems instead of `video->object->width/height`.

It demonstrates two materially different output families:

1. Scene drawing: `draw_image()` and `draw_poly(QUAD_TEXTURE_NORM, ..., resource)`; these return `false`.
2. Image-output rendering: `set_image_data(nullptr, width, height)` followed by either `exec_pixelshader_file()` or `get_image_texture2d()`; these return `true`.

### OfficialTexture2D.cpp

This is the official direct-render-target path:

```text
video->set_image_data(nullptr, width, height)
  -> video->get_image_texture2d()
  -> ID3D11Device / ID3D11DeviceContext
  -> CreateRenderTargetView
  -> render into that texture
  -> return true
```

## Exact differences

| Area | Basic_S | Official MediaObject image-output path |
|---|---|---|
| Output target | `draw_poly()` scene call | `set_image_data(nullptr,w,h)` then Texture2D |
| Primitive format | `QUAD_COLOR`, `texture=nullptr` | Texture2D render target or textured `QUAD_TEXTURE_NORM` |
| Output dimensions | hard-coded Frame 600x400; chart geometry 300x200 | explicit MediaObject Width/Height parameters |
| Callback result | `FrameProcessor::Process()` returns true | texture/pixel-shader samples return true after creating an image target |
| Backend responsibility | forwards AviUtl polygon call | should own MediaObject target acquisition and primitive output |

## Root cause analysis

Runtime evidence shows Basic_S reaches `AviUtlRenderBackend::DrawPolygon`, then `video->draw_poly()` returns `FALSE` for `QUAD_COLOR`, 4 vertices, and no texture.

The official MediaObject sample does not demonstrate a successful untextured `QUAD_COLOR` MediaObject path. Its `draw_poly` example uses `QUAD_TEXTURE_NORM` with an image resource. The official reliable path for programmatic MediaObject pixels is Texture2D: allocate MediaObject image output with `set_image_data(nullptr,w,h)` and draw to the returned D3D11 texture.

Therefore `draw_poly(QUAD_COLOR, ..., nullptr)` should be abandoned as the Basic_S MediaObject backend output mechanism. It is not a suitable verified path for the plugin's colored chart primitives.

## Proposed backend architecture

Keep all layers above `IRenderBackend` intact. Replace only the AviUtl backend implementation with a MediaObject Texture2D backend:

```text
Chart / Canvas / ChartRenderer
  -> IRenderBackend (unchanged)
  -> AviUtlRenderBackend (Texture2D implementation)
  -> set_image_data(nullptr,width,height)
  -> get_image_texture2d()
  -> D3D11 render target
```

PR #1 should provide a minimal `AviUtlRenderBackend` implementation that:

1. Receives explicit MediaObject output width/height from the plugin layer or FrameProcessor.
2. Calls `set_image_data(nullptr,width,height)` once per render pass.
3. Obtains the Texture2D and creates a render-target view using the SDK pattern.
4. Clears the target transparently.
5. Renders `ChartRenderer` primitives to that target.
6. Leaves Chart, Canvas, animation, and chart-specific classes unchanged.

## PR #1 implementation boundary

Expected changes are limited to:

- Plugin/FrameProcessor: provide explicit MediaObject output dimensions and create the render pass.
- AviUtlRenderBackend: replace `draw_poly()` forwarding with the official Texture2D output path.
- CMake only if D3D11 linkage or a small backend source addition is required.

No changes are planned for Chart classes, ChartRenderer's public interface, Canvas, animation, or FilterItems unless explicit output dimensions cannot be sourced without a minimal MediaObject size setting.

## Verification plan for PR #1

1. Build Debug x64 with zero errors.
2. Confirm `set_image_data(nullptr,w,h)` is called before `get_image_texture2d()`.
3. Confirm a render-target view is created successfully.
4. Render one existing BarChart through the unchanged Chart -> ChartRenderer -> IRenderBackend chain.
5. Confirm standard MediaObject controls still apply.
6. Confirm no `draw_poly(QUAD_COLOR, ..., nullptr)` remains in the active MediaObject backend path.

## Assumptions and open item

The SDK sample proves the Texture2D target lifecycle, but it does not provide a ready-made colored-quad D3D11 primitive renderer. PR #1 must implement only the minimal D3D11 primitive drawing necessary for Basic_S's existing rectangle and line quads, or reuse an already available official shader path if present in the SDK assets. That implementation detail must be settled before coding; it is not a reason to alter the chart architecture.