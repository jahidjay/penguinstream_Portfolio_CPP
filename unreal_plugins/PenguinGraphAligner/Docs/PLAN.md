# PenguinGraphAligner: a Blueprint graph layout plugin

## Goal
- A better take on UE's built-in Align (Top/Bottom/Left/Right/Straighten), which just lines the selected nodes up on one axis.
- Each event or function chain gets its own band of space ("spaghetti, but readable"): no two chains overlap, there are gaps between them, and pins stay close enough to connect and disconnect easily.
- Wires come out straight, like electric wiring, so you can see where each wire plugs in.
- One free version with every feature, published on GitHub.

## Where it lives
- A project plugin (`YourProject/Plugins/PenguinGraphAligner/`) with a single `Editor` module (C++).
- Engine priority: **UE 5.3 first (primary), then 5.8, then 5.9.** Code is written against the 5.3 API; 5.8 and 5.9 must also build.
- One codebase for all three engines: use only graph and Slate APIs that exist in 5.3, and put any 5.4+ differences behind `ENGINE_MINOR_VERSION` checks.
- Source home: `unreal_plugins/PenguinGraphAligner/` in the penguinstream_Portfolio_CPP repo. It has no dependency on any game project.
- Build gate: `RunUAT BuildPlugin` against each installed engine, giving one packaged zip per engine version (5.3, 5.8, 5.9).
- Verified on: UE 5.3, 5.8 and 5.9 (Win64).

## How it works
1. Collect the nodes: the selection, or every node in the graph.
2. Split them into islands. Each island is one chain that starts at an event, a function entry or a custom event and follows its exec wires.
3. Pure nodes (getters, math, variable reads) join the island of the exec node they feed, placed just left of the pin they plug into.
4. Within an island, use a layered layout (Sugiyama style): the exec depth sets the column, rows are ordered to cut down wire crossings, and branches fan out downward.
5. Use each node's real size from its Slate widget, with a fallback estimate when the widget isn't on screen.
6. Stack the islands vertically as bands with a set gap between them, all starting from the same left edge.
7. Order the bands from the top down:
   - Event BeginPlay is always first.
   - Event Tick comes next.
   - Then the other built-in events (overlap, hit, input, damage, EndPlay).
   - Then custom events and functions, in graph order.
   The priority list lives in the settings, so each project can reorder it.
8. Straighten wires: nudge single-link nodes so the pins on both ends sit on the same Y.
9. Wrap each island in a comment box titled with its event name, for example "Event BeginPlay" or "Event Tick". This is on by default and can be turned off. A comment box that is already there keeps its text and just grows to fit.
10. Apply everything in one undo transaction (`FScopedTransaction` plus `Modify()` on each node).

## Editor UI
- Toolbar and right-click menu items: "Align Selection" and "Align Whole Graph".
- Default hotkeys, both remappable: Shift+Q for the selection, Ctrl+Shift+Q for the whole graph.
- Project settings page for spacing: node gap, band gap, whether to add comment boxes, and whether to straighten wires.

## One version, free for everyone
- A public GitHub repo under the MIT license (a `LICENSE` file at the plugin root).
- Donation button:
  - In the editor, a "Support PenguinGraphAligner ♥" menu entry and a button on the settings page, both opening the donation page with `FPlatformProcess::LaunchURL`. It never nags and never pops up on its own.
  - On GitHub, `.github/FUNDING.yml` so the repo shows a Sponsor button, plus a donate badge in the README.
  - The donation URL lives in the plugin settings, not in the code.
- A single release on GitHub with every feature and no paid tier: island separation, layered layout, wire straightening, undo, comment boxes, per-graph presets, Material/Niagara/AnimBP graph support, and reroute-node insertion to keep long wires tidy.

## Milestones
1. [x] Plugin folder, toolbar buttons, hotkeys, settings page, donation button.
2. [x] Chain detection plus vertical bands (BeginPlay, Tick, other events, custom events, loose nodes).
3. [x] Columns by exec depth inside a chain, branches fan out below, pure nodes left of their pin.
4. [x] Wire straightening (real pin offsets from the widgets, estimates as fallback) and the settings page.
5. [x] Comment boxes titled with the event/function name, bubble when zoomed + coloured bubble, reused on re-run.
   Automation tests: `PenguinGraphAligner.Layout.*` (2 tests, pass on UE 5.3, 5.8 and 5.9).
6. [x] UE 5.3, 5.8 and 5.9: standalone BuildPlugin passes and both automation tests pass on each. Prebuilt zips per engine.
7. [ ] README screenshots, create the public GitHub repo, publish the release zips.

## Not done yet
- Right-click menu entries (toolbar and hotkeys only for now).
- Per-graph presets, Material/Niagara graph support (the layout code is graph-agnostic; only the editor hooks are missing).
- Reroute-node insertion for long wires.
- Moving non-selected nodes out of the way when aligning a selection (Align Selection can overlap nodes outside it).

## Open questions
- Which donation platform should the button link to (GitHub Sponsors, Ko-fi, PayPal or Buy Me a Coffee), and what is the account link?
- Should a layout run be allowed to move nodes outside the selection to clear overlaps?
