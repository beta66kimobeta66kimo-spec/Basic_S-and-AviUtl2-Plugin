# hMapRail · native Mind Map evidence · 2026-12-16

[Reference, full shortcut table and before/after review](../../../../../design/MIND_MAP_FLOATING.md) · [Dashboard, Math Pad and selection evidence](../interaction/README.md)

These are historical observations from the 2026-12-16 Release build. The
documentation audit checked file identity only. For the original samples,
P50/P95/max and process trace, use the private local research archive.
In the [evidence index](../../../EVIDENCE.md), use the project key prefix
`docs/research/benchmarks/phase_h/maturity/mindmap/` followed by
`checked.csv`, `summary.csv` or `release.log`. These are inventory IDs.
The repository omits the raw captures.

## Replay

Windows 11, i5-12450HX (12 logical processors), approximately 15.7 GiB usable, x64 MSVC Release, shared interactive desktop with uncontrolled power, thermal and foreground load. Run from repository root on an isolated desktop. Use a disposable copy and a fresh result name. The driver creates a disposable BasicS process, temporarily switches theme/language there and discards only its own unsaved synthetic document. Do not interact with that test process. No clipboard access. The pure test binary has the same production window procedure compiled with runtime diagnostics enabled.

```powershell
cmake --build build_pr120 --config Release --target BasicSStandalone MindMapWindowRuntimeTests
ctest --test-dir build_pr120 -C Release -R MindMap --output-on-failure
$dir = (Resolve-Path docs/research/benchmarks/phase_h/maturity/mindmap).Path
$env:BASICS_MAP_BENCH = '1'
try {
    & build_pr120/Release/MindMapWindowRuntimeTests.exe | Set-Content -Encoding Ascii "$dir/replay.csv"
} finally { $env:BASICS_MAP_BENCH = $null }
# summarize.py writes summary.csv. Use a copy of the evidence folder for new runs.
python "$dir/summarize.py" replay
# Historical comparison also requires archived prePan.csv, visible.csv and checked.csv.
# In a fresh Windows PowerShell process
Add-Type -TypeDefinition ([IO.File]::ReadAllText("$dir/Map.cs")) -ReferencedAssemblies System.Drawing
[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path, "", "$dir/replay", $true)
```

## Timing interpretation

Synthetic star, one root and remaining nodes as children laid out in 8 columns with long crossing links. Per size and operation one warm-up then 30 interleaved runs. Pan includes H, drag and V. Node drag moves the root by ±8 px and commits history. Zoom pair is two opposite wheel events. Select-all uses the canvas command on visible (uncollapsed) nodes including those beyond viewport. Clear happens between samples. Resize alternates widths, dock changes sides. Dispatch, return after RedrawWindow and first DwmFlush are cumulative ms from operation start. These are native message probes, not physical input, GPU scanout, settled animations or frame-rate estimates. CPU is process CPU ms with coarse clock granularity. Process peak working set accumulates across sizes. P95 nearest rank, no P99 claim.

**checked.csv** records 744/744 trials (including warm-ups) with one WM_PAINT each, client width 1176–1192 px, height 781 px and successful DWM fences. P95 through fence in ms follows.

|Nodes|Pan|Drag|Change side|Resize|Select all|Zoom pair|
|---:|---:|---:|---:|---:|---:|---:|
|10|11.60|15.54|17.50|21.37|20.39|9.77|
|100|18.24|21.03|18.69|27.17|32.70|16.07|
|500|28.31|42.71|30.80|35.83|55.70|26.81|
|1,000|41.47|62.78|41.48|43.69|83.04|41.24|

GDI 77, handles 202–204 overall. Peak working set 67,411,968 bytes. At 1,000 nodes working set ranged 24.35–51.47 MB while growing document history. Long-term leak freedom is unverified. **CONDITIONAL** for smooth continuous interaction. prePan.csv is the earlier rail implementation before the paint/gesture changes, not the original horizontal UI. Its 1,000-node P95 pan/drag/select-all fences were 534.31/534.78/937.07 ms. No client-size or paint counters in prePan. visible.csv is an intermediate run with suspicious sub-ms paint deltas near the end, excluded from final acceptance. Neither earlier run establishes a controlled speedup ratio. Follow up with matched desktop load, frame capture, long drag series, dense connector clipping and history growth inspection.

**release.log** measures the actual app with 6 nodes and 30 warmed samples after one warm-up, in a smaller window. Mode H, V, side switch and fold/expand P50/P95/max through fence were 9.03/10.18/11.04, 8.63/10.31/10.90, 9.41/16.18/16.42 and 9.76/20.64/23.52 ms. These command probes do not cover individual mouse-down latency. release-compact.png denotes folded controls, not a density setting. modern-* and native-* are development iterations. Only release-* represents the final GUI. Before captures have Inspector closed. After captures open it to check usable space.

## Acceptance and open checks

- **PASS for exercised paths** in the focused fixtures. Production link creation with L and clicks, Undo/Redo, search focus, cancellation of captured pan, dock/fold bounds, node and connector editing, existing page and history checks, 200 render checks across both themes and four states. The original fixture's two-edge selection assertion failed once when sharing state with new checks. The new fixture uses a separate controller/document/window. The original assertion is retained. Serializer tests exercise links and compatible schemas. No project format change.
- **CONDITIONAL** for visual fidelity. Captured dark/light, Chinese/English, right, folded, small and keyboard views using PrintWindow. Esc closed the Chinese dialog. Confirm physical shortcuts during continuous edits, tooltip positioning, distinct enabled/disabled states, tabs, hover and focus manually.
- **MANUAL PENDING** for 100/125/150/200% multi-monitor transitions, IME composition, real keyboard focus cycles, all command latency tails, per-operation presentation times for edit/delete/link/Inspector/F1 and workspace transitions, long-running handles and memory, existing user projects and end-to-end native file dialogs.
- In a disposable project add a root, Tab twice, Enter, F2 a Chinese title, Ctrl+F find it and press Esc. Link two different nodes with L. Select the line and modify routing. Undo and redo, delete only the reference and undo. Verify both nodes and parent edge survive. Ctrl-click two nodes and group/ungroup. Copy, duplicate and undo. Pan with H and Space, zoom, Home, dock right, fold and expand. Open F1 during selection, press Esc and check focus. Save as a new file, close, reopen and verify names, page, geometry, image, table, link and routing. Repeat in both themes and densities at each DPI. Keep the project and evidence local.


## hMapFlow · 2026-12-16

Native map build after rail changes, before the final Dashboard cache change.

The same private inventory prefix identifies the original comparisons.
Light and dark use `refined-light.png` and `refined-dark.png`, right dock
uses `refined-right.png`, folded uses `refined-compact.png`, and small uses
`refined-small.png`. The English overview is `refined-keys.png`. Chinese
view and overview use `refined-zh.png` and `refined-zh-keys.png`.

Folded is not a density test. See mapRefineFocus.log and ../interaction/railFlowTests*.log. The runtime suite exercises link picking/deletion and history, editing, search, tools, F1 return and simulated composition. Document round trips are automated. Hardware keys, actual IME candidate selection, older user files, native save dialogs and 100/125/150/200% monitor changes remain MANUAL PENDING. Repeat the preceding disposable-project walkthrough.

Set BASICS_MAP_BENCH and BASICS_MAP_CONTINUOUS to 1 for Release MindMapWindowRuntimeTests.exe. Keep each run separate. See heldBefore.csv, heldAfter.csv and continuous.py → continuous.csv. Star topology, one warm-up then 60 intervals per action and size. P95 in ms between successive DWM fences includes pumping and scheduling. Counts over budget are proxies only. The driver cannot measure physical input or displayed frame loss.

|Nodes|Pan|Drag|Wheel|Tools|
|---|---:|---:|---:|---:|
|10|13.43|14.33|7.55|9.22|
|100|14.51|27.91|15.04|8.88|
|500|27.97|27.95|21.21|7.73|
|1000|35.79|34.68|35.25|7.63|

At 1000 nodes the previous P95 was 41.29/36.54/35.07/7.61. Offscreen connector rejection helps pan and drag. Wheel has no established gain. Intervals over 33.33 ms fell from 57/44/59 to 26/5/49 for pan/drag/wheel. All three still exceeded 16.67 ms on 60/60 intervals. 60 Hz target missed. Peak working set 27,934,720 bytes, GDI 77, handles 203 at this size. See CPU deltas and extrema per action in continuous.csv. Short runs do not establish long-term stability.
