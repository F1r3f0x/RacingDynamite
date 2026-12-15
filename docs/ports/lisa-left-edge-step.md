# LISA left-edge step initialization

Height is the wrapped Y1 minus Y0 word. An unsigned height at most 65,536
selects reciprocal multiplication. Heights zero through two use `0x7fffffff`;
other short heights use the integer quotient of 2^32 divided by height. The
wrapped X difference is multiplied as signed, and product bits 16 through 47
become the X step. Larger unsigned heights use the original signed paired-word
division and preserve quotient-overflow faults.
[Original edge analysis](../ghidra/windows_lisa_edge_geometry.md)

After publishing the step, the helper rereads Y0 and X0, then reads the shared
step. Initial X is wrapped X0 times 256 plus the low-word product of
`256 - (Y0 & 255)` and the arithmetic step shifted by eight. This preserves the
original quantization and aliased-input schedule. All three discovered register
caller sites pass the edge through cdecl; the builders remain open.

The [comparison](../../tests/lisa_left_step/oracle.py) checks reciprocal and
signed-division boundaries, wrapped/extreme/random coordinates, input/state
aliases, read-only/truncated pointers, first faults and changed shared steps.
It compares ordered shared accesses, complete caller-data/state pages, stack and
arguments, nonvolatile registers and direction flag. The production C body uses
the authenticated 52-byte signed multiplication helper from pinned LIBC.LIB;
the native link check verifies that provider and the exact tested calls/data.

A combined quotient/remainder expression in the first trial produced step zero
for `(512,255)` to `(4096,65535)`, where the original produces 3598. Separate
volatile captures retain the correct result with the pinned optimizer.
[Retained failed trial](../../build/lisa-step-next/de783cf244484ef98fb235dcaec8f47e/first-difference.txt)

The [native fixture](../../tests/lisa_left_step/caller.c) verifies the original
96-byte zero state, then executes the frozen thirteen textured-parent cases
through ordinary and clipped builders. Every pixel is compared with freshly
executed original expectations. A changed initial X fails that native image.
[Reviewed contract](../../tracking/behavior/0x24ea00.json)

Private stack/code aliases, incidental scratch-register/condition-flag results,
exception recovery, concurrency, exhaustive geometry/assets and general UV or
shading fidelity are excluded. The native cases use a valid viewport and constant
texture pixels. Whole-game integration is a separate review.
