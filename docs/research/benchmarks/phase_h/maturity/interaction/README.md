# hGridBoardTrace · Windows native interaction evidence

Release x64 build_pr120 on Windows 11, i5-12450HX, 12 logical processors, ~15.7 GiB usable RAM. Same synthetic ../board.csv, 100000 × 12. Desktop foreground load, power throttling and compositor scheduling are uncontrolled. No external transfers. All logs, paths and synthetic projects here are for local review only.

## Reproduction

Use a fresh Windows PowerShell process from repository root and unique run names. The drivers launch and close **only their own disposable test application**. No clipboard changes. Allow the visible test window to remain unobstructed. Example for a single run with the same desktop scale and English UI:

~~~powershell
$m=(Resolve-Path docs/research/benchmarks/phase_h/maturity).Path
$t=Join-Path $m interaction
$prefix=Join-Path $t ("repeat-"+[guid]::NewGuid().ToString("N"))
$env:BASICS_BOARD_TRACE="$prefix.csv"
$env:BOARD_N=12
Add-Type -TypeDefinition ([IO.File]::ReadAllText("$t/Steady.cs")) -ReferencedAssemblies System.Drawing
[DashboardSmoke]::Run((Resolve-Path build_pr120/Release/BasicS.exe).Path,(Resolve-Path "$m/board.csv").Path,$prefix,$false) > "$prefix.log"
~~~

Substitute Split.cs (30 rapid repetitions plus first), Tier.cs (BOARD_N=1,6,12,24), Actions.cs (125% DPI, 47 px grid pitch on test desktop), or Steady.cs (120 warmed visible selections plus four switch directions). BoardB.ps1 uses ../StudySmoke.cs with a fresh PROBE_RUN and ../B.csv. Do not reuse prefixes. Run DatasetTextCleanupTests.exe --tiers for synthetic reverse-ordered, sparse-ID COW checks. metrics.py summarizes machine logs, including incomplete probes for audit only. Never promote partial runs. Range1 used an invalid report-view row pitch. Range2 incorrectly expected Shift to forget the last Ctrl anchor. range3 and Actions use an explicit new anchor. No prior evidence was deleted.

## Timing and interpretation

Trace rows are QPC begin,end,phase,value. Frequency 10000000 on this machine. Root spans include children and must not be summed. projection measures lookup/submission. Its value when followed by completed is the worker-reported time. hit is a reused projection. surfaceHit copies one bounded completed surface and its ICIA axes, independent of selection. No statistics rerun is required by these pair cards. Regular registry lookup includes access to materialized analysis datasets. No separate statistic lookup timer or GPU presentation timestamp was inferred.

Driver sample dispatch ends after synchronous commands and a message probe. Fence adds UpdateWindow and DwmFlush. Steady additionally waits for the traced completed board raster and enclosing paint *after* each request before fencing. ready excludes loading placeholders and fails on timeout. These are application and compositor proxies, not a physical display timestamp. CPU columns are cumulative process time differences over each series including interleaved actions. Peak WS is cumulative. Percentiles use median and nearest rank. P99 shown only for N≥100 and still exploratory. Earliest run after setup is separate from warmed runs. The three newly visited pages are not 120 warmed selections.

- Baseline ../summary.csv boardFinal P50/P95 ms 9.61/411.85 (mixed selection), 13.56/16.80 (candidate paging), 211.21/231.88 (round trip). split.log reproduced 398.94, 397.11, 397.89 ms *inside LB_SETSEL* for indices 5/17/29. In raw.csv the selection handler starts about 411 ms after event 5 began. Not a regression caused by statistical analysis. These are programmatic list requests, not proof of equivalent physical click latency.
- DashboardPanel.inl prepositions off-screen requests, keeps the list and candidate selection intact on a pure page transaction. v4latency.log shows 0.82, 0.56, 0.56 ms for those calls. On that run mixed P95 was still **648.49 ms** due to first validation at 4/8. ValidateDashboardState calls ResolveDatasetChartView for each visible mapping. First-visit correctness checks still run synchronously. BasicSMain.cpp also previously rebuilt four geometries and drew four surfaces even when only the selection border changed. raw.csv measured 40 board raster passes, 160 card draws, 5601 ms inclusive in the former. The final cached path restores the axes, recomposes transient outlines and then blits. Formal export bypasses this cache. A hidden view stops polling and may finish one already admitted job. A changed version cannot reuse it.
- On the slower v4settled desktop the first three waits were 1616/2020/1651 ms. The four first-use projections currently run serially to stay within AREM. Cached P95 was 23.47 ms. Four switch fence P95s were 121.92/78.93/113.88/155.88 ms (11 warmed observations per direction). v4ranges showed 79.56 ms P95 per two-rectangle sequence. Do not discard slower runs or generalize a quiet run to all machines.
- v31, v36, v312, v324 (intermediate build) tested create/cancel, presentation/back, Undo/Redo, source lock, page list, remove and restore. Counts are saved specifications. Research mode shows at most four at once. B07 (intermediate build) recorded six synthetic model results, ICIA probe hit, saved one Cox estimate versus SE card and reopened it in design-B07-with-board.bspj. The light screenshot confirms the source and axes. Point visibility at this scale needs visual follow-up. No claim of complete survival plotting acceptance.

## Selection contract and manual acceptance

The owner-data grid binds a materialized dataset in current source order, not an independent sorted index. Rectangles are half-open, disjoint, scoped to that binding. Changing dataset, rebuilding the grid or publishing a new order clears them. A retained same-version view can retain selection. An operation captures an immutable source and checks document version, dataset identity and selected geometry before review. Registry replacement checks revision. Original stable row IDs and column metadata survive changed rows. No implicit sample, statistical input, chart or analysis change on selection. A separate virtual sorted/permuted row adapter is not implemented. It would require mapping through stable IDs before publication.

1. Import ../board.csv in Data. Drag Var0–Var1 over rows 1–3. Ctrl-drag the same two columns in rows 5–6. Check 10 cells. Repeat the latter to remove 4. Start a new anchor and Shift-click to extend. Check Shift+arrows, Ctrl+arrow limits, row ID drag, column header click, Shift header extension, Ctrl header toggle, Shift+Space row, Ctrl+Space column, Ctrl+A, Esc and Invert. Drag past the right and bottom edges, then release and confirm scrolling stops. The automatic driver uses mouse message flags, not physical keyboard input.
2. Preview clearing the disjoint selection. Reject once, then confirm. Row 4 must still contain 6 and 7. Inspect Undo/Redo and the version. Fill uses the upper-left finite seed of one homogeneous non-category rectangle. Text trim affects only finite text. Clear means set missing, not structural removal. Empty selection has no range action. Toolbar clean with no selection still addresses the whole dataset. Copy and selected export require one rectangle, reject fragmentation. Clipboard TSV excludes headers, range file export includes them. Whole-dataset Export and transform remain separate. A multi-cell paste requires an exact TSV match and treats empty fields and <missing> as missing, as indicated in preview. One-cell paste uses the legacy explicit start dialog. Formula-bearing datasets are conservatively excluded from direct range mutation. No cell-level type conversion or replace-all is implied.
3. Apply a sort/filter as a separate materialized transformation. Verify selection resets on rebinding and selects only the output rows. Read-only analysis and pipeline results cannot be replaced. Use a writable independent copy and check stable identities, original table, statistical provenance and stale state after Apply/Undo. Native permutation, isolated clipboard, active cancellation at scale and stale operation across an external edit remain manual. Follow ../README.md isolated clipboard protocol. No host clipboard test.
4. Range export test v4ranges requested another filename, but the dialog accepted the default ../dataset.csv. Checked 40 bytes including UTF-8 BOM and five data pairs (0,0), (2,2), (4,5), (6,7), (8,10). Later attempts v5–7 left the save dialog visible and did not prove chosen path handling. Use a new unique filename manually and verify the actual destination. Do not overwrite the local evidence.


## 2026-12-16 · Final build measurements and acceptance matrix

Read metrics.csv alongside the individual logs and QPC traces. Latencies in ms. The same build ran under varying load. These are observations on one device.

|Path and evidence|N|Dispatch P50 / P95|Fence P50 / P95|Fence P99|Assessment|
|---|---:|---:|---:|---:|---|
|steady warmed visible same-page selection|120|1.85 / 3.80|9.49 / 15.45|22.06|PASS for this cached target only. Completed paint P50/P95 5.53 / 9.65|
|steadyMix mixed pages and selections|30|6.66 / 575.47|13.84 / 584.02|—|FAIL vs baseline, first unseen mappings dominate|
|steadyMix candidate page|30|7.53 / 18.41|14.31 / 25.40|—|Slower than baseline|
|steadyMix Data and return|30|89.82 / 135.29|118.41 / 173.59|—|Improved in this sample only, v4latency P95 295.61|
|steady Dashboard → Data|31|18.75 / 26.07|47.78 / 57.08|—|CONDITIONAL|
|steady Data → Statistics|31|10.23 / 38.16|32.89 / 46.73|—|CONDITIONAL|
|steady Statistics → Data|31|12.04 / 21.64|40.85 / 48.44|—|CONDITIONAL|
|steady Data → Dashboard|31|40.90 / 52.45|62.35 / 76.17|—|CONDITIONAL|
|steadyGrid select all|100|1.70 / 15.68|32.42 / 47.40|57.78|FAIL 30 ms end target|
|steadyGrid deselect|100|1.69 / 2.99|28.94 / 45.31|52.49|FAIL|
|steadyGrid two drag selections|100|31.34 / 45.96|59.86 / 83.55|91.10|FAIL for sequence, not per mouse move|

The three slow list calls now took 0.636 / 0.401 / 1.999 ms in steadyMix. New page validation at indices 4 and 8 remains costly even before drawing. Revisits at 12/16/20/24/28 took about 14–21 ms. steady first page completion waits were about 1040 / 1097 / 1021 ms. First validation 295–373 ms, median worker 117.61 ms per projection, four-card raster 155.55 ms median including per-card geometry 10.13 and draw 21.26, cached surface copy 0.516 ms. These are nested or overlapping samples. Do not sum them as a timeline. Next isolate revision-checked validation from the UI thread before issuing the four serial projections. Keep stale requests ineligible for display.

steady peak WS 313028608 bytes, GDI 324 and handles 767 for cached selection, then GDI 410–412 and handles 767 across switches after Statistics initialization. Idle CPU 78.125 ms in 10 s (~0.78% of one logical processor). steadyGrid peak WS 220192768 bytes, GDI 300–302, handles 737–751. Short-run only. Driver overhead, OS scheduling and concurrent workers vary. No leak conclusion.

|Scope|Status and evidence|
|---|---|
|Range correctness|PASS for tested synthetic inputs. tiers.csv covers 1k, 10k and 100k × 12. Two rectangles at 100k used 32 bytes of payload excluding vector capacity and allocation overhead. Single run 4.1 µs selection, 123.041 ms candidate. Check untouched cells, missing, sparse reverse IDs, snapshot isolation, invalid range, cancellation and exact integers.|
|Native selection and transactions|CONDITIONAL. steadyGrid.log, -multi, -preview, -cleared, -edited and -scroll PNGs. 10 → 6 → 10 cells, clear rejected then applied, gap unchanged, fill and Undo/Redo, 24 cells for two rows, 100000 in column, inversion 1100000, whole 1200000. Edge drag beyond 1600 rows. Physical keyboard, horizontal edge, IME, mixed DPI, actual native sort/filter and stale/cancel races still require interactive checks.|
|Range policy|Rectangles are half-open and disjoint. Ctrl toggles overlap. Limit 1024 fragments. All means current materialized table including offscreen rows. Rebinding invalidates coordinates. Never apply a display index across versions. No implicit statistical filtering. Nonmaterialized permutation would require explicit mapping to stable IDs. Conditional selection, selected-only replace and type conversion, structural range removal, subset analysis and 500k/1M exploratory runs remain PLANNED.|
|Dashboard and workspace coverage|CONDITIONAL. Tier and B07 evidence above. MANUAL PENDING for final-build cold and changed data at each tier, drag, resize, reorder, legend/axis edits, timeline/playback, inspector, source changes, full direction matrix including Visualization, ICIA, Math Pad, Workflow and Mind Map, physical focus and flicker, repeated open/close and sustained load.|
|Regression|focused.log 8/8, finalBuildRelease.log and finalBuildDebug.log, finalTestRelease.log 105/105 (22.19 s), finalTestDebug.log 105/105 (53.17 s). Existing R evidence unchanged. These results do not close interaction gaps.|


### Additional Release smoke · extra.log / Extra.cs

This extends the matrix above. Substitute Extra.cs in the reproduction protocol with BOARD_N=12. 31 cycles checked Math Pad child visibility on entry/exit and 12 specifications on every return. First native cycle separate (Board → Visualization 328.20 ms). Subsequent 30 dispatch and fence pairs in metrics.csv, no P99. Fence P50/P95 ms for Dashboard → Visualization 42.56/55.92, Visualization → Data 55.13/65.97, Data → Math Pad 199.72/234.85 FAIL, Math Pad → Data 62.36/78.76, Data → Dashboard 84.91/113.52 FAIL under rapid mixed switching. GDI 324 → 385 → 324 on Pad entry/exit. ResearchPad.inl Back destroys the pane and Open creates controls anew. Profile creation vs dataset initialization before changing lifetime. Hiding the pane without expiring preview state would be unsafe.

Timeline expanded, played, paused (extra-pause.png shows 0.35/3.00 s), stopped and collapsed. One observation per command, fence ms 75.94 / 3.90 / 27.79 / 153.09 / 62.16. No frame rate conclusion. Twenty alternating native resizes (width 1180/1125) measured 240.43/264.05 ms P50/P95. These are scripted size changes, not continuous hand dragging. Timing includes UpdateWindow and DwmFlush, not every queued projection. MANUAL PENDING for animation frame continuity, physical drag, focus and other untested operations above. Extra.cs uses the current numeric command IDs, verify against ControlId before running on a future build.


## hPageLifecycle · continuation from hGridBoardTrace, 2026-12-16

Use the reproduction command above with the following drivers, new prefixes and no concurrent builds. Same 100000 × 12 CSV. Retain logs from slower runs. Neither desktop frequency nor background load is locked. The original warm numbers are not a randomized paired trial.

|Driver|Protocol and limitation|
|---|---|
|Split.cs|The prior rapid list-selection and candidate sequence, plus round trips. A switch can supersede a pending projection. Do not use these latency samples as completed-page timings.|
|Steady.cs|Original 12-card setup. Wait for completed ready + paint for every index. Check warm samples against surfaceHit. Idle window 10 s.|
|Cross.cs / CrossFinal.cs|Indices 0,4,8 once cold and 10 more cycles with full completion. Initial includes UpdateWindow + DwmFlush. Dispatch excludes these calls. Require pagePublish, ready, paint and final DwmFlush. Last observation changes one Data cell to Missing and requires Revision 2 and fresh completed projection on return. This one edited return is a different scope from a chart-list click.|
|Lifecycle.cs|Extra.cs sequence extended to 41 entries checking reused Math Pad HWND, formula length and selection offsets, active and hidden states, plus 30 different widths between native sizing messages and an exact final layout. The 20 earlier alternating sizes remain independently timed.|
|RangeEdit.cs|Actions.cs plus exact 2 → −99 replacement, absolute value conversion, two undos, horizontal position check and actual mouse-up coordinates. Mouse and modifier flags are sent to the owner's native controls. No host clipboard changes.|

The trace distinguishes snapshot, schedule, worker pageValidateProject (shared mapping validation and projection), pagePublish (including history and chrome), validatedHit (use prepared projection), pageCacheHit (prior page reused), geometry, draw, ready and enclosing paint. Worker and UI spans overlap. Timer admission waits and OS scheduling are part of end-to-end measurements. Instrumentation does not give a physical scanout timestamp. A cancelled rapid request may have no pagePublish at all.

The previous sequential cold route resolved the full mapping during validation, discarded the projection and submitted four more requests. ResearchPageJob now captures the existing immutable DatasetRegistry by COW and validates the canonical visibility-only change in AREM. One 320 MiB reservation, no speculative workers. Cancellation checks between cards, never publishes cancelled results. A single slow card may finish before cancellation. Restrict reuse to explicit original unfiltered pair pages of up to four charts and 100k rows per source, no group/category/additional series. Other modes retain normal validation. Owner, session revision, binding and mapping must agree. Two earlier projection sets can follow a verified page-only sequence when more than 1.5 GiB is available. Workspace exit releases the two prior sets. No prefetch. Other transactions invalidate the chain. A three-entry total raster cache (each limited to 4M pixels) uses exact sizes and a weak identity carried with the validated page. Extra sizes compete with recent pages. During live size changes a completed same-version preview can be scaled. On exit request exact geometry. Export bypasses this shortcut.

Math Pad deactivation cancels running previews, clears futures/results and timer, hides the pane under a separate inactive child ID and restores grid controls. Reuse requires same document revision, selected source, DPI, language, control height and background. Incompatible hidden controls are disposed. Formula and editing state are local to the retained pane, not project persistence. Verify IME composition, changed theme and real keyboard focus manually. Statistics and Data already use lazy retained workspaces. No Workflow or Mind Map lifecycle changes.

Grid invalidation now clips selected rectangles to visible subitems. One edge timer runs during drag. Release coordinates are applied even without a final move. Exact replace parses the entire nonmissing cell using the column's existing parser, requires homogeneous types and excludes temporal, category and ordinal columns. Absolute value accepts finite Float64 and Int64, aborts the entire candidate on INT64_MIN. No schema conversion. Missing and invalid values remain untouched. Overlap uses symmetric difference. Noncontiguous paste/copy remain rejected. Sorting/filtering are materialized views with selection reset on rebind. Never silently carry screen indices into a new snapshot.


### Development evidence and known variation

- coldPilot tested the background validation mechanism. Data and layout changes continued afterward. flowGrid timed out waiting for the Replace dialog. The Win32 command range still ended at ExportCells. Extending the dispatch boundary fixed it. Original failures remain on disk.
- flowCross before projection reuse across visits recorded full revisit P50/P95 950.78/1139.63. pageCross carried projections across validated commits (30 pageCacheHit events). Cold initial fences 9.19/7.08/2.88, full fences 440.19/430.57/412.58. Revisit P50/P95 162.02/384.36 because geometry was still rebuilt. Edited return 211.63 initial, 1585.84 complete. pageWarm under different load showed first visits 1036/1058/1044. This motivated the final weak raster identity change. Different load across runs precludes isolated causal speedup ratios.
- pageGrid, final grid code, original native 100k fixture. Two disjoint ranges received exact 2 to -99 and absolute value to 99, 1 → 2 → 3 → 2 → 1. Clear declined then committed, history, unchanged middle gap, Shift extent, inversion, header, xScroll 1092 and top 66 recorded. Inspect -replace, -replaced, -positive and -scroll images. 100 samples each, select all 9.94/16.76, deselect 8.67/15.99 and two rectangles 17.06/23.68 ms P50/P95. Peak WS 223051776. GDI 300–302 and handles 774–775.
- Lifecycle control code in lifeA: first Data → Pad 204.10, warm P95 48.11 (40), alternating size P95 103.46 (20), live sizing 83.69 (30), final exact 138.65. Slower pageLife: first entry 342.13, warm P95 77.71, two first raster rebuilds 563.56 and 590.85, overall resize P95 563.56, live sizing P95 173.72 and final exact 249.87. Mixed-direction switches varied across both runs. Keep this slower evidence. The area affected by resizing includes native control movement even with preview reuse.

### Final revision · hPageLifecycle

Release SHA256 730EB927183C87B4807AAE142EE746FE6D62F0DC74A7493D603DF594A6E8F60A. Input SHA256 C0B82F31F757C5DCA3C887CF3D972BD5192D817E1ADDF29CD2CA216688D37EFC. The lc series was run sequentially after Debug tests. lifecycleBuildRelease/Debug and lifecycleTestsRelease/Debug logs show both complete 105/105 suites. P95 omitted for fewer than 20 samples, P99 omitted below 100. “Initial” includes DwmFlush after UpdateWindow where specified. One-shot timings are observations, never tail estimates.

|lcCross sample (CrossFinal.cs)|Dispatch|Initial fence|Worker validation incl. projection|Page publish|4-card raster|Completed paint observed|Final fence|
|---|---:|---:|---:|---:|---:|---:|---:|
|Cold target 0|1.83|11.07|375.2|3.6|134.6|563.68|566.14|
|Cold target 4|1.95|10.09|302.9|1.7|181.0|506.71|510.29|
|Cold target 8|2.11|7.87|386.0|1.9|213.9|647.67|653.69|
|30 page returns P50|3.43|9.43|cache|see trace|cache|9.57|16.22|
|30 page returns P95|5.08|15.35|cache|see trace|cache|15.51|22.07|
|After Data edit, return from Data|130.87|155.96|four fresh completions|different scope|155.9|926.34|932.92|

The first three snapshots took about 0.1 ms each. Workers started within 2.1 ms of request. Validation and projection are a single shared resolver, not two independent durations. Across the run, 32 card geometries P50/P95 11.61/18.56 and draws 20.82/31.56 ms. All 30 revisits had surfaceHit, max fence 22.37 ms. Cold latency improved versus the three historical steady waits, but n=3 and the slower runs above preclude a universal claim. The edited path used the existing general preview scheduler, not the page-only visibility transaction. New projections completed around 304/473/630/755 ms after the switch. FAIL for the initial 100 ms switch goal. Optimize admission and duplication on an actual edit next. After this, 25 rapid alternating selections ended with target 1 and a single additional page publication. Confirmed in lcCross-burst.png. Peak WS 516050944 bytes (about 492 MiB), GDI 324, handles 732–733 over the cross samples. Compare peak only under similar operation sequences. No long soak claim.

Case B synthetic Save/Open replay B08 had a minimized last frame. Reopen.cs reopens the saved fixture in a separate test process. See caseRestore-opened.png and design-B08.txt. The former R survival comparison is retained, no new R run. The visible card title and axes are present. Small markers, numeric label length and clipping still require manual UX review.


lcWarm repeated the original Steady.cs protocol. First visits 459.24/432.70/419.80 ms, compared with 1040/1097/1021 ms previously. Same-page selection n=120 reached completed application paint P50/P95 3.92/4.83 and fence 9.58/10.01 ms, P99 10.10 exploratory, max 10.22. Idle CPU 31.25 ms over 10 s (0.31% of one logical processor). Peak WS 524185600 bytes vs 313028608 previously, roughly +201 MiB. This is process peak across runs rather than isolated cache allocation. GDI/handles 324/773 during selection and 410–412/773 during switching. Additional lifecycle stress remains pending.

lcMix uses exactly the earlier rapid schedule. Initial fence P95 23.27 vs 584.02 for list requests and 17.27 vs 25.40 for candidate pages (still above 16.80 older observation), 168.52 vs 173.59 for Data round trips. Offscreen calls 5/17/29 were 0.42/0.57/0.58 ms. Three worker runs but **zero** offscreen page publications in this rapid trace. Subsequent clicks superseded those requests. Only lcCross and lcWarm establish completed-page timing. A user who stops at an uncached page still waits for its worker and raster.

Reproduction note: CrossFinal.cs adds the alternating burst to Cross.cs. Reopen.cs reads the B08 project in the same directory as its output prefix. Use a fresh disposable test process for each driver. Unlike a desktop key macro, these tests never transfer focus to an existing document or use the clipboard. A failed scripted launch of BoardB.ps1 is retained in B08-output.log. The successful B08 run used its reviewed code in a PowerShell session, no machine policy change.


### Final directional measurements and grid matrix

Milliseconds, after the initial iteration for repeated command tests. Resize includes both first exact sizes. Dash means too few observations. See metrics.csv for separate dispatch and render spans.

|Protocol|Operation|N|P50|P95|P99 exploratory|Max|
|---|---|---:|---:|---:|---:|---:|
|lcGrid|All cells|100|35.95|57.21|67.54|71.62|
|lcGrid|Clear selection|100|16.66|43.85|45.03|47.25|
|lcGrid|Two rectangles|100|16.75|23.46|23.93|30.17|
|lcLife|Dashboard → Visualization|40|72.00|104.12|—|111.07|
|lcLife|Data → Dashboard (mixed)|40|131.83|191.60|—|196.67|
|lcLife|Data → Math Pad|40|53.19|75.23|—|76.75|
|lcLife|Math Pad → Data|40|70.67|88.65|—|101.14|
|lcLife|Visualization → Data|40|98.48|124.20|—|138.26|
|lcLife|Alternating sizes|20|148.66|341.12|—|419.92|
|lcLife|Live sizing preview|30|135.14|200.85|—|200.92|
|lcMix|Mixed list commands|30|9.14|23.27|—|36.08|
|lcMix|Candidate paging|30|15.94|17.27|—|21.52|
|lcMix|Data round trip|30|112.87|168.52|—|175.93|
|lcWarm|Same-page selection|120|9.58|10.01|10.10|10.22|
|lcWarm|Dashboard → Data|31|50.84|106.76|—|113.24|
|lcWarm|Data → Statistics|31|36.02|71.74|—|78.53|
|lcWarm|Statistics → Data|31|42.21|106.36|—|106.97|
|lcWarm|Data → Dashboard|31|71.19|104.98|—|140.13|

### hPageLifecycle · grid control run

Same 100,000 × 12 fixture, fresh window at origin, 100 repetitions each (lcOrigin.log, lcOrigin.csv, lcOrigin-origin.png, metrics.csv). Select-all dispatch P50/P95 0.75/1.89 ms, fence 9.89/16.65 ms. Clear dispatch 0.78/1.09 ms, fence 8.82/16.08 ms. At the scrolled offset lcGrid recorded fence P95 57.21 and 43.85 ms. Overall target <30 ms remains **FAIL**. The comparison does not isolate the offset from run order and load. Next alternate both offsets in the same process with identical visible columns, split owner-data custom draw, native ListView invalidation and compositor waits. Preserve selection identity, accessible focus and final pointer position. Two rectangles passed at 23.46 ms. Clipboard isolation, physical-key/IME, filtered/sorted native bulk edits and sustained testing remain MANUAL PENDING. The subsequent Mind Map revision reuses these Dashboard, Math Pad and grid measurements without counting them as fresh runs.


## hMapFlow · 2026-12-16

Same local Release desktop, board.csv (100,000 × 12), 12 cards, four visible. Reuse the existing driver invocation with CrossFinal.cs → flowReturn, Lifecycle.cs → flowLife, RangeEdit.cs → railGrid. Run flow_metrics.py for nearest-rank P50/P95/max from logs. Each .csv trace belongs to the same stem. Compare historical lcCross and lcLife cautiously. System load was not controlled. The desktop fence does not prove scanout. Only CrossFinal waits for current visible-chart trace completion. No P99 inference.

|Scenario|Earlier ms|Latest ms|Evidence and limits|
|---|---|---|---|
|Cold initial → complete|7.87–11.07 → 510–654|7.33 → 444.81, 3.49 → 441.87, 6.42 → 450.32|Three pages only|
|Warm complete P95|22.07|22.06|30 revisits|
|Edited source initial → complete|155.96 → 932.92|152.10 → 554.75|Single index 33, initial 100 ms target FAIL|
|Resize P95|341.12|60.59|20 size changes, max 188.59|
|Interactive resize P95 / final|200.85 / 388.30|75.98 / 172.89|30 changes then one settle|
|Board → Visualization / Data → Board P95|104.12 / 191.60|64.99 / 88.64|40 warm each, max 103.66 / 174.46|
|Visualization → Data / Data → Pad / Pad → Data P95|Data → Pad 75.23|52.67 / 43.30 / 60.96|40 warm per direction, 40 reuses|

Repeated rasterization despite projection hits was visible in refineLife. Across lifecycle runs boardRaster fell from 104 to 17 and surfaceHit rose from 27 to 141. Reuse is restricted to committed content. A revision change uses a read-only refresh. See flowReturn-revision.png and flowReturn-settled.png. refineCross used an obsolete expectation of new projection rather than validated reuse. Retained for audit. Idle CPU delta 0 ms over 1.4 s, flowReturn peak WS 602,386,432 bytes, last GDI 324, handles 769. No soak claim.

RangeEdit ran twice because flowGrid failed saving a GDI+ screenshot. railGrid completed. Two rectangles P95 43.56 ms (100 pairs). The 8 alternating blocks drop one warm-up each and retain 100 per offset class and command. Origin all/clear 15.90/9.97 ms, scrolled at rows 1649/1686 and x=1050 16.66/10.01 ms. Historical 57.21/43.85 was not reproduced under this paired protocol. Do not infer a rendering speedup from different workloads. See railGrid.log, railGrid-multi.png, railGrid-replaced.png and railGrid-scroll.png for selection, replace, absolute value, clear, cancellation, history, toggle, extension and scroll. Horizontal offset reached its limit and vertical top reached 1650. This does not verify every selected ID during simultaneous scrolling. refineBulk.log covers materialized remapping, COW, exact integer preservation, budget, cancellation and stale publication. Separate view-only sorting/filtering and native clipboard remain pending. Use disposable fixtures only, record row IDs before sort, hide alternating IDs, overlap two rectangles, replace once, inspect all hidden and unselected IDs, then undo/redo. Never use a shared clipboard for this test.

