# PR #29 Gate A — Text Rendering Architecture Audit

## Scope and evidence

This is a read-only architecture audit of the SDK and the current formal renderer. It does not add a text API, draw labels, change PR #28 data/axis behavior, or change runtime output.

Primary evidence inspected:

- `include/plugin2.h`
- `include/filter2.h`
- `src/MediaFilter.cpp`
- `src/FrameProcessor.cpp`
- `include/Rendering/IRenderBackend.h`
- `src/AviUtlRenderBackend.cpp`
- `src/ChartRenderer.cpp`
- `src/Chart.cpp`, `src/LineChart.cpp`, `src/ScatterChart.cpp`, `src/Axis.cpp`, `src/Grid.cpp`
- `src/OfficialTest/*` (project-local experiments; official provenance is not established)
- `CMakeLists.txt`

No `aviutl2_plugin_sdk.txt`, official SDK sample directory, or official text-rendering sample was found in this workspace. Their contents and any guarantees that exist only there are **NOT FOUND / UNVERIFIED**. The headers expose no SDK release macro from which the exact local SDK release can be identified, so the exact SDK version is **UNKNOWN FROM SDK FILES**.

## 1. SDK findings and the `get_font` change

The current headers confirm the changelog statement:

```cpp
// plugin2.h, EDIT_SECTION
IDWriteFont* (*get_font)(LPCWSTR font);

// filter2.h, FILTER_PROC_VIDEO
// Redundant; deprecated. Moved to EDIT_SECTION.
IDWriteFont* (*deprecated_get_font)(LPCWSTR font);
```

The current definition is `EDIT_SECTION::get_font(LPCWSTR) -> IDWriteFont*`. Its argument is an application-registered font name, not necessarily a Windows family name. It returns `nullptr` when the named font is unavailable.

Related APIs are:

```cpp
// EDIT_HANDLE
void (*enum_font_name)(void* param,
    void (*func_proc_enum_font)(void* param, LPCWSTR name));

// HOST_APP_TABLE
void (*register_font_collection)(IDWriteFontCollection* collection);
```

`enum_font_name` enumerates application font names. `register_font_collection` registers a plugin-supplied collection with the Host; it is not a getter for the Host collection. Its comment tentatively says a collection made from a shared DirectWrite factory should be usable.

### Formal processing access

`FILTER_PROC_VIDEO` contains `EDIT_SECTION* edit`. The header explicitly says that reference operations are available through it during filter processing. Therefore the formal `.auf2` callback has a possible path:

```text
func_proc_video(FILTER_PROC_VIDEO*)
  -> video->edit
  -> EDIT_SECTION::get_font(...)
```

`get_font` is observational by signature and location, but the header does not explicitly label each `EDIT_SECTION` member as reference-safe. Calling it from `func_proc_video`, including concurrent/export rendering, is therefore **REQUIRES RUNTIME PROBE** before it becomes a production dependency. New code must not use `FILTER_PROC_VIDEO::deprecated_get_font`.

### Ownership and lifetime

The SDK documents only the returned pointer and `nullptr` behavior. It does not document:

- whether the caller owns a reference;
- whether the caller must call `AddRef` or `Release`;
- the lifetime relative to the `EDIT_SECTION`, callback, project, device, or Host;
- whether the object can be cached between frames;
- whether the call and returned object are safe on concurrent render threads.

All of the above are **UNKNOWN FROM SDK / REQUIRES RUNTIME PROBE**. `IDWriteFont` is a COM interface, so normal COM behavior suggests explicit reference ownership is possible, but applying `AddRef`/`Release` here without an SDK ownership statement is only **COM inference**, not an SDK guarantee. Gate B must treat a returned pointer as borrowed and callback-scoped until proven otherwise. A global raw `EDIT_SECTION*` or global raw `IDWriteFont*` is rejected.

## 2. SDK rendering capabilities

### Direct text/font APIs

| Capability | Finding |
|---|---|
| Direct Host text drawing | **NOT FOUND** |
| Host `IDWriteTextFormat` / `IDWriteTextLayout` | **NOT FOUND** |
| Host Direct2D factory/device/context | **NOT FOUND** |
| Host registered font lookup | `EDIT_SECTION::get_font` |
| Host font-name enumeration | `EDIT_HANDLE::enum_font_name` |
| Plugin font collection registration | `HOST_APP_TABLE::register_font_collection` |

The SDK forward-declares `IDWriteFont` and `IDWriteFontCollection`; it does not provide DirectWrite layout, shaping, or rasterization services.

### D3D11 and image-resource access

`FILTER_PROC_VIDEO` exposes:

- object and framebuffer `ID3D11Texture2D*` access;
- image-resource creation and CPU upload (`create_image_resource`, `set_image_resource_data`);
- image-resource texture access (`get_image_resource_texture2d`);
- `draw_image`, textured `draw_poly`, and the corresponding `*_to_resource` calls;
- pixel/compute shader execution and predefined blend/sampler state access.

`INPUT_PIXEL_FORMAT` includes RGBA (`DXGI_FORMAT_R8G8B8A8_UNORM`) and BGRA (`DXGI_FORMAT_B8G8R8A8_UNORM`). `PIXEL_RGBA` is four byte channels in `r,g,b,a` order. Thus a supported CPU bitmap-to-resource upload path exists, and a resource can be composited with `draw_image`/`draw_poly`.

The SDK says an `ID3D11Texture2D*` returned for an image resource is valid until that resource changes or filter processing ends. This is a borrowed, short-lived pointer; it must not be retained as a cross-frame cache. The corresponding ownership rule for the object texture is not stated as a COM contract; current Basic_S obtains its device immediately and retains COM references to the device/context, not the borrowed texture.

The headers distinguish per-filter `resource:xxxx` resources from render-shared `cache:xxxx` resources. Exact cache invalidation, concurrent access, device-loss behavior, and memory budget are **UNKNOWN FROM SDK**.

### Alpha contract

The SDK documents `draw_image` alpha only as opacity in `[0,1]`. It does not state whether uploaded RGBA/BGRA pixels are straight-alpha or premultiplied-alpha, nor the exact blend equation used for image resources. That contract is **UNKNOWN / REQUIRES RUNTIME PROBE**.

Current Basic_S color primitives use straight-alpha colors with:

```text
RGB: SRC_ALPHA, INV_SRC_ALPHA
Alpha: ONE, INV_SRC_ALPHA
```

Direct2D output is normally premultiplied. Sampling that texture with the existing straight-alpha blend would multiply RGB by alpha twice. A future text path must explicitly use one of these consistent contracts:

1. premultiplied text texture plus a dedicated `ONE / INV_SRC_ALPHA` blend, multiplying both premultiplied RGB and alpha by global opacity; or
2. safely convert the bitmap to straight alpha before using the existing blend.

The recommended prototype uses the first contract. It must not silently reuse the current color-only blend.

### Threading and lifecycle

The filter headers do not state that `func_proc_video` is single-threaded. Export/render concurrency, immediate-context serialization, and font API concurrency are **UNKNOWN**. The SDK separately warns that `wait_rendering_task` can deadlock while holding read/edit locks; it is not a synchronization mechanism for the rendering backend.

Consequences for Gate B:

- no Host calls from static/global constructors;
- acquire Host font information only from a valid callback context;
- never retain `FILTER_PROC_VIDEO*`, `EDIT_SECTION*`, or SDK texture pointers after the callback;
- key GPU resources by `ID3D11Device*` and release them during plugin uninitialization/cache invalidation;
- do not share a mutable Direct2D device context across concurrent callbacks without serialization;
- probe device replacement and concurrent export explicitly.

## 3. Current Basic_S formal renderer

The formal chain is:

```text
func_proc_video(FILTER_PROC_VIDEO*)
  -> FrameProcessor::Process
  -> FrameProcessor::Render
  -> AviUtlRenderBackend(video, output size)
  -> ChartRenderer
  -> Canvas / Chart / components
  -> ChartRenderer primitives
  -> IRenderBackend::DrawPolygon
  -> AviUtlRenderBackend D3D11 triangle draw
```

`IRenderBackend` currently has only `DrawPolygon`. `ChartRenderer` turns rectangles, lines, and triangles into colored vertices. There is no `DrawText`, textured-quad implementation, text layout cache, glyph cache, or text texture cache.

Although `DrawPolygon` accepts a texture/resource name, `AviUtlRenderBackend::DrawPolygon` currently ignores that argument and supports only `TRIANGLE_COLOR` and `QUAD_COLOR`. The shader has position and color only. A formal text texture cannot be integrated merely by passing a resource name; Gate B needs an explicit textured draw capability.

`AviUtlRenderBackend` calls `set_image_data`, obtains the object texture, obtains its D3D11 device and immediate context, creates an RTV, and renders directly. Its immutable shader/pipeline objects are cached per `ID3D11Device*`; its dynamic vertex buffer is backend-instance state. The device pipeline cache is cleared in formal-plugin `UninitializePlugin`. No text/image cache exists.

The backend resets the specific D3D state it needs before each draw. It does not capture and restore a complete prior Host pipeline state. A D2D/D3D interop path must flush/finish D2D access before D3D sampling and must avoid leaving an incompatible render target or resource hazard.

### Current coordinate contract

- Chart geometry is in object-local video pixels.
- The object origin is at the output center.
- Charts are positioned at `(-chartWidth/2, -chartHeight/2)`.
- Positive X is right; positive Y is down.
- The backend maps X to `x / halfWidth` and Y to `-y / halfHeight` for D3D NDC.
- Grid, axes, lines, and scatter geometry share this object-local space.
- UI DPI is not part of formal video geometry.

A future `TextRenderer` should accept object-local pixel coordinates and map them through the same backend. DirectWrite DIPs should initially be treated as 1:1 texture pixels; any user-visible video text scale must be explicit and must not use Window DPI implicitly.

PR #28 already produces locale-independent tick strings (`std::string`) through `NumericAxis::FormatTick`, while text rendering requires UTF-16. Gate B3 should perform a deliberate ASCII/UTF-8-to-UTF-16 boundary conversion and make the renderer API UTF-16-native; it must not reinterpret narrow bytes as `wchar_t`.

## 4. Architecture comparison

| Option | SDK support | Complexity | Unicode/CJK | Quality | Performance/cache | Lifecycle/integration risk |
|---|---|---:|---|---|---|---|
| A. DirectWrite -> Direct2D -> texture -> AviUtl2 | D3D texture access exists; D2D interop is not supplied | Medium-high | Strong with proper fallback | Strong | Good with layout/texture caching | Medium-high; BGRA/D2D compatibility and alpha need probes |
| B. DirectWrite glyph geometry -> D3D | Font object access exists; no tessellation service | Very high | Shaping/fallback must be built correctly | Potentially strong | Good after substantial glyph caches | High correctness and maintenance risk |
| C. CPU rasterization -> SDK resource -> draw image/poly | Explicitly supported upload/draw path | Medium | Depends on rasterizer; DirectWrite can be strong | Good, upload-sensitive | Good for cached static labels | Lower SDK risk; alpha/upload cost still needs probe |
| D. GDI/GDI+ overlay | Suitable for Custom UI HWNDs only | Low | Mixed; GDI fallback differs | Inconsistent | Poor fit for per-frame formal output | Rejected: formal video is a texture, not an HWND/HDC |
| E. Plugin-owned D3D11 text renderer | Current backend provides a device/context indirectly | High | Strong if backed by DirectWrite | Strong | Best long-term batching/cache path | Medium-high; adds textured pipeline and device-scoped resources |

Option B is rejected for the baseline: glyph shaping, fallback, outline flattening, tessellation, antialiasing, hinting, and rotated text would become plugin responsibilities. Option D is rejected for formal rendering because drawing to an AviUtl2 or UI HWND cannot produce the formal video texture reliably.

## 5. Recommended architecture

**Recommended production target: Option E implemented with Option A's DirectWrite/Direct2D raster stage.**

In concrete terms:

```text
UTF-16 text + TextStyle + TextLayout constraints
  -> plugin-owned DirectWrite layout
  -> plugin-owned Direct2D BGRA premultiplied texture
  -> plugin-owned D3D11 SRV
  -> AviUtlRenderBackend textured quad
  -> formal object render target
```

This keeps text in the existing formal D3D render graph, provides Unicode shaping/antialiasing, supports clipping and rotation, and permits device-scoped caching. It does not depend on an HWND, screenshot, hard-coded glyph atlas, or a second chart coordinate system.

This recommendation is conditional on Gate B1 proving Direct2D interoperability with the D3D11 device obtained from the Host texture. The SDK does not guarantee that the device was created with Direct2D-compatible BGRA support. If that isolated probe fails, the approved fallback is Option C: the same UTF-16 layout abstraction rasterizes to a CPU BGRA bitmap, uploads through `set_image_resource_data`, and composites through the SDK image-resource path. The chart-facing `TextRenderer` interface must not change between these backends.

### Host font provider boundary

Use an abstraction, but do not cache Host pointers:

```cpp
struct FontRequest {
    std::wstring registeredName;
    float sizePixels;
    // weight/style/stretch in later gates
};

class IHostFontProvider {
public:
    // Callback-scoped borrowed result until SDK ownership is proven.
    virtual IDWriteFont* TryGetBorrowedFont(
        EDIT_SECTION* edit, std::wstring_view registeredName) = 0;
};
```

The render callback passes `video->edit` explicitly. The provider may query the font for the duration of that operation only. There is no global raw pointer workaround. If exact Host-registered fonts cannot be transformed into a safe DirectWrite layout without retaining the object or obtaining the Host collection, Gate B must use a stable plugin/system fallback family and mark exact Host-font parity as deferred.

### Unicode and fallback

The public rendering interface should take `std::wstring_view` (UTF-16). DirectWrite layout/shaping should perform script analysis and font fallback. One `IDWriteFont` by itself is not a complete fallback solution for Traditional Chinese, Japanese, emoji, and mixed scripts. Gate B must test at least:

- English and digits;
- Traditional Chinese;
- Japanese kana/kanji;
- mixed Latin/CJK;
- missing glyph fallback.

Using a fallback family is safe; missing fonts/glyphs must not fail plugin startup or abort a frame. Exact fallback behavior through Host-registered fonts is **REQUIRES RUNTIME PROBE**.

### Text interface and layout

Minimum shared API shape for Gate B2:

```cpp
enum class HorizontalTextAlignment { Left, Center, Right };
enum class VerticalTextAlignment { Top, Middle, Bottom };

struct TextStyle {
    std::wstring fontName;
    float sizePixels;
    Color color;
    float opacity;
};

struct TextLayoutOptions {
    HorizontalTextAlignment horizontal;
    VerticalTextAlignment vertical;
    float rotationDegrees; // baseline: 0 or -90
    PlotArea clip;
};

void DrawText(std::wstring_view text, float x, float y,
    const TextStyle&, const TextLayoutOptions&);
```

The implementation must support left/center/right, top/middle/bottom, 0-degree and -90-degree rotation, color, opacity, clipping, and UTF-16. Measurement must be separate from draw so axes can reserve margins before rendering.

### Alpha and animation

Text should flow through `ChartRenderer` or an equivalent render-state-aware façade. Its effective opacity is:

```text
style color alpha
  * text opacity
  * ChartRenderer RenderState alpha (Fade/global animation)
```

For premultiplied textures, the effective opacity multiplies both RGB and A before the dedicated premultiplied blend. Text layout/texture caches must not bake frame-varying Fade alpha into the cache key; apply it at composition time.

### Caching

Use two bounded, device-scoped layers:

1. layout/measurement cache keyed by text, font identity, size, weight/style, locale, maximum bounds, alignment, wrapping, and rotation;
2. raster/texture cache keyed by the resolved layout plus antialias mode, device identity, and pixel scale.

Do not cache frame-varying color/opacity if a mask/texture can be tinted during composition. Axis tick labels are highly reusable; regression equations and statistics annotations change only when state/data changes. Use an LRU/byte budget, clear device resources on device replacement/uninitialize, and connect later to the Host cache-clear callback if used. No borrowed SDK texture or borrowed `IDWriteFont*` may be stored in these caches.

## 6. Gate B implementation plan

### Gate B1 — isolated feasibility probe

No chart integration.

1. In a new isolated test/prototype source, obtain the per-frame D3D11 device from `FILTER_PROC_VIDEO::get_image_texture2d`.
2. Test creation of a BGRA D3D11 texture, SRV, DXGI surface, Direct2D target/device context, and DirectWrite factory/layout.
3. Render `L"ABC 0123 繁體中文 日本語"` into the texture.
4. Composite it with a dedicated premultiplied textured pipeline into the object render target.
5. Verify transparent edges, color channels, 25/50/100% alpha, -90-degree rotation, clipping, device replacement, repeated frames, export, and shutdown.
6. Separately call `video->edit->get_font` during formal processing and record availability/thread behavior without retaining the pointer. Do not infer ownership from a successful call.

Required runtime decisions: D2D compatibility, alpha convention, Host font call safety, device/context concurrency, and resource lifetime. If D2D interop fails, execute the CPU-upload fallback probe using `INPUT_PIXEL_FORMAT::BGRA` and SDK drawing.

Likely libraries for the preferred probe: `dwrite`, `d2d1`, `dxgi` in addition to existing `d3d11`/`d3dcompiler`. CMake changes belong to Gate B, not Gate A.

### Gate B2 — shared renderer

1. Add `TextRenderer`/`ITextBackend` interfaces and UTF-16 text/style/layout types.
2. Extend `AviUtlRenderBackend` with an explicit textured-quad path; do not overload the ignored `LPCWSTR texture` argument with unclear ownership.
3. Add device-scoped DWrite/D2D resources and bounded caches.
4. Add measurement, alignment, rotation, clipping, fallback, alpha composition, and failure-safe no-draw behavior.
5. Add deterministic unit tests for alignment math, cache keys, clipping rectangles, UTF conversion, and final-alpha calculation. GPU correctness remains a runtime test.

### Gate B3 — axis labels only

1. Convert PR #28 formatted tick labels to UTF-16 at one explicit boundary.
2. Measure labels before finalizing chart padding.
3. Draw X/Y tick labels using the shared renderer and the same numeric-axis positions as ticks/grid.
4. Add no regression, mean, box-plot, or other statistical text yet.
5. Verify Explicit-X and legacy/ordinal charts, negative/cross-zero/narrow/all-equal domains, CJK font fallback, Fade alpha, and export output.

## 7. Final Gate A decision

- SDK-native text drawing: **NOT FOUND**.
- Formal Host context: available as `FILTER_PROC_VIDEO::edit`, reference-only during processing; `get_font` use in this callback is **REQUIRES RUNTIME PROBE**.
- DirectWrite font lookup: available; ownership/lifetime/caching are **UNKNOWN FROM SDK**.
- Direct2D context: **NOT PROVIDED**.
- D3D11 texture access and image upload/composition: available.
- Recommended architecture: plugin-owned DirectWrite/Direct2D rasterization to a premultiplied D3D11 texture, composited by a new textured path in `AviUtlRenderBackend`.
- Required fallback: CPU DirectWrite rasterization and SDK image-resource upload if D2D interoperability is rejected by Gate B1.
- Gate A production behavior: unchanged.

