# BENCH-G05 • Native chart probe

Windows 11 build 26300, Core i5-12450HX (12 logical CPUs), Visual Studio 18 2026, Release, default 1180 × 720 Win32 window, normal visible startup. Fixture DATA-G04 SHA-256 1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F. Keep it local. Use an isolated build tree. In a VS developer PowerShell, from repository root:

```powershell
cmake -S . -B build_probe -DBASIC_S_NATIVE_PROBE=ON
cmake --build build_probe --config Release --target BasicSStandalone PhaseGCrossWorkspaceEvidence -j 3
$csv = "$HOME/Downloads/Basic_S_Test_100000.csv"
if ((Get-FileHash $csv).Hash -ne '1DD3FA4B622DFDFA1391F6D477CB68436C045DEEF0F7FD8E888296FBC7DF5B5F') { throw 'Fixture mismatch' }
& build_probe/Release/PhaseGCrossWorkspaceEvidence.exe $csv
$dir = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid()))
Copy-Item $csv -Destination $dir.FullName
$p = Start-Process build_probe/Release/BasicSNativeProbe.exe -WorkingDirectory $dir.FullName -WindowStyle Normal -PassThru
if (!$p.WaitForExit(90000)) { throw 'Inspect probe dialog' }
$p.ExitCode
Get-Content (Join-Path $dir.FullName probe.csv)
```

Keep the probe foreground and do not interact with it. It drives HWNDs on its own thread. Exit 0 required. Only the opt-in executable substitutes the file paths and runs the test driver after ShowWindow. The regular build uses BASIC_S_NATIVE_PROBE=OFF. No shell picker automation or simulated keyboard typing. Test uses control IDs and real Win32 messages. First segment builds the initial registry and mapping through application APIs for identical before/after input. Second segment exercises actual dialogs and a second import. The first dataset, first projected view and imported buffers stay alive, so peak memory is for this stress procedure.

Raw files are mixed records. Row one is commit plus population time, then a header and 24 synchronous parent RedrawWindow samples (RDW_NOCHILDREN). Trailing key/value records are interaction probes. Units ms unless marked otherwise. Calls = backend draw submissions, not unique marks. Forced invalidations at indices 0 and 12. Warm excludes these indices. Percentiles use sorted nearest rank ceil(p*n), no interpolation. Intervals are differences of start_ms including sampling overhead, not compositor presentation. No VSync/FPS claim. No direct cache-hit instrumentation. Probe exit checks and extra stages were added incrementally.

|Release series|first redraw|all P50 / P95|warm P50 / P95|start interval P50 / P95|peak bytes in loop|GDI last|
|---|---:|---:|---:|---:|---:|---:|
|native_before.csv|3695.79|3410.84 / 3695.79|3409.14 / 3556|3410.90 / 3695.87|289595392|234|
|native_lod.csv • envelope only|3631.65|3239.81 / 3574.69|3234.04 / 3383.24|3239.90 / 3574.70|289648640|234|
|native_final.csv • visible tick measurement + envelope|317.24|16.916 / 303.669|16.858 / 20.784|17.148 / 303.732|289443840|234|

native_ticks, native_after and native_verified preserve intermediate runs. native_repeat.csv paired with native_cpu.csv samples the same later workflow every ~150 ms. At the last sample, 13.938 CPU seconds over 15.294 wall seconds (~0.91 logical cores, ~7.6% normalized to 12). Peak working set 415903744 bytes including second import. No prior CPU trace. Not an idle or leak study. Cold assembly and synchronous revalidation remain visible. No independent timings for conversion vs aggregation vs coordinate mapping vs geometry, worker stop acknowledgement, DWM presentation or active animation jitter. No extrapolation to other charts or machines.

Final extended path: native_history.csv, exit 0. Includes WM_COMMAND for Save As → New → Open and GetTickCount64 for import cancellation return. The probe bypasses the OS path choosers only. Invalid-column test stages a private candidate and verifies rejection at CommitTransaction. Earlier exit 26 was an incorrect test expectation at PrepareTransaction. The final native probe does not measure worker shutdown. Crossfinal.txt covers the separate headless path. The 128-column fixture deliberately includes an unused non-finite value and a selected unsafe integer refusal. See PHASE_G_CROSS_WORKSPACE_AUDIT.md for remaining work.

## BENCH-G06 • Gate C.3–C.5, 2026-12-12

Same DATA-G04 checksum as G05, Windows 11 Home, Core i5-12450HX, 12 logical CPUs, MSVC x64 Release. No debugger. Reuse G05's opt-in build and isolated fixture directory. Set the following environment variable in the test process's parent before launching BasicSNativeProbe. The regular Release build has probe hooks compiled out. The probe is a separately named Release build of the application, not black-box automation of the shipping binary.

```powershell
$env:BASIC_S_RESPONSIVENESS='1'
$p = Start-Process build_probe/Release/BasicSNativeProbe.exe -WorkingDirectory $dir.FullName -WindowStyle Normal -PassThru
if (!$p.WaitForExit(90000) -or $p.ExitCode -ne 0) { throw 'Probe did not complete' }
Get-Content (Join-Path $dir.FullName ui.csv) -Tail 1
Remove-Item Env:BASIC_S_RESPONSIVENESS
```

Use an interactive desktop. Do not change focus, move the window or type during a run. The driver in responsiveness.inl uses the actual main WndProc, import dialog, manager, mapping, shell, grid, inspector and preview backend. It picks the file path programmatically, dispatches commands, BM_CLICK, LVM_SCROLL and window position messages. It uses a test message pump and a menu request with automatic dismissal. No physical mouse drag, displayed-menu assertion, DWM timestamp, hardware input or screenshot comparison. The edit and supersession cases are appended after matched phases, only in the later driver. The binding input is RecordID → Age. The chart type comparison uses the preview output sink. Inspector navigation resets the preview to the committed bar chart before style, resize and playback tests. Do not attribute those latencies to scatter playback.

Raw logs ui_before.csv and ui_final.csv preserve the endpoints. ui_first.csv and ui_after.csv are intermediate runs. ui_history_final.csv is a separate extended G05 integrity run, not part of the latency distribution. Read summarize_ui.ps1 with the two endpoint files to reproduce ui_summary.csv. Percentiles are nearest rank. One run per build, not a hardware guarantee.

- Each event starts with phase, kind, start ms and duration ms. Input = direct command to synchronous parent UpdateWindow return (grid also updated for scrolling). Queue = time from cross-thread PostMessage to main-window dispatch, sampled by a nominal 25 ms pulse. The pulse can arrive late. It is not an OS input timestamp. Nested stall events are inclusive main-window handlers >10 ms with message number. Never sum nested stalls.
- Paint = main WM_PAINT start/duration with backend submission count, zero in Data mode. Animation intervals are consecutive main paint starts during playback only. This includes the initial page transition. It does not measure actual display refresh. The timer count covers main-window WM_TIMER across all timer IDs. The sampling driver wakes during idle too.
- Summary fields after elapsed duration are process CPU ms, peak working set bytes so far, GDI handle count, main paints, timers, erase calls, explicit BasicSMain invalidations after the instrumentation include, layout count/ms, PopulateControls count/ms, consumed preview projections count/ms, assembly count/ms and projection hits. Rates = count × 1000 / duration. CPU = process CPU ms / (12 × wall ms). Per-phase peak is cumulative. Other HWNDs, independent GDI/D2D API counts, allocator counts, individual statistics scans, every snapshot and dialog/commit projections are not counted by these main preview counters. Worker time is reported on consumption. Cancelled work is not a cache hit.
- Controls pool contains scroll 10, navigation 10, style 8, resize 8 (first size may match), workspace switch 8 and menu 4. Only combine these matched phases. Report import, bind, forced chart invalidations, edit and playback separately. G06 extends the small G05 fixture. Do not mix the two test populations.


### Shipping binary smoke test

Separate from the instrumented driver, ReleaseSmoke.cs operates a newly launched, unmodified Release BasicS.exe via Windows messages. The script terminates its own disposable process after measurement. It does not exercise normal shutdown. Do not edit that instance. It opens the Windows file chooser, enters the supplied fixture path, checks the real grid count via LVM_GETITEMCOUNT, selects the existing dataset and X/Y in the real dialogs, checks dialog closure and then times ten round trips of BM_CLICK. See release_smoke.csv. It cannot read back projected values from the raster, measure input-to-photon or establish correct appearance. The smoke run overlapped a Debug build, unlike the paired probe runs.

```powershell
Add-Type -Path (Resolve-Path docs/research/benchmarks/phase_g/ReleaseSmoke.cs).Path
[ReleaseSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$HOME/Downloads/Basic_S_Test_100000.csv").Path)
```

Local PowerShell script-file execution was restricted. The summary calculations were run as inline PowerShell with the benchmark directory specified, without changing policy. The saved script contains the same calculations for systems that allow script execution.
