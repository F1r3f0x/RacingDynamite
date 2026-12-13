# Deterministic guest allocations for the pinned LINK host

## Scope and authenticated defect

This changes the Linux execution environment of the authenticated LINK4.20.6164,
not the compiler, game C/C++, SDK, libraries, objects or output image. The affected
network batch owns provider5A7A0/140, session5AC40/134 and join5A8A0/289. Their
complete C bodies, frame records and all other production code remain unchanged
by this host condition. This grants zero additional function matches.

The original MISC record requires three zero reserved bytes. The authenticated
LINK instructions allocate272 bytes at linker VA42A6CE and initialize offsets0..8
and12 onward; offsets9..11 retain heap contents. The raw-output verifier continues
to require all three zeros and rechecks the complete image hash after audits.
It never writes them. Earlier output-patching approaches remain retired.

The previously pinned host
`c2d15d6235c304bc9f5f136ebc1dd932a5735351091deb61b6fe4656663f10a7`
produced the accepted dialog candidate with reserved000000. A fresh independent
index build instead produced000300. Both source-built images are
911872 bytes, while the authenticated original is915968 bytes. They differ only
at file offset894474. Two further raw links of each complete input set repeat
its own result. Absolute `/Fo` paths appear in compiler-owned S_OBJNAME records;
basename-only complete-unit controls preserve all804 code/reference tuples,
791 frames, complete backing and1909 publics, but also produce000300. Basename
outputs are not adopted. No path padding or heap allocation sequence is tuned.

## Explicit generic host condition

`tools/link_host/wibo-heap.patch` sets the existing guest allocation zero-initialization
choice for every allocation and realloc extension in upstream `src/heap.cpp`.
Existing payloads survive realloc. The policy has no guest-program, allocation-size,
return-address, record-offset or output-file special case. The existing upstream
large-allocation path already obtains zeroed virtual pages; normal allocations use
mimalloc's zero-allocation primitives. This deliberately specifies previously
unspecified fresh allocation bytes. It does not establish the historical host.

The drive patch remains unchanged. Upstream revision
`c1a7d472bd49e5dbaf3fe9aec272461b2e12f68a`, embedded Wine DLLs, mimalloc revision,
host compiler conditions and disabled process-wide allocator override remain.
The heap patch SHA-256 is
`f0803f78d95e237c75f85676f6b90dbf4624db722ce56808877a1eb1e83310ef`.
The selected host SHA-256 is
`d0340981339604aa54c481df4b02e9148c2e82b36de125e0096f215cde05d06c`.
`tools/build_link_host.py` verifies both patches before fetching/building and
checks the resulting host before installation. `input_hashes()` binds both patches.

## Independent controls and limits

Retained controls are under `build/link-host-deterministic-heap-controls/`:

- Two fresh source/dependency/build directories produce the selected identical host.
- A pinned-VC4.2 `/MD` probe exercises CRT malloc/realloc/free and Win32
  HeapAlloc/HeapReAlloc/HeapFree across nine sizes and360 reuse/growth cycles.
  Both hosts retain written payloads. The former host exposes2607521 nonzero fresh
  or growth bytes; the selected host exposes zero. Both actual exits/logs remain.
- Six fresh raw links with the selected host cover two links each of primary,
  independent clean and basename-control input sets. All produce reserved000000
  and SHA-256 `79d06f7bd15f5ee68294726c62cd49b32e6b03ec2dbec2f58b0aa176c632aaea`.
  Every byte outside the three reserved bytes also agrees. Inputs are copied in
  full; compiler-owned objects, response/order files, source-built PDB seeds and
  pinned archives remain intact. No object or executable payload is rewritten.
- The first equivalent direct-primitive host variant and its six raw links remain
  as separate experimental evidence; only the selected assignment-based patch is
  pinned. A unit check rejects a changed heap policy before any fetch/build.

The earlier840-test pass predates the changed input closure. Renewed completion,
calibration, full tests, exports, actual-index gate, independent clean production
link and paired native smoke are required for adoption. Held host/enumeration C
research is outside this production batch. Original executable geometry, remaining
70 function differences, unqualified historical compiler/language/host identity
and literal executable equality remain unfinished.

The first renewed actual-index gate passed, but its clean wrapper stopped before
compilation because Git treated unified-patch context prefixes as whitespace
errors. The heap patch now uses the same zero-context format as the drive patch.
It produces exactly the same upstream heap source and pinned host executable.
The interrupted test run and failed wrapper receipts remain; fresh validation
binds the corrected descriptor and unchanged841-test suite.
