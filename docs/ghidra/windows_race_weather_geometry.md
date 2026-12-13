# Race weather geometry34840

Race owns the complete2818-byte VA00434840..00435341 extent. The only native
caller is35350 at00435528 with no arguments and ordinary cdecl RET. Identity-first
read-only Ghidra instructions, decompilation, xrefs and consumed constant/global
records are retained in build/race-weather-geometry-ghidra.json and
race-weather-geometry-data-ghidra.json. The independent decoded original is retained
in race-weather-geometry-decoded.asm. Authenticated image SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The complete production race unit now supplies the weather routine. Canonical
weather-init mesh pointers, descriptor pointer, offset arrays, phase words, voices
and tick storage remain owned by weather_init. Canonical race/racer/road/placement,
particle scratch and track-shading/setting storage is reused. No new mutable
backing or inferred mesh capacity is introduced. Consumed header/voice views have
layout assertions. Seventeen individually referenced doubles contribute136 readonly
bytes, plus the original weather move error text. Unused47A450 is not assigned.

The native code builds/erases rain or snow vertices and polygon streams, updates
snow sway/trailing endpoints, positions nine objects for each processed viewport,
updates palette/voice state and optionally publishes a lightning particle/sound.
Preserve signed bounds/division, wrapping DWORD arithmetic, short-circuit native
floating status tests including unordered inputs, live pointer reloads, publication
order and untouched mesh/scratch fields. The lightning path overwrites the viewport
loop index with a random road offset; the subsequent increment uses that value.
This bug is deliberately retained, not replaced with a separate random temporary.

Scoped x87 assembly preserves native extended arithmetic, FSIN/FCOS, retained
snow velocity across the first FTOL, status-word branch semantics, and conversion
order. Integer code and all calls remain source compiled; no copied instruction
blob, padding, changed extent or masked comparison is permitted. Relocation-aware
comparison and production-link diagnostics remain separate from native game/heap
execution, original layout and exact executable equality. This function remains
unfinished whenever its full compiled extent differs or comparison is blocked.

## Fresh component scope and unfinished byte matching

The pinned compiler emits2918 bytes against2818 native; this is different, not a
match. The initial2896-byte source trial passed the paired corpus but retained
extra volatile reads. The final source caches the native initial polygon count,
type and voice volume values, and reads horizontal offset before descriptor-base
publication. These correspond to the original cached values; no concurrency or
arbitrary asynchronous mutation proof is claimed.

The563-case paired component enters five actual functions from four complete
source units: weather, private FTOL, unit RNG, CRT RNG and particle publication.
All source-side original executable sections are erased. Six explicit fixture
boundaries model Race_PlaySpatialSound, Log_Printf, Race_FadePalette,
Gfx_SetPaletteNative, Lisa_UpdateObjectSpatialGrid and Audio_ResolveVoiceHandle.
They record actual argument words and prescribed fixture effects. They are not
production stubs, and this component does not prove their internal implementations.

Ordered observed writes, calls/model arguments, publication bytes, faults and
final fixture data agree, as do all eight physical x87 registers plus control,
status and tag words.394 captured GPR/flags snapshots differ and remain explicit;
FIP/FDP and full-processor identity are excluded. Twelve guarded/protected storage
faults and22 lightning-publication cases are covered. Independent checks include
70 geometry-growth/new-vertex cases and79 voice-ramp/overwritten-index cases.
Seeds selected against the actual CRT recurrence exercise all four random road
offsets and the resulting viewport skip behavior. Cases also cover odd/negative
polygon counts, live viewport-count/type/base changes at modeled LISA calls,
finish/split-screen branches, signed volume edges, six masked x87 control words,
phase/unordered values, two live x87 depths and a full particle pool.

Fresh race-weather-geometry-paired.json binds probe and object hashes. Full and
actual-index audits must preserve all501 prior matches, all prior race bodies and
references,98 other runtime units and all existing mutable storage/data. New data
consists only of136 semantic constant bytes and30 diagnostic text bytes; source
headers already present at80690ab are unchanged. Every new reference is checked
against authenticated instructions/data and existing canonical correspondences.
The normal complete workflow,163 tests, fidelity/provenance/exports, fresh pinned
link diagnostic and actual-index staged gate remain required. Defining34840 should
remove that unresolved symbol without substituting any remaining root or scratch
backing; linking, byte matching and native game/layout certification remain open.
