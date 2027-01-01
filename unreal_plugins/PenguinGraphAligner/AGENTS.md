# Working on PenguinGraphAligner

A guide for people and AI coding assistants who want to change this plugin. Read this first;
it is short on purpose.

## What the plugin is
An Unreal Engine **editor-only** C++ plugin. One module, `PenguinGraphAligner`, that lays out
Blueprint graphs: one band per event/function chain, no overlaps, straight wires, a comment box per chain.
Nothing here runs in a packaged game.

## File map
| File | What it does | Touch it when |
|------|--------------|---------------|
| `PenguinGraphAligner.uplugin` | Plugin descriptor (name, version, module list) | Bumping the version |
| `Source/PenguinGraphAligner/PenguinGraphAligner.Build.cs` | Module dependencies | You include a header from a new engine module |
| `Private/PenguinGraphLayout.h/.cpp` | **The layout algorithm.** Pure graph math, no UI. The top of the `.cpp` explains every step | Changing how graphs are arranged |
| `Private/PenguinGraphAlignerActions.h/.cpp` | Glue between the editor and the layout: collects nodes, reads real node sizes and pin positions from the Slate widgets, opens the undo transaction, shows the notification | Changing what happens when the user clicks Align |
| `Private/PenguinGraphAlignerModule.cpp`, `Public/PenguinGraphAlignerModule.h` | Startup: toolbar buttons, Tools menu entries, hotkey binding | Adding a button, menu entry or editor type |
| `Private/PenguinGraphAlignerCommands.h/.cpp` | Hotkey definitions (Shift+Q, Ctrl+Shift+Q) | Adding or changing a shortcut |
| `Public/PenguinGraphAlignerSettings.h`, `Private/PenguinGraphAlignerSettings.cpp` | Project Settings page. **Every tunable number lives here**, never hard-coded in the layout | Adding an option |
| `Private/Tests/PenguinGraphLayoutTests.cpp` | Automation tests: build a real Blueprint graph in memory, run the layout, check the result | Any change to the layout |
| `Docs/PLAN.md` | Goals, decisions, milestones, what is not done yet | Finishing or adding a milestone |

How a click flows: toolbar button or hotkey → `PenguinGraphAligner::AlignGraph` (Actions) →
`PenguinGraphAligner::RunLayout` (Layout) → node positions written inside one `FScopedTransaction`.

## Rules
1. **Engine support: UE 5.3 is the floor**, and 5.8 and 5.9 must also build. Only use APIs that exist in 5.3.
   When a newer engine renamed or deprecated something, wrap it with `UE_VERSION_OLDER_THAN`
   from `Misc/EngineVersionComparison.h`. Existing examples:
   - `PGA_NO_SHRINK` in `PenguinGraphLayout.cpp` (`Pop(false)` vs `Pop(EAllowShrinking::No)`)
   - `PostEngineInitDelegate()` in `PenguinGraphAlignerModule.cpp` (`OnPostEngineInit` vs `GetOnPostEngineInit()`)
   - `FindSection` + `AddSection` instead of `FindOrAddSection(Name, Label)`, which 5.3 does not have
2. **Do not load the Blueprint editor module (`Kismet`) in `StartupModule` directly.** It asserts if `GEditor`
   does not exist yet. `BindBlueprintEditor()` waits for post-engine-init.
3. **Keep the layout free of Slate.** Sizes and pin offsets reach it through the `GetNodeSize` and
   `GetPinOffsetY` callbacks in `FLayoutInput`, so the tests can run without any UI.
4. **Every change that moves nodes happens inside the caller's transaction**, with `Modify()` on each node
   before it changes. That is what makes Ctrl+Z work.
5. **New settings:** add a `UPROPERTY(config, EditAnywhere)` to `UPenguinGraphAlignerSettings`, copy it into
   `FLayoutParams` in `AlignGraph`, and read it from `P` in the layout.
6. **Any layout change needs a test** in `PenguinGraphLayoutTests.cpp`. Name it
   `test_<system>_<scenario>_<expected_result>` and use Arrange / Act / Assert sections.
7. Style: Unreal coding standard (tabs, `F`/`U`/`T` prefixes, `b` for bools, braces on their own line).
   Comments explain *why*; the code should say *what*.

## Build and test
Use any engine you have, and 5.3 before you ship anything. `<UE>` is the engine folder, such as
`C:\Program Files\Epic Games\UE_5.3`.

```powershell
# Compile the plugin on its own (the same check a release gets)
& "<UE>\Engine\Build\BatchFiles\RunUAT.bat" BuildPlugin -Plugin="<path>\PenguinGraphAligner.uplugin" -Package="<out folder>" -TargetPlatforms=Win64 -Rocket

# Run the tests headless in a project that has the plugin in its Plugins folder
& "<UE>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<project>.uproject" -ExecCmds="Automation RunTests PenguinGraphAligner; Quit" -unattended -nullrhi -nosplash -nosound
```
Success looks like `BUILD SUCCESSFUL`, then `Test Completed. Result={Success}` for each test and
`TEST COMPLETE. EXIT CODE: 0`. You can also run them from the editor in Tools > Session Frontend >
Automation, filtering on `PenguinGraphAligner`.

## Not done yet (good first tasks)
Listed in `Docs/PLAN.md`: right-click menu entries, per-graph presets, Material and Niagara graph support
(the layout already handles graphs with no exec pins; only the editor hooks are missing), reroute-node
insertion for long wires, and clearing space around a selection.
