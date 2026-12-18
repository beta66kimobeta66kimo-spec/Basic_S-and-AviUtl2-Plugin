# Mind Map · hMapRail · 2026-12-16

[User-approved reference](MIND_MAP_FLOATING_REFERENCE.png) · [Native evidence and tests](../research/benchmarks/phase_h/maturity/mindmap/README.md)

The model remains the research map inside the existing project. Workflow owns executable steps. No new file schema, data bindings, AI service or external icons. The top bar retains history, search and Properties. The existing project window owns file operations. Open Properties for the right Inspector. The bottom strip retains page navigation. The lower right group controls zoom out, reset to 100%, zoom in and fit. The last two tools on the expanded rail are keyboard shortcuts and More. More contains Dock left/right, Collapse/Expand and every hidden command. Collapsed mode leaves More accessible. The position is session UI state.

The rail uses 36 or 40 DIP buttons with approximately 22 or 24 DIP custom line glyphs according to the current workspace metrics. Groups are Select/Pan, root/child/link, rename/image, group/align left/layout and find/help. Tools move into More as vertical space decreases. Native buttons expose accessible names and use semantic hover, pressed, selected, disabled and focus states. Capture stays with the canvas during drags. Page and Inspector transitions retain workspace motion preferences. Hover invalidates only a button. Home fits with a margin for the rail at the supported zoom limits. If the minimum zoom prevents fitting an exceptionally large map, pan to reach remaining nodes.

## Canvas bindings

| Keys | Action |
|---|---|
| V / H | Select / pan |
| Space + drag / middle drag | Pan without changing the persistent tool |
| Tab / Insert | Child of the selected node |
| Enter | Sibling, or another root |
| F2 | Rename |
| Ctrl+Space | Collapse or expand branch, subject to OS input-method bindings |
| L | Link from selected node to clicked node. Without a selection click source first. Esc cancels. |
| Delete | Confirm deletion of selected subtrees or selected reference links. Hierarchy edges belong to the tree. |
| Ctrl+A | Select visible nodes on the active page |
| Ctrl+C / Ctrl+V / Ctrl+D | Internal node copy, paste and duplicate. No Windows clipboard writes. |
| Ctrl+G / Ctrl+Shift+G | Group multiple nodes / ungroup a container |
| Ctrl+Z / Ctrl+Y | Document Undo / Redo |
| Ctrl+F | Search visible titles on the active page. Enter cycles matches, Esc returns to canvas. |
| Arrows | Navigate nodes |
| Home | Fit |
| Ctrl+wheel / wheel | Pointer zoom on canvas. Page strip and Inspector retain their own scroll behavior. |
| Esc | Cancel gesture, exit active tool or clear selection. Close shortcut overview. |
| F1 | Contextual shortcut overview, also available from the keyboard icon |
| Shift+Tab | From canvas, move to controls. Tab follows native focus navigation inside controls. Esc on a toolbar button returns to canvas. |

Use the canvas shortcuts only with canvas focus. Text, search and Inspector editors retain local input. The keyboard dialog is closed initially. Key labels, tooltips and keyboard lookup use the same local bindings. Legacy Space collapse was ambiguous and is now exclusively Ctrl+Space. The UI is bilingual. Existing node names, colors and project styles are preserved across language and theme changes.

## Visual review

[Before](../research/benchmarks/phase_h/maturity/mindmap/before-light.png) · [Light](../research/benchmarks/phase_h/maturity/mindmap/release-light.png) · [Dark](../research/benchmarks/phase_h/maturity/mindmap/release-dark.png) · [Right](../research/benchmarks/phase_h/maturity/mindmap/release-right.png) · [Folded](../research/benchmarks/phase_h/maturity/mindmap/release-compact.png) · [Small](../research/benchmarks/phase_h/maturity/mindmap/release-small.png) · [Chinese](../research/benchmarks/phase_h/maturity/mindmap/release-zh.png) · [Overview](../research/benchmarks/phase_h/maturity/mindmap/release-zh-keys.png)

The reference supplies layout and interaction direction. Existing colors on new sample nodes produce brown nodes in both themes. The active project still uses its existing map window, Inspector sections and bottom page tabs. No simulated trial data, permanent overlay, Minimap, resource attachment tabs or note editor were added. The current node model exposes text, table, image, container and reference edges. Image import, link editing via the connector properties, branch and table actions, grouping and context menus remain available. Native dialogs, bilingual label lengths, real IME and per-monitor scaling need hands-on review.

## hMapFlow · 2026-12-16

Retain the approved rail and selection Inspector. The child command adds a plus to the hierarchy symbol. The keyboard glyph separates rows and the reset control distinguishes 100% from Fit. A focus outline remains visible over selection. Check Enter on a focused tool, F1 from canvas and keyboard button, Esc back to the initiating control, then cancel a button press outside its bounds. Text focus and IME composition take priority. Keep help closed at startup.

[Native evidence and checks](../research/benchmarks/phase_h/maturity/mindmap/README.md). Existing node styles can support branch accents after contrast checks. A minimap could reuse current geometry. Notes and research tabs require durable references and lifecycle checks. All three remain deferred.
