# PR #29 Gate B2 - Shared Formal TextRenderer Foundation

Status: **WAITING FOR RUNTIME ACCEPTANCE**

## Boundary and API

`TextRenderer` is a formal-output-only service. `AviUtlRenderBackend` exposes
`MeasureText()` and `DrawFormalText()` without changing `IRenderBackend`; the
Custom Preview therefore keeps its existing GDI path. No chart, axis, label,
regression, or statistical feature calls the service in Gate B2.

The reusable UTF-16 API consists of `TextDrawCommand`, `TextStyle`,
`TextMetrics`, and `TextRenderer::RenderText/MeasureText`. Positions use the
same object-local pixel coordinates as chart geometry: origin at the object
centre, +X right, +Y down. Horizontal Left/Center/Right and vertical
Top/Middle/Bottom alignment are resolved inside the renderer. The API reserves
`rotationRadians`; Gate B2 deliberately accepts only zero rotation.

An optional object-local clip rectangle is converted centrally to a D3D11
scissor rectangle. Axis callers will not need to clip glyph textures.

## Font and shaping

The backend calls `EDIT_SECTION::get_font()` in the immediate draw/measure
scope. Its `IDWriteFont*` is treated as Host-owned and borrowed: it is never
stored, `AddRef`'d, or `Release`'d. Weight/style/stretch and the family name are
read during that scope and copied into a value descriptor.

DirectWrite creates one whole-string layout against the system font collection.
This preserves shaping and system fallback for English, Traditional Chinese,
Greek symbols, ±, and R²; there is no glyph-by-glyph or ASCII-only path.

## Lifetime and device replacement

- The shared DirectWrite factory and multithreaded Direct2D factory are
  device-independent and renderer-lifetime resources.
- The D2D device/context, shaders, buffers, sampler, blend/rasterizer/depth
  states, textures, and SRVs are D3D-device-scoped.
- A changed D3D11 device identity clears all device-dependent state and the
  texture cache before rebuilding. Pure factory/layout metadata survives.
- `UninitializePlugin()` reaches
  `ClearFormalTextRendererDeviceResources()` through the existing formal
  backend cleanup.
- All COM ownership uses `ComPtr`; the shared renderer serializes mutable
  factory/context/cache use with a mutex.

## Texture, cache, color, and alpha

Text is measured first, then rasterized into the smallest padded BGRA8 texture
allowed by the safety limits (4096x2048 and at most 4,194,304 pixels).
Whitespace-only and empty input are no-ops.

The texture stores white premultiplied glyph coverage. The shader applies the
internal `0x00RRGGBB` tint and `style opacity * render-state alpha`; color and
opacity are deliberately absent from the cache key, so Fade or color changes
do not rerasterize glyphs. Composition retains the verified Direct2D
premultiplied-alpha contract (`ONE / INV_SRC_ALPHA`).

The device-scoped key contains text, copied font descriptor, font size, DPI,
and D3D device identity. A simple LRU is bounded to 128 entries and 32 MiB.
Eviction releases texture/SRV COM resources immediately.

## Probe cleanup and smoke hook

The Gate B1 fixed three-row probe, fixed 512x96 texture, readback diagnostics,
thread/device breadcrumbs, and production render hook were removed. No build
configuration draws the old fixed text.

`BASIC_S_TEXT_RENDERER_SMOKE` is a CMake option which defaults to `OFF`. When
explicitly enabled it draws only:

`Shared TextRenderer 測試 μ ± σ`

The hook exists solely for the Gate B2 manual smoke test.

## Automated coverage

`TextRendererTests` covers alignment, padded quad placement, RGB sentinel
conversion, opacity/alpha composition and clamping, cache key equality,
entry/byte LRU eviction, device identity changes, empty/whitespace no-op, and
texture dimension/pixel safety. DirectWrite measurement and true formal-frame
composition remain Host runtime acceptance items rather than fake render tests.

## Runtime acceptance still required

Build with `-DBASIC_S_TEXT_RENDERER_SMOKE=ON`, update the formal plugin, and
verify the smoke line in true AviUtl2 output for ASCII/CJK/Greek shaping,
color/alpha, playback, scrub, device recreation if available, and clean host
shutdown. Gate B2 must not be called Runtime PASS until that test is performed.
