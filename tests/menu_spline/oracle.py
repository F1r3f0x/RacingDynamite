"""Complete Windows spline helpers: ordered state, faults, aliases and ABI."""
import json, random, struct
from itertools import product
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES, digest, words
from windows_tracking import load_target

RAM, END = 0x770000, 0x7a0000
MODEL, TRI, VERT, WORLD = 0x770100, 0x771000, 0x774000, 0x776000
MODEL2, TRI2, VERT2, WORLD2 = 0x770200, 0x777000, 0x77a000, 0x77c000
TABLE, TABLEB, ROWS, ROWSB, FLAGS, ROAD = 0x780800, 0x781800, 0x787000, 0x78b000, 0x790800, 0x795000
FIRST, LAST = -128, 240
FCOUNT, FOUT, FCURSOR = 0x63a020, 0x639b40, 0x639b28
MCOUNT, MOUT, MCURSOR = 0x639c14, 0x639f50, 0x639f40
AVGX, AVGZ = 0x639c10, 0x639c18
COUNT, RESULT, TRACK = 0x5287f8, 0x63a150, 0x552fc4

def at(base, index, stride): return (base + (index * stride & 0xffffffff)) & 0xffffffff

class Oracle:
    def __init__(self, root, rva):
        self.root, self.rva = root, rva
        specs = {
            0x15ee0: dict(symbol='Menu_ComputeTrackCentroid',bytes=447,sha256='b8105e434db67f8c83926d4afea969a5cc079b9de20ef50deb8222a403798e74',bindings={'_g_FilteredTrianglesCursor':0x639b28,'_g_FilteredTriangles':0x639b40,'_g_pTrackModelHeader':0x639b24,'_g_NumFilteredTriangles':0x63a020,'_g_pTrackTriangles':0x63a164,'_g_NumMatchedVertices':0x639c14,'_g_MatchedVerticesCursor':0x639f40,'_g_MatchedVertices':0x639f50,'_g_AverageTrackPositionX':0x639c10,'_g_AverageTrackPositionZ':0x639c18,'_g_pTrackWorldCoords':0x639b2c,'_g_pTrackVertexCoords':0x639b20}),
            0x160b0: dict(symbol='Menu_FindTrackSplineNode',bytes=267,sha256='cc23f4c1bd3bdb49fdb16f24eb23daf210e961558b62ffa352241d2108dd2437',bindings={'_g_TrackSplineCount':0x5287f8,'_g_pTrackSplinePointers':0x63a024,'_g_pTrackSplinePointersB':0x63a158,'_g_CurrentTrackIndex':0x552fc4,'_g_SplineResultSection':0x63a150,'_g_pTrackRoadSequence':0x552f60,'_g_SplineResultRail':0x63a152,'_g_SplineResultNodeId':0x63a154})}
        self.spec=specs[rva];self.bindings=self.spec['bindings']
        self.target,raw=load_target(root)
        assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(rva,self.spec['bytes'])) == self.spec['sha256']
        self.image, self.size = pe.get_memory_mapped_image(), pe.OPTIONAL_HEADER.SizeOfImage

    def linked_body(self, raw):
        return bind_body(Coff(raw).function('_'+self.spec['symbol']), CANDIDATE, {}, self.bindings)

    def mapped(self, body, args, case):
        e = Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
        e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
        e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,*args))
        e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
        depth=case.get('depth',0);cw=case.get('cw',0x37f)
        e.reg_write(UC_X86_REG_FPCW,cw)
        for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
        e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth))
        e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|case.get('sticky',0))
        if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
        return e

    def capture(self,body,case):
        args=case.get('args',()) if self.rva==0x160b0 else ()
        e=self.mapped(body,args,case)
        if self.rva==0x160b0:self.lookup_setup(e,case)
        else:self.centroid_setup(e,case)
        before_fp=self.fp(e,case)
        trace=[];faults=[];bounded=False;iterations=0;fired=set()
        def shared(a):return RAM<=a<END or BASE<=a<BASE+self.size
        def access(uc,kind,a,size,value,op):
            nonlocal bounded,iterations
            if not shared(a):return
            if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
            trace.append((op,a,size,value&((1<<(8*size))-1)))
            # Count identical observable loop entry events, never whole-body instructions.
            if self.rva==0x160b0 and op=='r' and a==0x63a158:
                iterations+=1
                if iterations==128:
                    bounded=True;uc.emu_stop();return
            self.inject(uc,case,op,a,size,value,trace,fired)
        def fault(uc,kind,a,size,value,data):faults.append((kind,a,size));return False
        e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w')
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(BASE+self.rva if body is None else CANDIDATE,STOP,count=2000000)
        except UcError:
            if not faults:raise
        returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP
        assert returned or faults or bounded, ('unrecognized safety-cap exhaustion',case)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4
            assert e.mem_read(STACK,4+4*len(args))==words(STOP,*args)
            assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
            assert self.fp(e,case)==before_fp
        final=dict(outcome='returned' if returned else 'fault' if faults else 'bounded',faults=faults,
            ram=memory_digest(e, RAM, END-RAM),image=memory_digest(e, BASE, self.size),
            fp=self.fp(e,case),bounded_iterations=iterations if bounded else None)
        if self.rva==0x160b0:final['results']=bytes(e.mem_read(RESULT,6)).hex()
        else:final['outputs']=[int.from_bytes(e.mem_read(a,4),'little') for a in (FCOUNT,MCOUNT,AVGX,AVGZ,FCURSOR,MCURSOR)]
        return dict(final=final,accesses=trace)

    def fp(self,e,c):
        return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW),e.reg_read(UC_X86_REG_FPTAG),
            [e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]

    def lookup_setup(self,e,c):
        e.mem_write(COUNT,words(c.get('count',4)))
        e.mem_write(TRACK,words(c.get('track',1)))
        e.mem_write(0x63a024,words(c.get('table',TABLE)))
        e.mem_write(0x63a158,words(c.get('table_b',TABLEB)))
        e.mem_write(0x552f60,words(c.get('road',ROAD)))
        e.mem_write(RESULT,b'\x41\x42\x43\x44\x45\x46')
        for i in range(FIRST,LAST+1):
            off=i-FIRST;row=ROWS+off*32+12;rowb=ROWSB+off*32+12
            e.mem_write(at(TABLE,i,4),words(row));e.mem_write(at(TABLEB,i,4),words(rowb))
            for rail in range(-3,5):
                p=FLAGS+off*8+rail+3
                e.mem_write(row+rail*4,words(p));e.mem_write(rowb+rail*4,words(p))
                e.mem_write(p,b'\x00')
            e.mem_write(at(ROAD,i,24),words(0x12340000+(i&65535),0x11112222,0x33334444,0xabcde000+(i&65535),0x55556666,0x77778888))
        for i,r in c.get('missing',[]):
            if FIRST<=i<=LAST:e.mem_write(ROWS+(i-FIRST)*32+12+r*4,words(0))
        for i,r,v in c.get('flags',[]):
            if FIRST<=i<=LAST:e.mem_write(FLAGS+(i-FIRST)*8+r+3,bytes([v]))
        for i,r in c.get('null_candidate',[]):
            e.mem_write(ROWSB+(i-FIRST)*32+12+r*4,words(0))
        if c.get('mode')=='readonly-results':e.mem_protect(RESULT&~4095,4096,UC_PROT_READ)

    def centroid_setup(self,e,c):
        n=c.get('vertices',6);triangles=c.get('triangles',[(0,0,1,2),(0,2,3,4)])
        for model,tr,ve,wo,alternate in [(MODEL,TRI,VERT,WORLD,False),(MODEL2,TRI2,VERT2,WORLD2,True)]:
            e.mem_write(model,words(c.get('alt_vertices',n) if alternate else n,c.get('alt_triangle_count',c.get('triangle_count',len(triangles))) if alternate else c.get('triangle_count',len(triangles))))
            for i,vals in enumerate(triangles):e.mem_write(tr+i*44,words(*vals)+b'\x66'*28)
            for i in range(min(max(n,0),200)):
                coords=c.get('coords',[])
                x,z=coords[i%len(coords)] if coords else (i*13-20,i*-19+15)
                if alternate:x,z=x+300,z-700
                e.mem_write(ve+i*12,words(x,0xfedcba98,z))
            wx,wz=c.get('world',(17,-29))
            if alternate:wx,wz=701,-1301
            e.mem_write(wo,words(wx,0x5511,wz))
        for a,v in [(0x639b24,c.get('model',MODEL)),(0x63a164,c.get('tri_root',TRI)),(0x639b20,c.get('vert_root',VERT)),(0x639b2c,c.get('world_root',WORLD))]:e.mem_write(a,words(v))
        e.mem_write(FOUT,b'\xcc'*200);e.mem_write(MOUT,b'\xdd'*200)
        for a,v in [(FCOUNT,0x10203040),(MCOUNT,0x50607080),(FCURSOR,0x99887766),(MCURSOR,0x33221100),(AVGX,0x11111111),(AVGZ,0x22222222)]:e.mem_write(a,words(v))
        if c.get('mode')=='readonly-filter':e.mem_protect(FOUT&~4095,4096,UC_PROT_READ)
        if c.get('mode')=='readonly-vertices':e.mem_protect(VERT,4096,UC_PROT_READ)

    def inject(self,e,c,op,a,size,value,trace,fired):
        mode=c.get('mode','')
        def change(key,address,raw):
            if key in fired:return
            fired.add(key);e.mem_write(address,raw);trace.append(('inject',key,address,raw.hex()))
        if self.rva==0x160b0:
            if op=='w' and a==RESULT:
                if mode=='redirect-road':change(mode,0x552f60,words(ROAD+24))
                if mode=='corrupt-road':change(mode,0x552f60,words(END))
            if op=='r' and a==COUNT and size==4 and c['args'][0]&0x8000:
                if mode=='change-low-count':change(mode,COUNT,words(2))
            if op=='r' and a==0x63a158:
                if mode=='change-primary-root':change(mode,0x63a024,words(TABLE+4))
            return
        if op=='w' and a==FOUT:
            if mode=='redirect-filter-cursor':change(mode,FCURSOR,words(FOUT+16))
            if mode=='alias-filter-cursor':change(mode,FCURSOR,words(FCOUNT))
            if mode=='redirect-tri-root':change(mode,0x63a164,words(TRI2))
            if mode=='shorten-triangles':change(mode,MODEL+4,words(1))
            if mode=='replace-model':change(mode,0x639b24,words(MODEL2))
        if op=='w' and a==MOUT:
            if mode=='redirect-matched-cursor':change(mode,MCURSOR,words(MOUT+8))
            if mode=='alias-matched-cursor':change(mode,MCURSOR,words(AVGX))
            if mode=='shorten-vertices':change(mode,MODEL,words(1))
        if op=='w' and a==AVGX and value!=0:
            if mode=='redirect-world':change(mode,0x639b2c,words(WORLD2))
            if mode=='redirect-vertices':change(mode,0x639b20,words(VERT2))
            if mode=='fresh-divisor':change(mode,MCOUNT,words(2))
            if mode=='zero-divisor':change(mode,MCOUNT,words(0))
        if op=='w' and a==AVGZ and value==0:
            if mode=='clear-matches-after-reset':change(mode,MCOUNT,words(0))

    def cases(self):
        return self.lookup_cases() if self.rva==0x160b0 else self.centroid_cases()

    def lookup_cases(self):
        cases=[]
        for n,s,r,d in product([1,2,4,0,-1,0x10004,0x8000,0x10000],[0,1,-1,3,4,7,0x7fff,0x8000,0xffff],[0,1],[1,-1]):
            cases.append(dict(count=n,args=(s&0xffffffff,r,d&0xffffffff)))
        # Branches force stepping with a finite acceptable node beyond the blocked one.
        for s,r,d,reason in product([0,1,3],[0,1],[1,-1],['flag','toggle','previous']):
            c=dict(args=(s,r,d&0xffffffff))
            if reason=='flag':c['flags']=[(s,r,255)]
            elif reason=='toggle':c['missing']=[(s,r)]
            else:c['missing']=[(s,1)]
            cases.append(c)
        for track,s,d in product([0,1,-1],[170,171,172,173,174],[1,-1]):cases.append(dict(count=200,track=track,args=(s,0,d&0xffffffff)))
        for rail in [-32768,-4,-3,-1,2,4,32767,0x12340001]:cases.append(dict(args=(1,rail&0xffffffff,1)))
        for mode in ['redirect-road','corrupt-road','change-primary-root','readonly-results']:
            cases.append(dict(args=(1,0,1),missing=[(1,1)],mode=mode))
        cases.append(dict(args=(0xffff,0,1),mode='change-low-count'))
        for k in ['table','table_b','road']:
            for v in [0,END,END-4]:cases.append(dict(args=(1,0,1),**{k:v}))
        cases += [dict(args=(1,0,1),null_candidate=[(1,0)]),dict(args=(1,0,0),flags=[(1,0,1)]),dict(args=(0,0,1),count=1,flags=[(0,0,1)])]
        cases += [dict(args=(0x76540001,0x98760000,0xabcd0001),depth=d,cw=cw,sticky=0x21) for d,cw in product([0,2],[0x37f,0x27f,0xf7f])]
        return cases

    def centroid_cases(self):
        cases=[]
        for n,t in product([-1,0,1,2,3,6,55],[-1,0,1,2]):cases.append(dict(vertices=n,triangle_count=t))
        for kind in range(0,44):cases.append(dict(triangles=[((kind<<16)|0xface,0,1,2)]))
        for indices in [(0,0,0),(0,0,1),(0,1,2),(-1,1,2),(0x7fffffff,1,2)]:
            for repeats in [1,2,3]:cases.append(dict(triangles=[(0,*indices)]*repeats))
        cases += [dict(triangles=[(0,i*3,i*3+1,i*3+2) for i in range(n)],vertices=180) for n in [16,17,49,50,51,75]]
        edges=[(0,0),(-1,-1),(0x7fffffff,1),(-0x80000000,-1),(0x78000000,0x70000000),(-26001,-25599)]
        for coord,world in product(edges,edges):cases.append(dict(coords=[coord],world=world))
        modes=['redirect-filter-cursor','redirect-tri-root','shorten-triangles','replace-model','redirect-matched-cursor','shorten-vertices','redirect-world','redirect-vertices','fresh-divisor','zero-divisor','clear-matches-after-reset','readonly-filter','readonly-vertices']
        cases += [dict(mode=m) for m in modes]
        for k in ['model','tri_root','vert_root','world_root']:
            for v in [0,END,END-4]:cases.append({k:v})
        cases += [dict(mode='replace-model',alt_vertices=2,alt_triangle_count=1),dict(mode='alias-filter-cursor'),dict(mode='alias-matched-cursor')]
        cases += [{key:value} for key,values in [('model',[FOUT,AVGX]),('tri_root',[FOUT,MOUT]),('vert_root',[FOUT,MOUT]),('world_root',[AVGX,FOUT,MOUT])] for value in values]
        cases += [dict(vert_root=END,world_root=0),dict(vert_root=0,world_root=END)]
        rng=random.Random(0x15ee0)
        for i in range(60):
            n=rng.randrange(1,30);tris=[(rng.randrange(50)<<16,*[rng.randrange(-1,n+1) for _ in range(3)]) for _ in range(rng.randrange(1,20))]
            cases.append(dict(vertices=n,triangles=tris,world=(rng.randrange(-2**31,2**31),rng.randrange(-2**31,2**31)),coords=[(rng.randrange(-2**31,2**31),rng.randrange(-2**31,2**31)) for _ in range(n)]))
        cases += [dict(depth=d,cw=cw,sticky=0x21) for d,cw in product([0,2],[0x37f,0x27f,0xf7f])]
        return cases

    def compare(self,variants):
        from table_init.contract import row
        return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(body,c) for n,body in variants.items()}) for i,c in enumerate(self.cases())]
