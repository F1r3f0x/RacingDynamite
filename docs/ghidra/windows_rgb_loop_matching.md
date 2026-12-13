# Rejected RGB loop follow-up

Existing complete math3d owner: ClearRGB64FF0/62, ExpandPaletteToRGB65030/121,
QuantizeRGBToPalette64B80/122. Authenticated Windows SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Read-only identity-first `build/rgb-loop-matching-ghidra.json` has13 successful
requests for all three complete bodies and their single recorded callers.
`build/rgb-loop-callers-ghidra.json` has seven successful identity/raw-window/xref
requests. The actual call sites are464643,464734 and4647FB in the63CD0 parent;
no parent body is replaced by these observations.

Current reports retain59 complete-unit trials:18 clear load/declaration orders
in `build/rgb-clear-order-trials.json`,16 cursor/row-lifetime and palette-index
forms in `build/rgb-cursor-lifetime-trials.json`,seven byte-reuse/destination-order
quantizer forms in `build/rgb-quantize-byte-trials.json`, and18 clear-definition
positions in `build/rgb-definition-order-trials.json`. Every trial preserves all
12 established vector matches, but none adds a complete RGB match. All candidates
are discarded; math3d.c and processor settings are restored byte for byte.

These results overlap earlier loop/placement research; they do not constitute
new compiler qualification or evidence that a tested declaration was historical.
Earlier constraints and component/native evidence remain in
[the clear record](windows_math3d_clear.md) and
[the quantizer refinement](windows_math3d_quantize_operand_matching.md).
Do not repeat their exact failed variants without new evidence or source context.

Clear retains13 register/load-operand differences in its full62-byte extent.
Palette expansion retains25 differences in121 bytes, involving palette/count
register selection and indexed addressing. Quantization retains32 differences
in122 bytes. No instruction, operand, extent, header assertion or match comparison
is masked, padded or weakened. No assembly rewrite, source split, dummy local or
CPU override is retained. These functions remain unfinished; continue independent
work rather than recording any of these trials as a match.
