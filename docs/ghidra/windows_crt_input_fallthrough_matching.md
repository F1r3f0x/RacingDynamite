# Formatted-input parser frame and control diagnostics

Owner crt_scan_input;original _input RVA6FBD0/3225 and matched sscanf6A800/68.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first read-only Ghidra covers both entire bodies,scan-set data and
real callers. The parser's apparent four-byte total length difference is not one
isolated instruction:the source frame is444 versus448 bytes,uses three rather
than four saved registers and has differing initial stores,register allocation,
stack offsets and control schedules. Full extents include both switch tables.
Diagnostic disassembly alignment is exploratory only;no normalized result enters
the strict comparator or establishes a match.

Sixteen fresh complete-unit C trials vary the three real initialized fields'
volatility and move the complete sscanf definition before/after _input. All keep
the full68-byte sscanf match. All parser bodies remain3229 versus3225;none is
installed. The complete production source/header,data,flags,types,assertions,
existing correspondences and region mappings remain byte-identical to baseline.
The concrete remaining work is the original frame/register/branch schedule and
all inline data. No dummy frame word,opaque instruction blob,extent truncation,
new compiler or comparison weakening is introduced. Original uninitialized token,
conversion,overflow,scanset and I64 quirks remain as documented in
windows_crt_scan_input_matching.md. This is rejected compiler evidence,not a
parser or native-runtime acceptance claim.
