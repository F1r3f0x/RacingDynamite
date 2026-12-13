# Complete Windows screenshot schedule

The `screenshot` module owns `Screenshot_SaveTGA`, RVA46040, the complete317-byte
ordinary C helper. Its original SHA256 is
`71f7a926be66f7e2a6ccaaafaa2e88d74ff2af72a0cebfc69971fd84c420a6ef`.
The target fingerprint remains the authenticated Windows image in target.json.
An identity-first discard-only Ghidra session reread the entire helper and its
hotkey caller; `build/screenshot-schedule-ghidra.log` retains that inspection.

The counter at4949C8 is read by MOV EAX at446053 and written by MOV [absolute],ECX
at446067. The filename argument PUSH at446061 references499794; the complete
ten-byte text there is `IGN%d.TGA` including its terminating zero. These operands
bind the existing source counter and compiler string label, rather than inferring
an address from a desired match. The counter is ordinary initialized writable
storage in the complete screenshot owner. This does not establish original final
placement of either contribution.

The original explicitly writes zero to header bytes12..15 before writing bytes16
and17, then replaces width and height through two WORD stores. Palette reads
reload the live track pointer three times per entry. Dimensions are read width
first, then height, for each multiply; the pixel loop reloads both on each pass.
The loop condition is signed, and arithmetic wraps at32 bits. These details are
part of the reconstruction, including partial writes and the absence of allocation
or file-write error handling.

## Pinned compiler qualification

Baseline9461457b has862 relocation-aware matches,248 differences,no compilation
or correspondence blockers and32 unreviewed candidates. The old screenshot body
compiles to303 bytes. Restoring the18 individual header stores,two WORD writes,
separate advancing palette output pointer and signed palette/pixel loops yields
314 bytes under /G3,/G4,/GB. /G5 emits the original317-byte schedule,including its
single naturally generated NOP,EBP save and live palette-pointer reloads.

Eight complete-owner processor/product trials and eight complete-owner product
view/loop trials are retained in build/screenshot-schedule-trials and
build/screenshot-product-trials. Swapping expression operands or temporary
assignments does not fix the multiply order. The for-loop reproduces the original
comparison direction and counter placement. Three final complete-owner declaration/
address trials in build/screenshot-order-trials identify the remaining causes.
Consistent height/width extern declarations before platform.h retain the original
width-first read/IMUL order without changing either shared declaration or storage.
Pointer arithmetic forms retain one differing SIB byte; explicit32-bit integer
address arithmetic produces the original base/index selection. Existing pointer
and int size checks remain,and a WORD-size assertion is added. Every arithmetic
product is unsigned modulo32 before the signed loop test. No assembly,padding,
new runtime helper,compiler fallback or comparison relaxation is introduced.

The adopted /G5 candidate applies only to the complete screenshot translation unit
through the existing evidence-backed processor policy. All317 bytes and every
DIR32/REL32 operand pass the unchanged comparator. No extent,object-range mapping,
code-order recipe or original layout assertion changes. Both new global bindings
refer to existing source definitions; no replacement storage is introduced.

## Current validation scope

The full queue,actual-index gate,production link,retained layout checks and current
native observer must preserve all862 established matches. Fresh SQLite results and
both dashboards are exported together. Historical Unicorn receipts described in
windows_screenshot_tga.md are not current native or byte-match evidence.

The source-only native observer calls the real screenshot,heap/pool,CRT formatter
and file writer. It checks1536 complete calls: eight dimension pairs,four sequence
values,twelve masked x87 control modes,empty/seeded x87 stacks and successful/locked
output files. The independent file oracle checks the complete18-byte header,all
768 palette bytes and every pixel. The fixture includes zero dimensions,truncated
WORD dimensions and wrapped products that still request safe small allocations.
It retains an occupied pool with live allocation and checks that screenshot cleanup
preserves it. Caller stack,saved registers,x87 state,sequence progression and source
state are checked. Files live only in a new private generated fixture directory.

Normal calls use DF0,as required by the real CRT file/formatter path. No DF1
successful-return,asynchronous live mutation,allocation failure or deliberate output
aliasing claim is made. Large positive/negative decimal sequences can exceed the
original16-byte filename buffer; that bug and the missing allocation guards remain.
The helper match is not a whole-game screenshot,device or exact executable claim.
The differing CRT formatter and other248 baseline differences remain unfinished
unless a genuine new full-function comparison explicitly establishes otherwise.
