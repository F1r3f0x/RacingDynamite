# LISA 2x2 texture filter schedule

LISA owns complete575-byte filter RVA47FB0 and the existing262144-byte RGB64
lookup at VA4CDD18. Related consumers: block filter481F0,expansion475C0,lookup
initializer/cache48620. Identity-first discard-only Ghidra inspection reads both
filter bodies,the initializer and complete inventoried callers against target
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Full-owner pinned C trials produce526 bytes,515 with volatile dimensions,528
with volatile x/y and521 with both. They do not reproduce the pre-frame height
load, exact local/borrowed-slot access schedule and write-before-feedback order.
The symbolic exception retains the complete575 bytes and sole real lookup
reference, including three original NOPs at+198/+1A8/+1B6. No code arrays or
instruction padding are added. The checked92-byte frame describes four saves,
eleven local DWORDs,return address and seven borrowed cdecl slots. Public header
and all previous layout assertions remain unchanged.

The lookup's former COMMON array definition duplicated the adopted zero-region
backing. Its unchanged typed declaration is now extern; one code-free canonical
label at the original operand address reuses the existing zero span. All708 prior
labels remain exact (709 total). No new buffer extent or initializer is invented:
the existing64x64x64 type and actual cache read/write/loop bounds already cover
262144 bytes. Original PE virtual-zero boundaries authenticate initial storage.

The default-speed symbolic producer initially emits576 bytes: explicit-count
SAR is one byte longer than the original implicit-one form. A local size pragma
emits the original575-byte complete schedule and is reset immediately afterward;
all other translation-unit/compiler settings remain the pinned candidate. No
opcodes are injected or comparisons weakened. Complete original function SHA256:
c2a1dafad6cd5449efcb166ed91a0fa82127000ccd8260a505ac07ae34228268.

Fresh native validation retains all1108 complete production bodies and every
actual metadata/import object. An independent coordinate/palette-feedback oracle
checks every byte of a256KiB arena and the entire256KiB lookup,including in-place,
shifted,source/palette/output/lookup overlaps,zero/negative strides,nonpositive
and wrapping dimensions,all edge shapes and a complete256x256 image.40 fixtures
run across12 masked x87 modes,both DF values,and empty/seeded x87 stacks.48 guard-
padding cases prove palette byte3 is unread;48 incoming-slot aliases prove the
output can alter the source argument before its later pointer progression.
These2016 calls also verify all seven borrowed argument slots and native ABI.

Twenty terminal scenarios (ten with each DF) check the original pre-frame height
read,first source and palette reads,right/lower samples,protected output,feedback
palette read after output,readonly incoming-slot publication,palette green read,
and a second-pixel fault after a committed prefix. Original PC,frame,saves,x87/DF,
partial pixel bytes,feedback sums and argument mutations are checked. The leaf has
no callees or floating instructions. No substitute game/CRT helper is introduced.

Historical GCC/emulation/native receipts in windows_lisa_texture_filters.md are
not current success evidence. Current complete-owner pinned trials,authenticated
read/caller reports,and fresh literal-index link/native proofs are retained under
build/lisa-2x2-*. Block481F0,expansion475C0,lookup48620 and the remaining differing
functions still need byte reconstruction. Whole-game acceptance,original absolute
layout,two clean identical complete builds and exact executable equality remain
unproven; this is a relocation-aware function match and canonical data-layout step.

## Current high-level and processor continuation

The58 complete-owner controls in
[the C/C++ hypothesis evidence](windows_lisa_texture_filter_c_hypotheses.md)
include52 unsuccessful high-level trials and six preservation controls. O2/G5
ordinary C reproduces the initial height load before stack allocation and emits
natural scheduling NOPs. These features do not establish original assembly.
The protected575-byte reference remains, because local homes, complete code,
aliasing and pointer-publication schedules still differ. No production match or
source-form count changes, and no production frontend/processor switch follows.
