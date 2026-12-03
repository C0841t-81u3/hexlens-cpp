# hexlens-cpp

A hex viewer, byte-region annotator, and binary differ for reverse engineering
and file-format work. The CLI is fully functional today; a Dear ImGui GUI
frontend is the next milestone.

## Features (CLI, working now)
- `dump` — hex + ASCII view of any byte range in a file
- `annotate` / `annotations` — tag byte regions with labels, stored in a
  sidecar `.annotations.jsonl` file next to the binary
- `diff` — byte-level comparison between two files, offset-by-offset

## Build
```bash
cmake -S . -B build
cmake --build build
./build/hexlens dump somefile.bin
```

### GUI build (in progress)
```bash
cmake -S . -B build -DBUILD_GUI=ON
```
This fetches [Dear ImGui](https://github.com/ocornut/imgui) via CMake
`FetchContent` so the GUI target has a base to build from. The GUI window
itself (hex grid, click-to-annotate, side-by-side diff view) is not
implemented yet — see the `TODO` in `CMakeLists.txt`.

## Usage
```bash
hexlens dump <file> [--start N] [--length N]
hexlens annotate <file> --start N --length N --label "text"
hexlens annotations <file>
hexlens diff <fileA> <fileB>
```

## Roadmap
- [ ] Dear ImGui hex-grid view with click-to-select annotation
- [ ] Struct overlay definitions (apply a C struct layout to a byte region)
- [ ] Side-by-side diff view with synced scrolling

## License
MIT (suggested — add a LICENSE file before publishing).
# hexlens-cpp
# hexlens-cpp
# hexlens-cpp
