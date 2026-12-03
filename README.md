# hexlens-cpp

A hex viewer, byte-region annotator, C-struct overlay decoder, pattern searcher,
and binary differ for reverse engineering and file-format analysis. Includes
both a CLI (`hexlens`) and a Dear ImGui desktop frontend (`hexlens-gui`).

## Features
- `dump` — hex + ASCII view of any byte range (supports decimal and `0x` hex offsets)
- `annotate` / `annotations` — tag byte regions with properly JSON-escaped labels in `.annotations.jsonl`
- `overlay` — decode C-like struct layouts (`--spec` or presets: `elf64_ehdr`, `pe_dos_hdr`, `ipv4_hdr`, `pcap_hdr`) in little- or big-endian
- `search` — find hex byte patterns or ASCII substrings across a binary
- `diff` — byte-level comparison between two files
- **Dear ImGui GUI (`hexlens-gui`)**: virtualized hex grid, click-to-annotate, live struct overlay panel, and side-by-side diff view

## Build
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Build with Dear ImGui GUI
Requires `libglfw3-dev` and OpenGL (`libgl-dev`).
```bash
cmake -S . -B build -DBUILD_GUI=ON
cmake --build build
./build/hexlens-gui fileA.bin fileB.bin
```

## Usage
```bash
hexlens dump <file> [--start 0x0] [--length 256]
hexlens annotate <file> --start 0x0 --length 4 --label "ELF magic"
hexlens annotations <file>
hexlens overlay <file> --start 0x0 --preset elf64_ehdr
hexlens search <file> --hex "7f 45 4c 46"
hexlens diff <fileA> <fileB>
```

## License
MIT — see [LICENSE](LICENSE).
