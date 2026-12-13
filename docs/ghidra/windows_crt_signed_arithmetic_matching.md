# Windows CRT signed arithmetic and fixed-point division

Owner crt_arithmetic: _alldiv RVA69680/170 and _allmul69730/52, with existing
_aulldiv72010 and _aullrem72080 unchanged in the same complete production unit.
Owner menu: existing Menu_Div16 RVA12640/35 remains in the complete menu unit.
Original filenames are unknown; the source filenames declare reconstruction ownership.

The two missing-FPO runtime entries are authenticated by Game_GetTime's original
16-byte argument sequences and direct calls41249b->469730 and4124b0->469680.
Read-only Ghidra metadata in build/crt-clock-arithmetic-next-ghidra.json/log
checks program identity first and identifies contiguous bodies469680..469729
(170 bytes) and469730..469763 (52 bytes), terminating with RET16. Intervening and
following padding is excluded. The saved Ghidra project lacks a function object
at412640; its complete35-byte FPO extent is independently authenticated from PE
instructions in build/crt-arithmetic-callers-next-original.txt.

## Required assembly contracts

The runtime helpers receive low/high dividend or multiplicand then low/high
divisor or multiplier in four stack DWORDs, return EDX:EAX and remove16 bytes.
The C compiler calls undecorated __alldiv/__allmul labels. Normal cdecl does not
express RET16 cleanup and stdcall would decorate a parameterized C name with @16.
Implementing each helper with the same C64 operator would recursively call it.
As with existing unsigned helpers, naked assembly expresses the actual compiler
ABI and hardware algorithm. Void source spellings supply labels only; no ordinary
C call prototypes are exposed. No instruction byte arrays, raw opcode directives,
source padding, trimmed extents or comparison exceptions are allowed.

Menu_Div16 is an ordinary two-argument cdecl function, but its computation is
32-bit IDIV of the signed EDX:EAX dividend (num shifted16). Original zero divisors
and out-of-range32-bit quotients raise hardware exceptions. C64 division followed
by a32-bit cast can instead wrap a too-large quotient and generates a different
runtime call. A minimal inline-assembly arithmetic expression is required to
retain IDIV and its faults; a normal local carries the result into the C return.
The menu translation unit, callers and other functions remain intact.

The menu local changes compiler literal $T28510 to $T28511. The immutable
eight-byte0.0 at479140 is established by original FCOM qword reference4043a5.
Both complete menu objects have identical99-byte Menu_DrawNotifications code
and identical references after renaming only that literal; both actual compiled
literals equal all eight original bytes without relocations. The proof is retained
in build/crt-signed-arithmetic-menu-literal.json. The correspondence follows that
verified definition/reference, not a guessed compiler temporary number.

## Recovered algorithms and comparisons

Fresh read-only program identity, metadata, decompilation, instruction/xref queries
are retained in build/crt-signed-arithmetic-ghidra.json/log. The saved project has
no function object at412640; those requests fail explicitly and do not override
the independent complete FPO instruction evidence. The raw authenticated instructions
and eight direct inventoried caller contexts are in
build/crt-signed-arithmetic-original.txt and its callers JSON.

Signed division counts negative operands and negates the stack argument pairs
into unsigned magnitudes in place. A one-DWORD divisor uses two base-2^32 quotient
digits. A wide divisor shifts both pairs until its high word is0, estimates the
quotient and corrects a possible one-too-large estimate against the original
magnitude. Exactly one negative input negates the result. The low64 representation
of INT64_MIN/-1 is preserved rather than adding an overflow guard. A zero divisor
retains the first native DIV fault. Multiplication uses one native low-word product
when both high words are0; otherwise it adds the two cross terms into the upper
word modulo2^32. It returns the low64 product for either signedness and preserves
EBX on its cross-term path. No native helper uses a recursive C64 operator.

Focused full-owner comparison18c434019ede4285bff843d29efc6d40 establishes full
relocation matches for Menu_Div16/35 and _allmul/52. All previously matched functions
in both complete units remain matches. The signed runtime helper is174 versus170
bytes: four explicit shift/rotate-count1 instructions use the longer encoding
emitted by the pinned compiler. Existing unsigned helpers remain108 versus104 and
121 versus117 with their code unchanged. Omitted-count syntax was tested in the
complete arithmetic unit (d421ab465b704dbd9abdeb4cdcc6302f); VC4.2 reports C2414
illegal operand counts. That diagnostic is retained and the standard explicit
counts are restored. No opcode directives or post-build edits replace them.

Menu_Div16 now directly sign-extends the shifted32-bit numerator into EDX:EAX,
performs IDIV and transfers the result through a normal C local/return. For example,
num=INT32_MAX,denom=1 overflows the hardware32-bit quotient. The prior C64 division
and cast could return-65536; the original and current complete35-byte function
raise the native divide fault. Negative numerators avoid relying on undefined
signed C left shifts. Zero divisors still fault. Callers and the public cdecl
signature are unchanged; the complete menu translation unit remains intact.

## Native runtime proof and limitations

build/crt-signed-arithmetic-native/result.json binds the complete arithmetic
production object from18c434019ede4285bff843d29efc6d40, compiled with the pinned
compiler and linked with actual kernel32 and /NODEFAULTLIB. Independent Python
integer arithmetic generates expected unsigned quotient/remainder, low64 product
and signed quotient truncated toward0 (wrapped to64 bits for MIN/-1). The executable
uses actual compiler-generated operators that reference all four production helper
labels; it supplies no replacement helper, copied instruction bytes or default CRT.

It passes5715 vectors,22860 primary operations and46794 assertions, including
zero/one, signed extrema, all high/low word combinations, near wide-divisor estimate
boundaries, carry/negation cases and seeded random32/64-bit divisors. Additional
cdecl/stdcall probe functions exercise generated callers and verify their actual
RET/RET16 ABI and helper references. Three separate executions observe real native
integer divide faults for unsigned quotient, unsigned remainder and signed quotient.
No arithmetic reference result is computed with the tested runtime helpers.

This is native testing under Wine, not original-binary differential execution.
Whole-menu native execution remains dependent on the complete production link;
its35-byte function match establishes the exact original instruction body without
pretending a smaller extracted menu harness is the complete module. Existing
hardware arithmetic and undefined-input behavior are retained, not sanitized.

A fresh complete-code/reference/material-data check must bind the full workflow
arithmetic object to the actual native-tested object, including the unchanged
unsigned bodies. A fresh immutable literal/consumer/uniqueness check must validate
the menu constant correspondence against the final object set. Full workflow and
actual-index gates preserve all334 HEAD matches and update both dashboards/DB.
The three runtime division bodies remain different; Lisa mapping, remaining
runtime/game callees, SDK import libraries, production layout, smoke checks and
exact executable equality remain unfinished.
