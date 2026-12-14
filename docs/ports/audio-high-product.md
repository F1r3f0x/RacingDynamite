# Windows audio unsigned high product

`Audio_MulHighU32` (RVA `0x65DC0`) returns `floor(a * b / 2^32)` for two unsigned 32-bit words. The [C implementation](../../decomp/src/audio.c) widens before multiplying and shifts the unsigned product by 32. For example, `0xFFFFFFFF * 0xFFFFFFFF` returns `0xFFFFFFFE`. The pinned VC4.2 frontend compiles this complete audio owner with `/TC`; the selected C representation does not establish the historical source language or spelling.

The authenticated original is a 15-byte ordinary cdecl routine. It saves EBX, loads the two stack arguments, performs unsigned `MUL`, returns the high word in EAX and restores EBX. Its one inventoried direct caller is `Audio_SortVoicesByPriority` at call site `0x46727B`. The caller uses EAX as an envelope index and cleans eight argument bytes. It overwrites EDX and arithmetic flags before consuming them. EBX/ESI/EDI/EBP, stack balance and x87 control/tag state are checked; the other caller-clobbered outputs are not part of this interface.

## Compiler runtime boundary

The C body is 17 bytes in the reviewed build and tail-jumps to `__aullshr` from the authorized, hash-locked `LIBC.LIB`. [Runtime authentication](../../tests/audio_mul_high/runtime_abi.py) selects its unique complete 31-byte code section, with no data or relocations, and hashes the archive, member and code. The native tests verify the linked provider and complete helper bytes.

The helper receives the product in EDX:EAX and count 32 in CL. It returns the shifted word pair in EDX:EAX through a normal `RET` to the game's caller, leaving the two cdecl arguments for caller cleanup. It preserves the nonvolatile registers and clobbers arithmetic flags, EAX, EDX and CL. The wrong-shift control uses count 31 and compiles inline; its native link need not contain the helper. This is runtime support, with zero game-source credit. No assembly bridge remains in the game function.

## Verified behavior

The [differential contract](../../tests/audio_mul_high/contract.py) executes the complete original primitive, the complete-owner C function and the actual locked shift helper. Its 1,507 cases include unsigned boundary/sign/carry combinations, each power-of-two position, seeded random pairs and alternate flags/x87 control. Results also agree with independent arbitrary-precision multiplication. Caller memory and preserved ABI state remain unchanged. Shifting by 31 instead of 32 is detected by 1,393 cases.

The [native caller](../../tests/audio_mul_high/caller.c) first executes the real voice-priority sorter. Three synthetic voices use positions 1, 3 and 5 with reciprocal `0x80000000`; the correct high words select envelope entries 0, 1 and 2. With one leading voice allowed, envelope values 1, 9 and 3 produce voice order 1, 0, 2. That order was independently checked on the original sorter. The wrong-shift control selects a different head and exits 42 at this first check. The positive caller also checks 10,000 random scalar products, boundary pairs and powers of two against an independent 16-bit partial-product reference.

[The runner](../../tests/audio_mul_high/run.py) compiles a function-scoped mutation in the complete audio owner and links both native variants against production dependencies and the pinned CRT. The staged gate separately binds the fresh tested C body and relocations to the complete production build. The sorter remains assembly debt; its native fixture adds no port credit for that function.

## Limits

All unsigned 32-bit operand values are within the mathematical scope. Incoming cdecl argument words must be readable ordinary RAM. Unreadable-argument fault order, arbitrary private-stack/code aliases, concurrent mutation and exception CPU/unwind context are outside coverage. The caller fixture covers three valid synthetic voices, not full scheduling, sample loading, device initialization, audible output or gameplay. The former inline-MUL exception and byte comparisons are [historical evidence](../ghidra/windows_audio_high_product_matching.md). Use `python tools/port_status.py --rva 0x65dc0` for the current qualification.
