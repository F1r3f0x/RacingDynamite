# Windows CRT multibyte startup and codepage setup

Owner crt_multibyte_setup: _setmbcp RVA6ec30/475, getSystemCP6ee10/77,
CPtoLCID6ee60/95, setSBCS6eec0/44 and __initmbctable6ef00/11. These are
complete existing FPO extents; original source filenames are unknown. The setup
unit consumes actual multibyte state owned by crt_multibyte, not synthetic backing.
Its case-info12 bytes4bc068, default flag4bc074, group masks4bc078 and five48-byte
records4bc080..4bc16f are independently authenticated data. Padding and neighboring
state remain unclaimed. Source/table widths and offsets must be asserted.

Fresh read-only Ghidra inspection checks program identity first; metadata, code,
instructions and xrefs are retained under build/crt-multibyte-setup-ghidra.json/log.
Independent authenticated PE instructions and seven direct inventoried call
contexts are in build/crt-multibyte-setup-original.txt and its callers JSON. Raw
instructions take precedence over decompiler artifacts: getSystemCP's import
jumps are actual GetOEMCP/GetACP calls through their verified IAT slots, not
unrecovered jump tables. The apparent CPINFO.LeadByte[0] assignment is absent
from the instructions; its pair scanner advances a pointer and reads only.

## Original policy and state

getSystemCP first clears the default flag, then resolves -2 through GetOEMCP,
-3 through GetACP, or -4 through the independent ctype conversion codepage4bc6e8.
All three aliases set the default flag1; literal values retain flag0. The resolver
runs before the cached-codepage equality test, so even unchanged requests update
that flag while leaving the classification/case state untouched. A requested0
that equals current0 does not clear a manually changed table. Other literal
values retain all32 bits. Verified IATs are GetOEMCP64c3a0 and GetACP64c39c;
GetCPInfo64c398 was already established by the collation batch.

The setter prefers five built-in records for932,936,949,950,1361, without asking
whether the host API supports them. Each48-byte record contains a DWORD codepage,
six WORD case parameters and four8-byte range groups. Group masks are1,2,4,8.
It clears all257 byte-type entries, scans inclusive range pairs until either end
is0, ORs the group's mask at byte+1 and copies the full12-byte case parameters.
It stores the multibyte codepage and obtains its own locale through CPtoLCID.
The only locale mappings are932->411,936->804,949->412,950->404 (hex LCIDs).
1361 deliberately falls through to locale0 despite having a built-in record.
No modern codepage correction or ctype/multibyte state alias is introduced.

Other codepages call real GetCPInfo. Success must equal exactly1; a different
nonzero return follows the original failure path. On failure, default requests
reset to single-byte mode and return0; explicit requests return-1 while preserving
the previous classification/codepage/case state (apart from the resolver flag).
On success the table is cleared. MaxCharSize>1 scans the native lead-byte pairs
for bit4 and marks byte values1..254 with bit8, excluding0 and255. This applies
even to larger character widths or empty lead ranges. MaxCharSize<=1 sets the
multibyte codepage and locale to0. Both successful native paths clear all case
parameters. Range scans retain their original missing bound checks and unsigned
inclusive counters; no new lead-table or encoding validation is added.

setSBCS clears257 type bytes, codepage, locale and12 case-info bytes; it does not
clear the default flag, the ctype codepage, the literal records or group masks.
The startup wrapper simply calls the actual setter with -3. The original caller
ignores EAX, so its void source spelling adds no result assignment.

## Complete comparisons and initialized data

Focused comparison8dca636d1c5b4581a9c7601dc0cb9bf0 establishes four full relocation
matches: resolver77, CPtoLCID95, reset44 and initializer11, totaling227 bytes.
CPtoLCID includes the entire embedded19-byte selector and five-DWORD destination
table; normal section-local LABEL placement resolves them only after the complete
95-byte extent agrees. No switch data is trimmed or treated as an instruction
prefix. The setter remains473 versus475 bytes with operand/register, copy-address
and instruction-layout differences. It is unfinished; no mask, padding, alternative
compiler or assembly exception changes that comparison. All five functions use C
and the existing pinned compiler options.

The initial data audit in build/crt-multibyte-setup-data-check.json authenticates
260 bytes across four real writable records: case info12, default flag4, group
masks4 and complete codepage table240. COMMON storage is checked as loader-zero
backing with exact extent; initialized data must be writable, non-executable and
free of relocations. A final audit binds the fresh workflow object separately.
The structs/unions assert48-byte records,12-byte case info and offsets4/16.
Source declarations do not claim original linked placement or intervening padding.
Existing multibyte state remains in its original source owner; shared headers are
unchanged, and no fake table, zero alias or host CRT is substituted.

## Native and production-link limitations

The symbol-closure diagnostic build/crt-multibyte-setup-native-closure.json follows
actual complete COFF owners. Through the real ctype codepage and errno/state
ownership it reaches57 whole production units, including startup/game dependencies.
A native link attempt uses only freshly rebuilt owners from the full manifest,
actual available import libraries and /NODEFAULTLIB. Its real outcome is recorded
in build/crt-multibyte-setup-native/result.json; the entry checks aliases, all table
bytes, case parameters, cached requests and real native failure/reset behavior if
linking succeeds. A failed link must retain unresolved symbols and executed=false,
with no native-success claim or replacement state/helpers. Data checks and isolated
function matches do not establish complete environment/startup integration.

Full workflow and actual-index checks must preserve all330 HEAD matches, record
honest outcomes and export the authoritative DB and both dashboards together.
Remaining code differences, Lisa's discontiguous mapping, import libraries,
production linking/layout, native full-game smoke checks and exact EXE equality
remain open. This batch is reconstruction progress, not executable certification.

Later complete setter schedule and fresh five-function component checks: [windows_crt_setmbcp_schedule_matching.md](windows_crt_setmbcp_schedule_matching.md). Historical findings above are retained.
