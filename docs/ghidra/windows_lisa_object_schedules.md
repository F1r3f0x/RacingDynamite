# Complete LISA spatial-object schedules

Initial placement is now covered by the [point particle review](windows_particle_integrator_2e860.md#two-frames-of-a-point-particle).

Creation and mesh replacement are covered by the [radius review](windows_lisa_dynamic_object.md#radius-rounding).

## Historical assembly review

Existing lisa owner,complete decomp/src/lisa3d.c. Baseline853bb32 has820
relocation-aware matches,285 differences,zero blockers and25 unreviewed candidates.
Target SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The existing complete extents remain constructor46D90/285,motion46EB0/125,
bucket update46F30/318 and mesh replacement47070/217,total945 bytes.

Identity-first discard-only Ghidra inspection is retained in
build/lisa-object-schedule-ghidra.log. Independent PE authentication checks all43
reads,343 complete root instructions,the real39-byte ftol callee and98 inventoried
direct transfers. Complete inventoried callers are read; indirect/uninventoried
call discovery is not claimed complete. Existing lifecycle,dynamic-object and
mesh-replacement documents establish the32-byte descriptor,42-byte object,12-byte
vertices,mesh prefix,seven argument slots and canonical physical state. No address,
code-range,header,capacity,storage,processor profile or comparison change is added.

## Compiler evidence and exceptions

Eight fresh complete-owner motion C trials vary signed division,guard structure
and parameter temporaries. Four radius trials vary coordinate-local volatility
in the constructor and mesh updater. Baseline radius producers have271/213 bytes
instead of285/217. Every trial retains all24 existing owner matches; none recovers
the native extents/schedules. Commands,whole sources,objects and strict reports
remain in build/lisa-object-move-C-trials and lisa-object-radius-C-trials.
Historical radius/x87 evidence is not reused as current success evidence.

Symbolic assembly exceptions retain private frames,live read/publication order,
signed division and x87 register/ftol state. Typed frame/argument views allocate
no runtime objects and assert every used offset,width,record size and frame size.
The constructor's12-byte and mesh updater's16-byte private areas each include one
original untouched DWORD; these describe actual SUB ESP operands,not extra padding.
The motion NOP at446F23 is an authenticated original instruction. No byte blobs,
original objects,synthetic instructions,padding,helper replacements,truncation or
normalization is used. All four full COMDATs agree with every original reference.

Constructor exhaustion tests the FFFFFFFF slot before consuming descriptor/mesh
arguments. Success advances the live cursor before publication. Mesh/auxiliary and
low WORD arguments retain their native reload/store order and alias feedback.
Descriptor back-reference and runtime zero are published at their original points.
Automatic radius starts at-1000 and retains the signed interpretation of wrapped
L1 sums,including rejection of INT_MIN/overflow witnesses. Its x87 reads Y,X,Z;
mesh replacement reads X,Z,Y. Both preserve the original squared-sum stack order,
FSQRT,real signed64 ftol conversion,low EAX comparison and final WORD truncation.
Nonpositive vertex counts preserve FC18. No clamping or ownership repair is added.

Motion tests runtime==1 before object access. Other states copy live parameter
WORDs and positions,perform signed truncating division by256,and prepend without
bounds checks. Runtime1 is published before the grid-head read. Bucket update
reads old coordinates before all bounds checks,accepts equality at world bounds,
and updates positions/parameters before checking registration. Same-cell cases
skip list changes. Other registered cases unlink head/interior nodes using the
original unchecked walk,then prepend. Missing-node/null/cycle faults are not
repaired; state is not silently changed. Ordered partial publication and original
fault-time registers/frames remain part of complete instruction equality.

## Validation scope

Whole-owner comparison has28 matches and71 differences. All24 prior LISA matches
remain. Compiler allocation changes43 other LISA bodies whose source statements
are unchanged; these remain different. Three raw-identical bodies rename scoped
targets. Full and literal actual-index audits preserve all820 prior matches,
467 runtime non-code contributions,public offsets,other sources,headers,existing
assertions,profiles,code order and metadata recipes. Database history is append-only.

New native observations execute all four real source routines and actual ftol,
with all1108 production bodies retained and independently linked-code verified.
202800 cases combine twelve masked x87 controls,two incoming stack depths and
both DF values. There are3840 constructor/mesh cases,48 exhausted-slot cases,
12288 motion cases and186624 bucket-update cases. Oracles check complete records,
descriptors,grid heads and predecessor links. Geometry includes exact0/5/13/17
radii,nonpositive counts,low-WORD arguments and signed overflow-filter rejection.
Motion includes negative coordinates that divide to zero and registration states.
Updates cover invalid and inclusive boundary positions,old negative coordinates,
same/cross cells,unregistered states,and head/second/third chain removal. The
provided16-cell fixture permits observing inclusive-boundary writes without
inferring an original allocation bound. Existing grid tests use the real heap.
No original-code fallback,callee/service model or production replacement is supplied.
No new fault-injection,unmasked FP,arbitrary mutation or alias-coverage claim is made.
The complete prior native suite is rerun against fresh objects.

Workflow completion,312 tests,fidelity,DB/export checks,staged rebuild and normal
commit hook remain required. Fresh production links retain121 code owners,four
numeric producers,five code-free metadata objects and114 imports. The eight-function
cleanup/grid/object/unlink/slot span can recover1450 relative bytes:1417 complete
function bytes and33 natural alignment bytes. Both dashboards derive from SQLite.
824 relocation-aware matches and194690 unique matched bytes are not exact image
equality. The281 remaining differences,25 unreviewed candidates,original absolute
layout,remaining metadata,two clean identical builds and native game acceptance
remain unfinished.
