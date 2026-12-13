# Window class and title storage

The original writable data section contains a 128-byte span starting at VA `0x49373C`. The authenticated image has SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`. The complete platform and surface translation units use separate names for the window class and title. Both strings read `Ignition`.

| Offset | Size | Data | Original reference |
|---:|---:|---|---|
| 0 | 4 | Last frame tick | The dispatcher publishes each clock result at VA `0x412252`, `0x41227F` or `0x41229D`. |
| 4 | 56 | Window class name and trailing zeros | WinMain puts `0x493740` in WNDCLASSA at `0x41211F`. The surface opener passes the same address to CreateWindowExA. |
| 60 | 52 | Window title and trailing zeros | The surface opener pushes `0x493778` at `0x45B774`, immediately before pushing the class name. |
| 112 | 4 | Accumulated active time | The millisecond clock reads and writes `0x4937AC`. |
| 116 | 4 | Initialization guard | The dispatcher tests and sets `0x4937B0`. |
| 120 | 4 | Shutdown guard | The dispatcher reads and later sets `0x4937B4`. |
| 124 | 4 | Previous tick | The millisecond clock publishes the prior and current tick at `0x4937B8`. |

The two public array declarations retain unspecified bounds. Their definition widths describe the observed file storage up to the next named address. The initialized strings each occupy nine bytes including the terminator. The original image supplies the remaining zero bytes. No runtime string capacity was inferred.

All 31 original HIGHLOW references into this span land on the seven named addresses. Eighteen reference the frame tick, two the class, one the title and ten the four clock and guard words. The complete VC++ 4.2 platform object emits the full span in writable data. The surface object refers to the same two public string symbols.
