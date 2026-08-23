# Object Migration Status

## Scope

PR #2 validates the MediaObject migration by static inspection and a Debug x64 build.
AviUtl2 is not installed as an executable in this environment, so host-runtime checks are explicitly marked as requiring manual validation.

## Static validation

| Area | Status | Evidence |
| --- | --- | --- |
| MediaObject registration | Verified | `MediaFilter.cpp` retains `FLAG_VIDEO | FLAG_INPUT`. |
| Shared rendering architecture | Verified | `FrameProcessor` creates `AviUtlRenderBackend`; `ChartRenderer` still receives it through `IRenderBackend`. No Chart, ChartRenderer, Canvas, animation, or UI implementation was changed. |
| Bar Chart | Verified statically | `ChartType::Bar` follows the shared `configureChart` flow and is added to the same Canvas. |
| Line Chart | Verified statically | `ChartType::Line` follows the shared flow; its lines are emitted through `ChartRenderer::DrawLine`. |
| Scatter Chart | Verified statically | `ChartType::Scatter` follows the shared flow; markers use `DrawRectangle`/`DrawLine`. |
| Polar Chart | Verified statically | `ChartType::Polar` follows the shared flow; `PolarRenderer` emits line primitives through ChartRenderer. Existing Polar axis workaround is untouched. |
| Background, grid, axes, colours | Verified statically | The existing `configureChart` calls remain unchanged and their rendering reaches the common backend. |
| Width, position, object bounds | Verified statically | Existing 600x400 output dimensions are passed to the backend; `set_default_anchor(600, 400)` remains in FrameProcessor. |
| Transparency | Verified statically | The output target is cleared to transparent and the backend enables standard source-alpha blending. |
| Animations | Verified statically | Existing AnimationExecutor -> RenderState -> ChartRenderer flow is unchanged. |
| Obsolete production draw_poly path | Removed | AviUtlRenderBackend has no `draw_poly` call; the unused AviUtlCanvas implementation was removed. |
| OfficialTest production participation | Isolated | OfficialTest source files remain as references but are not listed in the production CMake target and are not reachable from MediaFilter. |

## Requires manual AviUtl2 validation

These checks were not run and must not be treated as passed:

- Load the Debug `.auf2` as a MediaObject and confirm the default BarChart visibly renders.
- Switch Chart Type among Bar, Line, Scatter and Polar; confirm each renders correctly.
- Exercise background, grid, axes, colours, series width, markers and polar borders.
- Check 600x400 object bounds, timeline positioning, standard opacity and blend-mode controls, and transparent regions.
- Check Grow, Fade and Sweep animation modes at 0%, intermediate progress and 100%.
- Place two or more Basic_S objects on the timeline simultaneously; verify independent rendering and parameters.
- Save the AviUtl2 project, reload it, and verify all Basic_S parameter values and rendering persist.

## Remaining defects

No build or static-routing defect was found in PR #2. Runtime behaviour remains unverified until the manual checklist above is completed.

## Cleanup performed

- Removed the old `AviUtlCanvas` and `RasterRenderer` files after reference searches showed no production callers.
- Removed OfficialTest sources from the production CMake target.
- Removed the disabled OfficialTest switch from MediaFilter.
- Preserved `MigrationPlan.md`.
- Created `PR1_BASELINE.txt` because Git is unavailable and the project has no repository metadata.
## Build result

- Debug x64 build: succeeded.
- Errors: 0.
- Remaining warnings: 5 existing C4819 source-encoding warnings from `filter2.h` and existing project headers; no new warning category was introduced by this cleanup.
