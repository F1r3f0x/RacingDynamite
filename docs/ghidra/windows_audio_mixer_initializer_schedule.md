# Complete mixer initialization schedule

Owner audio. Baseline e148b431 has863 relocation-aware matches,247 differences,
zero blockers and32 unreviewed entries. The complete293-byte initializer at
RVA65DF0 hashes to c36b96a3207b6342f14e2df65cc364bc9e8f5f9c59c4a7d9499310312397060a.
An identity-first discard-only Ghidra session rereads it,the matching106-byte
table producer at66030,the complete1531-byte DirectSound initializer at67920,
and both complete caller owners at577A0/237 and57950/39. Every read and direct
CALL is independently authenticated in build/audio-mixer-init-authentication.json.

## Original accesses and compiler constraints

The initializer reads the signed16-bit voice limit separately for both bounds
and for publication,sign-extends channels,copies only the low configuration flag
byte,and publishes rate/output/tick state. It shifts rate by8 with32-bit wrap,
sign-extends EDX:EAX and performs signed IDIV against a fresh configuration-tick
read. The first allocation argument is already on the caller stack at that fault.
The successful raw table pointer and scratch pointer are each published twice.
Tick count is reread after the second allocation. Scratch,left/right/surround
pointers retain their original writes and relative offsets;three flags are then
cleared. Failed allocation returns0;second failure frees only the table allocation.
The free helper leaves dangling pointer values. No new guards or cleanup policy
are introduced.

Thirty-five complete-unit C initializer trials retain size/order/operand
differences. The previous275-byte body caches configuration and the scratch
count across calls,omits duplicate publications and changes accesses/fault state.
Live views,reused locals,copy/loop forms,assignment chains and declaration orders
reach293 bytes but retain50 or63 differing bytes;other forms have289/295/296 bytes.
All full sources and real manifests are retained under build/audio-mixer-init*.

The documented exception uses symbolic integer instructions,named global symbols,
typed AudioMixerBinding fields and the actual cdecl callees. Three used constants
name the0x10200 allocation,512-byte alignment and0x20000 scale;they allocate no
runtime storage. Existing named types and all layout assertions remain. Every
branch,reference and byte of the entire293-byte COMDAT passes the unchanged
relocation-aware comparator with the pinned compiler. No instruction blob,opcode
emission,padding,helper replacement,range change or compiler fallback is used.

Complete-unit compiler context is a required constraint. The bare symbolic form
matches the initializer but swaps EBX/ECX roles in the C table's second half.
160 declaration orders,twelve table forms,nine naming forms,four optimization
forms,three definition placements and two return forms are rejected. The final
three semantic constants retain both complete matches. The adopted table C body
and every other function body remain unchanged;no diagnostic table edits,pragma,
placement change or extra local is adopted. All1112 other physical code/reference
tuples and457 non-code contributions must remain identical to the baseline.

## Validation and limits

The full queue records864 matches,246 differences,no blockers and32 unreviewed
entries,adding293 unique matched bytes for204857 total. Fresh completion,tests,
fidelity/database/export audits,actual-index rebuilding and production linking
retain all863 prior matches,1113 complete bodies,122 code owners,126 translation
units,four numeric producers,five metadata objects,736 canonical zero labels and
114 imports. Layout checks retain every prior assertion and require the complete
304-byte initializer prefix:293 code bytes and eleven natural CC bytes before
Audio_MixPoolToOutput. This is a relative-layout constraint,not original absolute
placement or exact executable equality.

The source-only native observer adds480 complete initializer cases:192 real-heap
successes covering eight configurations across twelve masked x87 controls and
empty/seeded stacks,plus288 signed-bound rejection cases covering both DF values.
It checks the real matching table producer's6291456 output cells against an
independent closed-form modular oracle,all pointer offsets/alignment,state copies,
unchanged configuration/master volume,caller frame,saved registers and live x87
state.192 real cleanup calls prove that dangling pointers remain unchanged.
Successful calls useDF0 through the actual CRT allocator;no successful DF1 claim.

Four isolated native division faults cover a zero denominator and signed quotient
overflow with both DF values. The original IDIV PC+74,partially published state,
all registers/defined shift flags,callee stack including its independently bound
return address,and seeded x87 state are checked. No production helper is replaced
or resumed past its fault. Allocation-failure branches,asynchronous mutations,
DirectSound/device execution and full native game acceptance remain unproven.
Differing functions and exact executable equality remain unfinished.

The [reviewed C mixer initialization](../ports/audio-startup.md) compares the original publications, failure paths and live offset inputs. Native startup and teardown run through the production sound system.
