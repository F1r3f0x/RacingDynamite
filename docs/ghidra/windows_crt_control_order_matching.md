# Public x87 control register and access order

Owner crt_float_env; complete production decomp/src/crt_float_env.c.
Primary RVA71310/65 bytes, _control87. Baseline c0c935b has537 relocation-aware
matches,491 differences,one mapping blocker among1029 reconstructed functions;
all99 complete production units compile. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra evidence is retained in
build/crt-control-order-ghidra.json/log: all65 original bytes, the public24-byte
_controlfp caller,161-byte _abstract_cw and141-byte _hw_cw callees. Independent
full decoding and the one inventoried direct call47136F from _controlfp are in
-original.json. The callee call return is471374; this establishes the caller word
seen by the original wide stack read. No addresses/ranges/fingerprints change.

The original reserves four local bytes and saves ESI. Relative to that resulting
ESP: saved ESI is0, replacement word4, hardware word6, return word8, value12,
mask16. Waiting FSTCW writes the hardware word, then MOV EAX,[ESP+6] reads four
bytes, including the low two bytes of the caller's return word. The real unsigned-
short _abstract_cw helper ignores that upper argument half. Preserve this actual
read extent and its page-boundary fault behavior. After the helper, mask is read
once into ECX, copied/complemented in ESI and ANDed with old EAX flags; value is
then loaded into EAX, ANDed with cached ECX, and ORed into ESI. The real converter
receives all32 abstract result bits. Its AX result is stored and unconditionally
loaded through FLDCW, including mask0. The full abstract result is returned in
EAX. _controlfp still removes only the denormal bit from its mask before calling.

Earlier C composition experiments are recorded in windows_crt_float_environment_
matching.md. Sixteen fresh previous/result/request-local, declaration-order and
volatile-read C variants all emit63 rather than65 bytes and also perturb the
existing raw _ctrlfp body. A symbolic whole-function hardware/register/access
exception emits the complete65 bytes. Retain the original three uninitialized
local declarations in their original order: removing them changes the existing
raw _ctrlfp output. The selected declaration-preserving variant changes only
_control87; all other ten bodies/references, noncode/COMMON storage and existing
header/layout assertions remain unchanged. All18 complete-unit sources, objects,
commands and logs are in build/crt-control-order-candidates. No initialization,
dummy runtime operations, padding, byte encoding, copied instruction blob, new
header/type/global, compiler profile, correspondence or comparator change is used.
All eleven floating-environment functions now match629 complete original bytes.

A fresh7216-case original/source/prior component executes four complete functions
from the complete production unit, with actual source converters and public caller.
It uses no helper/service models or source original-code fallback. Full GPR/EIP/
flags, all physical x87 registers, control/status/tags, complete stack storage and
ordered accesses/faults agree for7184 returns and32 memory faults. Independent
checks include7184 abstract/word return results,4112 hardware-control updates,
5136 ignored-upper-word observations,16 caller-memory mutations and7216 live x87
register/tag preservation cases. All2048 relevant encode combinations,1024 decode
cases with ignored upper argument bits, unknown32-bit abstract bits, denormal-mask
exclusion,64 initial sticky patterns, eight TOP positions and varied live physical
registers/tags are covered. Hardware readback checks defined control bits.

Eight guarded fixtures cover return-word overread, hardware-word write and crossing
read, mask/value reads, replacement write/read and return-stack access. Sixteen
mutations retain the cached original mask while the later value read sees the new
caller word; no service result or callee is replaced. Prior C differs in4128 ordered
execution/state observations and ten terminal fault states, while all observed
normal return values agree. Waiting x87 instruction timing and future unmasked
native trap delivery remain outside the emulator proof; no native execution or
pending hardware-exception certification is claimed.

Full workflow completion, required tests, audits/exports, fresh production linking
and actual-index rebuilding remain required. Whole-CRT application-entry linkage,
12 unresolved game-link definitions, LISA's disjoint object mapping, original layout,
two clean linked builds and native game acceptance remain unfinished. Relocation-
aware function matches do not establish exact executable equality.
