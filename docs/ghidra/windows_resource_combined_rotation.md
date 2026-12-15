# Combined resource rotation at RVA 0x5eb40

The graphics resource draw caller at RVA 0x5e880 passes a matrix destination
and six DWORD phase angles, then removes the arguments from its stack. The
849-byte leaf makes no calls. Its only external operands are twelve signed
loads from the existing sine table (VA 0x51bb60) and twelve reads of the
binary64 scale at 0x47aef0. Each phase selects a cosine by adding a quarter
turn with DWORD wrap and a sine using the unadjusted phase. The mask and
shift produce aligned byte offsets within the table.

The original reserves 56 bytes for fourteen binary32 scratch cells. It
reads all twelve samples before writing the matrix and stores the nine
output elements in order. Some intermediates survive on the x87 stack
across a binary32 store: the first product uses unrounded sin(bz), the
second row consumes both rounded and unrounded A12, and the last row keeps
A22 live until its third column. Splitting these into independent float
operations changes results under some x87 control settings.

Complete translation-unit C trials using individual volatile locals, a
fourteen-float array, a named frame, and a cached A22 produced 881 or 887
bytes. A nonvolatile form reached 1,002 bytes. Some C candidates matched
all 1,536 sampled matrices at six control settings while changing the native
spill locations and instruction sequence. The symbolic assembly exception
retains the native stack layout, data accesses, live x87 values and stores.
It declares the frame and phase arguments through C layout expressions.

After resolving both external symbols the 835-byte producer decodes to the
same 233 instructions with identical operands. Fourteen accesses to the
zero-offset scratch cell use the shorter no-displacement encoding. The
original spells each with an explicit zero disp8. The complete-extent
comparison therefore remains different. No padding or instruction bytes
are supplied to change that outcome. The production order places this
body between the single rotation builder and the projection routines.

The [reviewed C matrix builder](../ports/resource-triangle-queue.md) preserves the tested sample and element order, mixed intermediate rounding, aliases and the incoming x87 value in the scoped case.
