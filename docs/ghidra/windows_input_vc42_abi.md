# Input DirectInput 3 ABI for the pinned compiler

Scope: input owns RVAs 0x55AC0, 0x55C60, 0x55E20 and 0x55EF0,
implemented in the complete production input.c translation unit. The local
Ghidra launcher authenticated IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782
before instruction and caller inspection. Existing lifecycle, timed-input and
polling documents retain additional data and call evidence.

The pinned VC4.2 distribution lacks dinput.h. input_directinput.h declares the
consumed ABI prefixes instead of depending on a modern SDK/compiler. Unused
vtable slots are opaque, and no unobserved methods are implemented. This does
not provide a new DirectInput implementation or any successful substitute.
Calls still reach the actual external DirectInputCreateA and device methods.

## Authenticated call offsets

| Operation | Instruction VA | Vtable byte offset |
| --- | --- | --- |
| CreateDevice | 0x455B3F / 0x455CDF | 0x0C |
| SetDataFormat | 0x455B5A / 0x455CFA | 0x2C |
| SetCooperativeLevel | 0x455B79 / 0x455D19 | 0x34 |
| SetProperty | 0x455B97 / 0x455D37 | 0x18 |
| Acquire | 0x455BAD / 0x455D4D / 0x455F83 | 0x1C |
| Unacquire | 0x455E31 | 0x20 |
| Release keyboard / input | 0x455E4F / 0x455E6D | 0x08 |
| GetDeviceData | 0x455F67 | 0x28 |

The indirect-call sequences push self, use four-byte stack words and rely on
callee cleanup. Each declared method uses WINAPI (__stdcall in the pinned
SDK) and a 32-bit HRESULT or ULONG result. Setup and polling retain their
original signedness tests. DirectInputCreateA is the direct-call import
veneer VA 0x478778, called at 0x455B1A and 0x455CBA with instance, version
0x300, output pointer and null aggregation argument.

The original property stack record starts at ESP+4: size20, header size16,
object0, addressing mode0 and data32. SetProperty pushes numeric identifier1
at 0x455B92 / 0x455D32. DIPROP_BUFFERSIZE therefore passes a pointer-valued
identifier1 without dereferencing it. Format VA 0x478760 contains DWORDs
24/16/2/256/256 and object-table pointer VA 0x477760. Each 16-byte object
contains GUID pointer, byte offset, type and flags; the existing C table
retains these fields. Polling pushes record size16 at 0x455F64 and consumes
32 records with offset/data/timestamp/sequence DWORD layout. Existing
windows_input_lifecycle.md and windows_input_polling.md document these
original structures and the actual data graph.

Layout assertions cover sizes and every consumed method offset, supplementing
the existing production record and GetDeviceData assertions. The new pack(4)
scope is restored before leaving the header. The original control flow,
callbacks, globals, GUIDs, data table and failure behavior are unchanged.

## Callers and limitations

Ghidra xrefs identify Init callers at 0x412513 (App_Init), 0x412420 (undefined
parent label) and 0x455EDB (reinitializer). Timed Init is called at 0x455ECD.
Shutdown callers are 0x4123F5, 0x412555 and 0x455EA0. Polling callers include
Game_StateDispatcher at 0x417417, Menu_Init at 0x402BCF, Menu_Tick at 0x402DC4,
the menu loop at 0x403CA6/AB/B0/C4, 0x4183C7 and timer callback 0x456160.
Known missing-argument startup behavior remains as documented in lifecycle
evidence. Compiling this ABI boundary does not qualify those callers or prove
function equality, complete game linking, native input or executable equality.

## Shutdown address correspondences

The full 117-byte shutdown body was compared against its complete COFF COMDAT.
At VA 0x455E20 it reads the acquired flag at 0x50E270. The reads at
0x455E29/3E/47 and final null store use keyboard pointer VA 0x50E26C;
0x455E5C/65 and the following null store use parent pointer VA 0x50DF60.
The final timer guard reads VA 0x4BA65C at instruction 0x455E7A, the timer
argument reads VA 0x4BA658 at 0x455E83, and CALL [0x64C46C] at 0x455E89
uses the authenticated WINMM timeKillEvent import slot. matching.json maps
those five globals and __imp__timeKillEvent@4 to these original locations.
The import correspondence is to the IAT slot, not the imported function body.

## Callback and state consumer correspondences

Authenticated disassembly at VA 0x455AB2 and 0x455AB7 clears callback slots
VA 0x50DE14 and 0x50E678. Dispatcher VA 0x4560C0 reads the first slot and
conditionally invokes it with two caller-cleanup arguments. Held-state load
at VA 0x456078 uses base VA 0x50DE60 plus the low-byte scan code. Press and
repeat consumers add bases VA 0x50E068 and 0x50DF68 at instructions
0x456086 and 0x4560A6, then test/clear the indexed byte. These references
establish the corresponding semantic globals independently of code equality.

The complete 19-byte timer callback at VA 0x456160 calls VA 0x455EF0,
loads callback slot VA 0x50E678 at 0x456165, conditionally calls it and
returns with `ret 0x14` at 0x456170. Its actual caller registration is the
five-argument WinMM timeSetEvent call at 0x455DFE. VC4.2 emits the complete
isolated COMDAT _Input_TimerCallbackNative@20, also exactly 19 bytes.
The explicit object_regions entry maps its sole authenticated range to that
complete decorated symbol. It neither truncates a section nor excludes gaps.
The existing input timed/polling evidence documents consumer callers.
