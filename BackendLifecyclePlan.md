# Backend Lifecycle Plan

## Current resource lifetime

`FrameProcessor::Render()` creates one local `AviUtlRenderBackend` for each `FILTER_PROC_VIDEO` callback. The backend currently performs the following work on every callback:

- calls `set_image_data(nullptr, width, height)`;
- obtains the host-owned output `ID3D11Texture2D` through `get_image_texture2d()`;
- retrieves the D3D11 device and immediate context;
- creates one `ID3D11RenderTargetView`;
- compiles both shaders and creates the shaders, input layout, blend state, rasterizer state, and depth-stencil state;
- sets a size-dependent viewport.

It also creates an immutable vertex buffer and a temporary CPU vertex vector for every submitted primitive.

## SDK ownership constraints

The SDK documents that the texture returned by `get_image_texture2d()` remains valid only until either the next `set_image_data()` call or the end of the current filter processing. Therefore the output texture must never be retained between callbacks. Its render-target view is derived from that texture and must likewise be recreated for the current callback. `set_image_data(nullptr, width, height)` must continue to run for every callback because it establishes the Object output size.

The immediate context is reacquired every callback. The viewport and output binding are also established every callback because they are render-pass state and depend on the current output dimensions and target.

## Reuse and invalidation rules

- **Output texture / RTV:** per callback only. Reacquire after `set_image_data`; never share between objects or callbacks.
- **Device / context:** reacquire every callback. A changed device selects a different cached pipeline; a changed context is used immediately without retaining old context state.
- **Viewport / render-target binding:** recreate or set every callback from the current width and height.
- **Shaders, input layout, blend, rasterizer and depth-stencil states:** immutable and device-bound. Cache them per `ID3D11Device` for the plugin lifetime, protected by a mutex. A different device receives a separately-created pipeline. `UninitializePlugin()` explicitly clears this cache.
- **Vertex buffer:** owned by one backend instance, never shared across Objects. It is dynamic and reused by all primitive submissions within that render pass. When its capacity is insufficient, create a larger replacement buffer and retain it for the rest of the pass.
- **CPU converted vertices:** retain one backend-owned vector and reuse its capacity during the render pass.

This keeps resource ownership clear: immutable device resources may be shared safely, while every Object callback owns its output target, render target view, converted vertices, and dynamic vertex buffer.

## Failure handling

Initialization will acquire resources into local RAII (`ComPtr` / `shared_ptr`) objects and publish them to the backend only after all required steps succeed. On a failed host texture, device, context, RTV, or pipeline creation, the backend remains not-ready and rendering is skipped. No partially initialized render target state is retained.

## Expected visible behavior

The vertex shader, pixel shader, blend configuration, viewport calculation, clear color, coordinate conversion, and primitive submission remain unchanged. This PR changes resource lifetime and allocation only; it does not change chart, animation, canvas, or renderer behavior.
