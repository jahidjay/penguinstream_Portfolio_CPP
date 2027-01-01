# Unreal Engine plugins

Editor and gameplay plugins for Unreal Engine 5, written in C++. Each folder is a complete plugin:
copy it into `YourProject/Plugins/` and open the project.

These plugins are built with Unreal Build Tool, not with this repo's CMake build, so they do not affect it.

| Plugin | What it does | Engines |
|--------|--------------|---------|
| [PenguinGraphAligner](PenguinGraphAligner/) | Lays out Blueprint graphs so they read well: one band per event/function chain, no overlaps, straight wires, a comment box named after each event with its bubble shown when zoomed out | UE 5.3, 5.8, 5.9 |

Each plugin has an `AGENTS.md` (file map, rules, build and test commands) so people and AI coding assistants
can find their way around before changing anything.
