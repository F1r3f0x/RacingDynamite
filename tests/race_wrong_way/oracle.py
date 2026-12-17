"""Private complete-function differential closure, with real original math/CRT."""
import json, struct
from itertools import product
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL, UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from port_oracle_vm import CachedOracleVM
from memory_digest import memory_digest
from table_init.contract import BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES, digest, words, row
from windows_tracking import load_target

RVA, SIZE = 0x3edf0, 311
SHA = 'e7d416e88ae8a30fb8c55c0a5a32dd5ad9e506b7309969bc93da6862467df290'
RAM, END, RACER, ALT_RACER, ROAD, ALT_ROAD = 0x770000, 0x79a000, 0x77494c, 0x78294c, 0x798100, 0x799100
BINDINGS = {'_g_pGameRacerStates':0x5daffc, '_g_pTrackRoadSequence':0x552f60, '_g_raceWrongWayAngles':0x47a888}
CALLS = {'_Math_WrapRange':0x446390, '__ftol':0x46950c}
def bits(v): return struct.unpack('<Q',struct.pack('<d',v))[0]
def pos(root,index,stride): return (root+(index*stride & 0xffffffff)) & 0xffffffff

class Oracle:
    def __init__(self, root):
        self.root = root
        self.target, raw = load_target(root)
        assert digest(raw) == self.target['sha256'].lower()
        p = pefile.PE(data=raw)
        assert p.OPTIONAL_HEADER.ImageBase == BASE and digest(p.get_data(RVA,SIZE)) == SHA
        self.image, self.image_size = p.get_memory_mapped_image(), p.OPTIONAL_HEADER.SizeOfImage
        assert p.get_data(0x7a888,32) == struct.pack('<4d',1.5707963267949,6.2831853071796,2.0943951023932,4.1887902047864)
        self._vms = {}
        ram_buf = bytearray(b'\xa5' * (END - RAM))
        for rb, alternate in [(RACER, False), (ALT_RACER, True)]:
            for j in [-1, 0, 1]:
                at = pos(rb, j, 18508)
                if RAM <= at and at + 18508 <= END:
                    struct.pack_into('<Q', ram_buf, at + 0xf8 - RAM, bits(0 if alternate else 3))
                    struct.pack_into('<I', ram_buf, at + 0x364 - RAM, 0)
                    struct.pack_into('<I', ram_buf, at + 0x580 - RAM, 200 if alternate else 10)
        for rb in [ROAD, ALT_ROAD]:
            for j in [-2, -1, 0, 1, 2]:
                at = pos(rb, j, 24)
                if RAM <= at and at + 24 <= END:
                    struct.pack_into('<Q', ram_buf, at + 4 - RAM, bits(1.5707963267949))
                    struct.pack_into('<Q', ram_buf, at + 16 - RAM, bits(1.5707963267949))
        self._ram_init = bytes(ram_buf)
        img_buf = bytearray(self.image)
        struct.pack_into('<I', img_buf, 0x5daffc - BASE, RACER)
        struct.pack_into('<I', img_buf, 0x552f60 - BASE, ROAD)
        self._img_init = bytes(img_buf)
    def _get_vm(self, body):
        vm = self._vms.get(body)
        if vm is None:
            regions = [(BASE, self._img_init, UC_PROT_ALL), (RAM, self._ram_init, UC_PROT_ALL), (STACK & ~4095, bytes(4096), UC_PROT_ALL)]
            if body is not None:
                regions.append((CANDIDATE, body.ljust(4096, b'\x00'), UC_PROT_ALL))
            vm = CachedOracleVM(
                regions,
                readonly_pages=(0x47a000,),
                read_hook_ranges=((RAM, END - 1), (0x5daffc, 0x5dafff), (0x552f60, 0x552f63), (0x47a888, 0x47a8a7), (0x47ada8, 0x47adaf)),
                code_hook_addrs=((CALLS['_Math_WrapRange'], CALLS['_Math_WrapRange'] + 112), CALLS['__ftol']),
            )
            vm.add_hasher(RAM, self._ram_init)
            vm.add_hasher(BASE, self._img_init)
            if len(self._vms) < 4:
                self._vms[body] = vm
        return vm
    def linked_body(self, raw):
        return bind_body(Coff(raw).function('_Race_UpdateWrongWayWarning'), CANDIDATE, CALLS, BINDINGS)
    def capture(self, body, case):
        if 'mode' in case or 'racer_root' in case or 'road_root' in case:
            return self._capture_fresh(body, case)
        vm = self._get_vm(body); vm.reset(); e = vm.uc
        index = case.get('index', 0)
        if any(k in case for k in ('heading', 'alt_heading', 'segment', 'timer', 'alt_timer')):
            for rb, alternate in [(RACER, False), (ALT_RACER, True)]:
                hkey = 'alt_heading' if alternate else 'heading'
                tkey = 'alt_timer' if alternate else 'timer'
                for j in [-1, 0, 1]:
                    at = pos(rb, j, 18508)
                    if RAM <= at and at + 18508 <= END:
                        if hkey in case: vm.write(at + 0xf8, struct.pack('<Q', case[hkey]))
                        if 'segment' in case: vm.write(at + 0x364, words(case['segment']))
                        if tkey in case: vm.write(at + 0x580, words(case[tkey]))
        if 'track' in case or 'reverse' in case:
            for rb in [ROAD, ALT_ROAD]:
                for j in [-2, -1, 0, 1, 2]:
                    at = pos(rb, j, 24)
                    if RAM <= at and at + 24 <= END:
                        if 'track' in case: vm.write(at + 4, struct.pack('<Q', case['track']))
                        if 'reverse' in case: vm.write(at + 16, struct.pack('<Q', case['reverse']))
        delta = case.get('delta', bits(1)); args = (index, delta & 0xffffffff, delta >> 32)
        vm.write(STACK, words(STOP, *args)); e.reg_write(UC_X86_REG_ESP, STACK); e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        depth = case.get('depth', 0); e.reg_write(UC_X86_REG_FPCW, case.get('cw', 0x37f))
        for i in range(depth): e.reg_write(UC_X86_REG_FP7 - i, (0xc000000000000000, 0x3fff + i))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff >> (2 * depth)); e.reg_write(UC_X86_REG_FPSW, ((8 - depth) % 8) << 11 | case.get('sticky', 0))
        for reg, value in zip(PRESERVED, VALUES): e.reg_write(reg, value)
        trace = []; faults = []; wrap_calls = 0; helper_steps = 0; bounded = False
        def shared(a, size):
            return RAM <= a < END or any(lo <= a < lo + n for lo, n in [(0x5daffc, 4), (0x552f60, 4), (0x47a888, 32), (0x47ada8, 8)])
        def access(uc, kind, a, size, value, op):
            if not shared(a, size): return
            if op == 'r': value = int.from_bytes(uc.mem_read(a, size), 'little')
            trace.append((op, a, size, value & ((1 << (8 * size)) - 1)))
        def call(uc, address, size, data):
            nonlocal wrap_calls, helper_steps, bounded
            if CALLS['_Math_WrapRange'] <= address < CALLS['_Math_WrapRange'] + 113:
                if helper_steps == 20000:
                    bounded = True; uc.emu_stop(); return
                helper_steps += 1
            if address == CALLS['_Math_WrapRange']:
                sp = uc.reg_read(UC_X86_REG_ESP)
                trace.append(('wrap', bytes(uc.mem_read(sp + 4, 16)).hex()))
                wrap_calls += 1
            elif address == CALLS['__ftol']:
                top = (uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
                trace.append(('convert', uc.reg_read(UC_X86_REG_FP0 + top)))
        def fault(uc, kind, address, size, value, data): faults.append((kind, address, size)); return False
        vm.on_mem = access; vm.on_code = call; vm.on_invalid = fault
        try:
            try: e.emu_start(BASE + RVA if body is None else CANDIDATE, STOP, count=2000000)
            except UcError:
                if not faults: raise
        finally:
            vm.on_mem = vm.on_code = vm.on_invalid = None
        returned = not faults and e.reg_read(UC_X86_REG_EIP) == STOP
        assert returned or faults or bounded, 'Unrecognized loop exhausted the safety cap'
        bound = None
        if bounded:
            tag = e.reg_read(UC_X86_REG_FPTAG)
            bound = dict(helper='_Math_WrapRange', instructions=helper_steps, calls=wrap_calls,
                offset=e.reg_read(UC_X86_REG_EIP) - CALLS['_Math_WrapRange'],
                fp=[e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW), tag,
                    [(i, e.reg_read(UC_X86_REG_FP0 + i)) for i in range(8) if (tag >> (2 * i)) & 3 != 3]])
            assert 0 <= bound['offset'] < 113 and helper_steps == 20000
        if returned:
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4 and e.mem_read(STACK, 16) == words(STOP, *args)
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES and not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
        fp = [e.reg_read(UC_X86_REG_FPCW)]
        if returned: fp += [e.reg_read(UC_X86_REG_FPSW) & 0x383f, e.reg_read(UC_X86_REG_FPTAG), [e.reg_read(UC_X86_REG_FP7 - i) for i in range(depth)]]
        return dict(final=dict(outcome='returned' if returned else 'fault' if faults else 'bounded', faults=faults, bounded_helper=bound,
            memory=vm.region_digest(RAM), shared_image=vm.region_digest(BASE), fp=fp), accesses=trace)
    def _capture_fresh(self, body, case):
        e = Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
        e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
        e.mem_map(STACK&~4095,4096)
        index=case.get('index',0);rr=case.get('racer_root',RACER);road=case.get('road_root',ROAD)
        for rb,alternate in [(rr,False),(ALT_RACER,True)]:
            for j in [-1,0,1]:
                at=pos(rb,j,18508)
                if RAM <= at and at+18508 <= END:
                    e.mem_write(at+0xf8,struct.pack('<Q',case.get('alt_heading' if alternate else 'heading',bits(0 if alternate else 3))))
                    e.mem_write(at+0x364,words(case.get('segment',0)))
                    e.mem_write(at+0x580,words(case.get('alt_timer' if alternate else 'timer',200 if alternate else 10)))
        for rb in [road,ALT_ROAD]:
            for j in [-2,-1,0,1,2]:
                at=pos(rb,j,24)
                if RAM <= at and at+24 <= END:
                    e.mem_write(at+4,struct.pack('<Q',case.get('track',bits(1.5707963267949))))
                    e.mem_write(at+16,struct.pack('<Q',case.get('reverse',bits(1.5707963267949))))
        e.mem_write(0x5daffc,words(rr));e.mem_write(0x552f60,words(road))
        e.mem_protect(0x47a000,4096,UC_PROT_READ)
        if case.get('mode')=='readonly-racer':e.mem_protect(pos(rr,index,18508)&~4095,4096,UC_PROT_READ)
        delta=case.get('delta',bits(1));args=(index,delta&0xffffffff,delta>>32)
        e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        depth=case.get('depth',0);e.reg_write(UC_X86_REG_FPCW,case.get('cw',0x37f))
        for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
        e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|case.get('sticky',0))
        for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
        if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
        trace=[];faults=[];wrap_calls=0;helper_steps=0;bounded=False
        def shared(a,size):
            return RAM<=a<END or any(lo<=a<lo+n for lo,n in [(0x5daffc,4),(0x552f60,4),(0x47a888,32),(0x47ada8,8)])
        def access(uc,kind,a,size,value,op):
            if not shared(a,size):return
            if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
            trace.append((op,a,size,value&((1<<(8*size))-1)))
            if op=='w' and a==pos(rr,index,18508)+0x580 and case.get('mode')=='redirect-after-timer':
                uc.mem_write(0x5daffc,words(ALT_RACER))
        def call(uc,address,size,data):
            nonlocal wrap_calls,helper_steps,bounded
            if CALLS['_Math_WrapRange'] <= address < CALLS['_Math_WrapRange']+113:
                if helper_steps == 20000:
                    bounded=True;uc.emu_stop();return
                helper_steps+=1
            if address==CALLS['_Math_WrapRange']:
                sp=uc.reg_read(UC_X86_REG_ESP)
                trace.append(('wrap',bytes(uc.mem_read(sp+4,16)).hex()))
                wrap_calls+=1
                if wrap_calls==1 and case.get('mode')=='redirect-after-wrap':
                    uc.mem_write(0x5daffc,words(ALT_RACER));uc.mem_write(0x552f60,words(ALT_ROAD))
            elif address==CALLS['__ftol']:
                top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
                trace.append(('convert',uc.reg_read(UC_X86_REG_FP0+top)))
        def fault(uc,kind,address,size,value,data):faults.append((kind,address,size));return False
        e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w')
        e.hook_add(UC_HOOK_CODE,call);e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=2000000)
        except UcError:
            if not faults:raise
        returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP
        assert returned or faults or bounded, 'Unrecognized loop exhausted the safety cap'
        bound=None
        if bounded:
            tag=e.reg_read(UC_X86_REG_FPTAG)
            bound=dict(helper='_Math_WrapRange',instructions=helper_steps,calls=wrap_calls,
                offset=e.reg_read(UC_X86_REG_EIP)-CALLS['_Math_WrapRange'],
                fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW),tag,
                    [(i,e.reg_read(UC_X86_REG_FP0+i)) for i in range(8) if (tag>>(2*i))&3 != 3]])
            assert 0 <= bound['offset'] < 113 and helper_steps==20000
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,16)==words(STOP,*args)
            assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
        fp=[e.reg_read(UC_X86_REG_FPCW)]
        if returned:fp += [e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]]
        return dict(final=dict(outcome='returned' if returned else 'fault' if faults else 'bounded',faults=faults,bounded_helper=bound,
            memory=memory_digest(e, RAM, END-RAM),shared_image=memory_digest(e, BASE, self.image_size),fp=fp),accesses=trace)
    def base_cases(self):
        special=[bits(0),bits(-0.),bits(1),bits(-1),bits(.1),bits(-.1),bits(float('inf')),bits(-float('inf')),0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000043,0xfff0000000000043,1,0x8000000000000001,bits(2147483648.),bits(4294967295.9),0x7fefffffffffffff]
        cases=[dict(timer=t,delta=d) for t,d in product([-0x80000000,-1,0,1,119,120,121,0x7fffffff],special)]
        cases += [dict(heading=bits(0),timer=t,delta=d) for t,d in product([-1,0,1,120],special)]
        for value in [2.0943951023932,4.1887902047864]:
            for x,t in product([bits(value)-1,bits(value),bits(value)+1],[-1,0,1,120]):cases.append(dict(heading=x,timer=t,delta=bits(.5)))
        for k,x in product(['track','reverse','heading'],special):
            if x in [bits(float('inf')),bits(-float('inf')),0x7fefffffffffffff]:continue
            cases.append({k:x,'segment':-1 if k=='reverse' else 0})
        cases += [dict(segment=s) for s in [-0x80000000,-2,-1,0,1,2,0x40000000]]
        cases += [dict(track=bits(t),heading=bits(h)) for t,h in [(0,-1),(-10,15),(20,-12),(100,110),(-100,-110)]]
        seen=set();out=[]
        for c in cases:
            s=json.dumps(c,sort_keys=True)
            if s not in seen:seen.add(s);out.append(c)
        return out
    def cases(self):
        controls=[0x7f|pc|rc<<10 for pc,rc in product([0,0x200,0x300],range(4))]
        out=[dict(c,cw=cw,depth=d) for c,cw,d in product(self.base_cases(),controls,[0,2])]
        out += [dict(index=i,cw=cw) for i,cw in product([-1,1,0x40000000,0x80000000],controls)]
        for cw in controls:
            out += [dict(mode=m,cw=cw,timer=119,delta=bits(2)) for m in ['redirect-after-wrap','redirect-after-timer','readonly-racer']]
            out += [dict(racer_root=r,cw=cw) for r in [0,END-0x364]]
            out += [dict(road_root=r,cw=cw) for r in [0,END-8]]
            out += [dict(heading=bits(float('inf')),cw=cw),dict(track=bits(-float('inf')),cw=cw)]
        out += [dict(sticky=s,depth=d) for s,d in product([1,4,0x20,0x3f],[0,2])]
        return out

    def compare(self,variants):
        return [row(str(i)+":"+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(code,c) for n,code in variants.items()}) for i,c in enumerate(self.cases())]
