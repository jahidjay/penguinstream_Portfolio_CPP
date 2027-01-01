# PenguinGraphAligner

Free, open-source (MIT) Unreal Engine editor plugin that lays out Blueprint graphs so people can read them.

Unreal's built-in Align lines the selected nodes up on one axis. PenguinGraphAligner instead gives every
event and function chain its own band of space: no two chains overlap, wires come out straight, and
Event BeginPlay sits on top, then Event Tick, then the other events.

> Status: **0.2 (beta)**. Blueprint event graphs and function graphs are laid out. See [Docs/PLAN.md](Docs/PLAN.md).

## What it does
- Splits the graph into chains: each event, custom event or function entry plus everything its exec wires reach.
- Stacks the chains as bands from the top down: **Event BeginPlay**, **Event Tick**, other built-in events,
  custom events, then loose nodes. The order is a list in the settings.
- Inside a chain, exec depth sets the column; the first exec output stays on its parent's row and other branches
  fan out below. Pure nodes (getters, math) sit in columns just left of the pin they feed.
- Straightens wires by lining up the pins at both ends, using the real pin positions from the node widgets.
- Wraps each chain in a comment box titled with the event or function name, with **Show Bubble When Zoomed**
  and **Color Bubble** turned on so the title stays readable when zoomed out. Running it again reuses the boxes.
- One undo step per run (Ctrl+Z puts everything back).

## Engine support
| Engine | Status |
|--------|--------|
| UE 5.3 | Primary target: builds, tests pass |
| UE 5.8 | Builds, tests pass |
| UE 5.9 | Builds, tests pass |

## Install
- **Prebuilt (no compiler needed):** unzip `PenguinGraphAligner-<version>-UE<engine>-Win64.zip` for your engine
  into `YourProject/Plugins/`.
- **From source:** copy `Source/`, `PenguinGraphAligner.uplugin` and `Config/` into `YourProject/Plugins/PenguinGraphAligner/`
  and open the project; Unreal compiles it. Do not copy `Binaries/` or `Intermediate/` between engine versions.

## Use
- Blueprint editor toolbar: **Align Selection** and **Align Whole Graph**.
- Hotkeys: `Shift+Q` (selection) and `Ctrl+Shift+Q` (whole graph). Remap them in
  Editor Preferences > Keyboard Shortcuts > PenguinGraphAligner.
- Settings: Project Settings > Plugins > PenguinGraphAligner (spacing, comment boxes, wire straightening, event order).

## Support
PenguinGraphAligner is free with every feature, and there is no paid version. If it saves you time, you can support it
from Tools > Support PenguinGraphAligner ♥ in the editor. The button never pops up on its own.

## Editing the code
The code is meant to be read and changed, by hand or with an AI coding assistant.
- [AGENTS.md](AGENTS.md): file map, how a click flows through the code, the rules (UE 5.3 API floor,
  version checks, undo), and how to build and run the tests. AI assistants pick this file up automatically
  (`CLAUDE.md` points to it).
- The top of `Source/PenguinGraphAligner/Private/PenguinGraphLayout.cpp` explains the layout algorithm step by step.
- `Docs/PLAN.md` lists what is done and what is still open.

## License
MIT. See [LICENSE](LICENSE).
