# PR #29 Gate B1 - Formal Text Rendering Feasibility Probe (Historical)

> Gate B1 was accepted at runtime. Gate B2 removed this fixed probe and its
> automatic Debug hook. The current shared architecture is documented in
> `PR29_TextRendererFoundation.md`; the implementation details below are kept
> only as the B1 acceptance record and are no longer the active render path.

## Status

**WAITING FOR RUNTIME ACCEPTANCE**

Build and deterministic helper tests pass. No AviUtl2 process can be launched from the automated build environment, so this document does not claim `TEXT RENDERING FEASIBILITY PASS`.

## Implemented probe

The Debug formal plugin defines `BASIC_S_TEXT_RENDERING_PROBE=1`. Release and other default configurations do not define it. The only formal hook is at the end of `FrameProcessor::Render`, after the chart canvas is drawn:

```text
canvas.Draw(renderer)
  -> TextRenderingProbe::Render(video, width, height)
```

The isolated probe performs:

```text
FILTER_PROC_VIDEO object texture
  -> ID3D11Device + immediate context + RTV
  -> IDXGIDevice
  -> ID2D1Device + ID2D1DeviceContext
  -> 512x96 DXGI_FORMAT_B8G8R8A8_UNORM texture
     (D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE)
  -> DirectWrite UTF-16 layout using temporary system family
     "Microsoft JhengHei UI"
  -> Direct2D premultiplied text rasterization
  -> dedicated D3D11 textured quad
  -> object render target with ONE / INV_SRC_ALPHA blending
```

The literal is represented with Unicode escapes in source but resolves exactly to:

```text
X = 10.5  平均 μ ± σ  測試
```

It is drawn in three rows with raster alpha 1.0, 0.5, and 0.0. A one-time staging-texture readback records maximum alpha for each row. This validates raster alpha numerically; visual fringe/composition correctness still requires Host runtime acceptance.

The textured quad is centered in object-local video space and written to the actual formal object texture. It does not use an HWND, GDI overlay, Custom Preview, screenshot, timer, or polling.

## Host font probe and ownership

Once per plugin process, the Debug probe checks:

- `FILTER_PROC_VIDEO::edit`;
- `EDIT_SECTION::get_font` function availability;
- one call to `get_font(L"Microsoft JhengHei UI")`.

The returned `IDWriteFont*` is diagnostic only. It is not used to build the layout because the SDK does not expose the Host font collection/fallback layout contract. The pointer is treated as callback-scoped and borrowed:

- no global storage;
- no `AddRef`;
- no `Release`;
- no dereference outside the immediate call scope.

SDK guarantee: the API and nullable return value exist. COM inference: an `IDWriteFont` normally participates in COM reference counting. Runtime observation: pending. Ownership remains **UNKNOWN FROM SDK** even if the runtime call succeeds.

## Runtime diagnostics

Low-frequency `OutputDebugStringW` events:

- `GET_FONT_RESULT` / `GET_FONT_SKIPPED`
- `FRAME_CONTEXT`
- `RENDER_THREAD_CHANGED`
- `DEVICE_REPLACED`
- `ALPHA_READBACK`
- `FORMAL_COMPOSITION_READY`
- failure stage plus HRESULT (`D2D_INTEROP_FAILED`, `COMPOSITION_FAILED`, etc.)

Frame context is logged on the first frame and when the device or rendering thread changes; it is not emitted on every stable frame. The first target identity is retained only as an opaque diagnostic value. No SDK texture, `FILTER_PROC_VIDEO*`, or `EDIT_SECTION*` is retained.

## Lifecycle and concurrency contract

Gate B1 intentionally has no production cache. Each call creates and destroys its DirectWrite factory, Direct2D factory/device/context, offscreen texture, SRV, shaders, buffers, sampler, and blend state. This is inefficient but isolates device ownership and prevents cross-device reuse.

- Device identity changes are detected by a locked diagnostic state.
- Every device-dependent COM object is scoped to the current call.
- The borrowed Host target texture remains callback-scoped.
- The probe has no mutable global D2D/DirectWrite context.
- Diagnostic shared state is mutex/atomic protected.
- Formal render concurrency remains **REQUIRES STRESS TEST**; build/unit tests cannot prove Host callback scheduling or immediate-context safety.
- Plugin unload has no probe-owned COM cache to clear.

Gate B2 should cache factories and immutable/device resources, but must use per-device ownership and either per-call/per-thread D2D contexts or explicit serialization. The current per-frame construction is not a production performance design.

## Alpha contract under test

Raster texture contract:

- BGRA8 UNORM;
- Direct2D premultiplied alpha;
- transparent clear;
- dedicated composition blend `SRC=ONE`, `DEST=INV_SRC_ALPHA` for RGB and alpha;
- shader opacity multiplies all premultiplied RGBA channels.

Automated helper tests confirm 100%, 50%, 0%, clamping, and non-finite input math. GPU readback will log expected approximate maxima `255`, `128`, `0` when Direct2D runs successfully. Exact antialiasing can affect maxima, so the runtime log is observation rather than a hardcoded assertion. Black/white fringe and final Host blend behavior require visual acceptance.

## CPU fallback decision

The CPU fallback was not added speculatively. The preferred GPU path compiles, but only AviUtl2 runtime can prove that the Host-created D3D device supports the required DXGI/Direct2D interop. If runtime produces `D2D_INTEROP_FAILED`, the next bounded action is the Gate A fallback probe:

```text
DirectWrite/Direct2D WIC CPU bitmap
  -> BGRA upload through set_image_resource_data
  -> SDK draw_image/draw_poly composition
```

No undocumented Host-device mutation or retry loop will be introduced.

## Automated verification

`TextRenderingProbeTests` covers:

- valid/invalid texture dimensions;
- premultiplied 100%, 50%, and 0% alpha;
- channel/opacity clamping and non-finite inputs;
- stable versus changed D3D device identity.

It deliberately does not fake:

- `EDIT_SECTION::get_font` availability;
- Host D3D/DXGI/D2D compatibility;
- actual glyph availability/fallback;
- formal frame composition;
- playback, scrub, export, resize, object switching, deletion, or shutdown.

## Runtime Acceptance checklist

Use the Debug `DataVisualization.auf2`:

1. Static frame: full `X = 10.5  平均 μ ± σ  測試` is visible in the formal video output.
2. Confirm ASCII, numeric, Traditional Chinese, `μ`, `±`, and `σ` individually.
3. Confirm the 100% row is opaque, 50% row is genuinely translucent without black/white fringe, and 0% row is absent.
4. Play the timeline: no flicker.
5. Scrub forward/backward: no disappearance or stale image.
6. Change project/output resolution: no crash and text remains bounded by the frame.
7. Switch objects: no crash.
8. Delete the Basic_S object: no crash.
9. Close AviUtl2: no crash.
10. Capture diagnostic events and confirm non-null edit/function, `get_font` result, successful D2D interop/composition, alpha readback, device/thread behavior.

Only after these pass may Gate B1 be marked `TEXT RENDERING FEASIBILITY PASS`.

## Gate B2 recommendation

After runtime acceptance, retain the proven BGRA/premultiplied textured path but replace per-frame construction with:

- shared DirectWrite factory;
- device-keyed D2D device and immutable D3D pipeline;
- safe per-call/per-thread D2D contexts;
- bounded layout/raster texture cache;
- explicit device invalidation and plugin unload cleanup;
- UTF-16 `TextRenderer` measure/draw abstraction;
- formal render-state alpha applied at composition time.

Do not start axis integration until the shared renderer and its lifecycle contract are complete.
