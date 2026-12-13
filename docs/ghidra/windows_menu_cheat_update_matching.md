# Menu cheat update publication schedule

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline f31a0df:781 relocation-aware matches,305 different,zero blocked and44
unreviewed. Existing menu ownership and all114 owner RVAs remain protected.
Root9EF0/185 calls Input_MatchCheatCode456120/55 and Menu_PlaySound403D40/96.
Fresh identity-first Ghidra reads authenticate its complete body and caller.

The original first130 bytes iterate seven mutable cheat strings, XOR bit0 of each
matching flag, call real menu sound with(0,0,FDE8,55F0), conditionally update item15
and two dirty flags, then write identity indices0..10. The original tail reads
item4 before publishing available-count11, loads its sub_data and stores10,
reloads the live count, reads item5 before decrementing that cached count, loads
its sub_data and stores the decremented value, then publishes the dirty flag.
Null/guarded pointers fault after earlier stores; no checks or rollback are added.

Four prior plain-local ordering forms remain185 bytes with20 differing bytes
starting at130. Four additional complete-menu C candidates test volatile local
pointers, volatile pointees, volatile sub_data accesses and a volatile local count.
They produce208,185,186 and199 bytes respectively; the185-byte form retains the
same20 differences. These pinned-compiler limitations justify a53-byte symbolic
assembly block inside the existing C function. Together with the unchanged
two-byte compiler-generated POP ESI/RET epilogue,it forms the55-byte tail. The unchanged first130 C bytes,
original185-byte extent, original callee references and all old matches agree.
No raw encoding, padding, copied instruction blob, new type/storage/address/profile
or lost layout assertion is used. The existing EOF frame assertion additionally checks the original four-byte
pointers/words,item sub_data offset16 and seven-pointer cheat table. A separate
new typedef shifted private constant names and reused an old name for a different
literal. That intermediate form is rejected;folding every new constraint into
the existing assertion retains all checks and the established private bindings. Experimental C variants that changed the private
notification name are rejected; no address correspondence is changed.

The full comparison records782 matches,304 different,zero blocked and44 unreviewed,
with186060 unique matched bytes,up185. All781 earlier matches remain intact.
The preservation audit finds exactly one changed function/reference tuple among
1089 complete bodies. The other1088 tuples,464 non-code sections,all public/COMMON
definitions,119 other complete owners,all688 canonical zero labels,headers,types,
qualifiers,earlier assertions,profiles,correspondences and original ranges agree.
Historical matching/verification rows remain append-only; only this root's note
and the menu state append are intentional tracking metadata changes.

A fresh pinned-LINK diagnostic retains120 code owners,three numeric producers,
four metadata objects and114 original imports,with no unresolved/duplicate symbols.
Independent object/private-binding checks verify all1089 linked bodies. All earlier
normalized code groups and all688 relative zero-label placements remain checked.
The existing native suite passes262512 cases,20842662 checks and61 terminal
fault processes without substituted production helpers.

The added native observer runs the actual cheat updater,input matcher and sound
routine against controlled live globals. It covers128 combinations of seven
flags,including noncanonical high-bit values;all seven cheat strings and a two-code
input where the first match clears the queue;and64 hardware-traced caller-state
mutation cases. Its200 cases perform8935 checks,952 real input entries,eight real
sound entries and256 live mutations. Item4 is cached before count publication;
the later count is reread;item5 is cached before decrement and ignores later
pointer replacement. Native ABI checks retain all four nonvolatile registers,
stack cleanup and clear DF. Three isolated no-access faults verify the exact
first-item pointer dereference,first widget store and second widget store PCs,
fault direction/address and earlier identity-map/count/first-widget publication.
No guard recovery or rollback is supplied. Sound uses the real disabled-audio
branch;playback and complete game acceptance are not claimed.

The284 repository tests,fidelity/provenance audits,synchronized authoritative
SQLite/SQL/inventory/function exports/both dashboards and the normal actual-index
rebuild gate accompany this batch. A subsequent fresh link/native/layout audit
uses the literal captured staged compiler outputs. Linking remains
linked_unverified. Original absolute placement,two identical clean builds,full
native game execution and exact executable equality remain unfinished.
