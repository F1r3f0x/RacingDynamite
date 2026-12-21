"""Complete car-draw comparison with original FTOL and controlled callees."""
import json,struct,math
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from port_oracle_vm import CachedOracleVM
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from windows_tracking import load_target

RVA,SIZE,SHA=0xc5a0,370,'b01a86f592280414a196c8b82ae98eb8a7cf6fd48a402f9dab906de38867861e'
RAM,END=0x770000,0x7a0000
PLACEMENTS,MODELS,ALT_MODELS,OBJECTS,CAMERA,ALT_CAMERA,VISIBLE,ALT_VISIBLE,COMMANDS,LOOKUP,FRAME=0x770100,0x771000,0x772000,0x773000,0x775000,0x776000,0x777000,0x777100,0x778000,0x779000,0x780000
CTX,COEFFICIENTS,RESOLUTIONS=0x498730,0x479288,0x47dc30
CAMERA_ROOT,MODEL_ROOT,VISIBLE_ROOT=0x4be818,0x4be570,0x63c5cc
CALLS={'__ftol':0x46950c,'_Lisa_UpdateObjectSpatialGrid':0x446f30,'_Lisa_RenderScene':0x4466d0,'_Menu_ExecuteRasterCommands':0x40c720}
def bits(x):return struct.unpack('<Q',struct.pack('<d',x))[0]
def at(base,index,stride):return (base+index*stride)&0xffffffff

class Oracle:
    def __init__(self,root):
        self.root=root;self.target,raw=load_target(root)
        assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
        pe=pefile.PE(data=raw);assert pe.OPTIONAL_HEADER.ImageBase==BASE and digest(pe.get_data(RVA,SIZE))==SHA
        self.image,self.size=pe.get_memory_mapped_image(),pe.OPTIONAL_HEADER.SizeOfImage
        self.bindings={'_g_menuCarPlacementsBuffer': 4974084, '_g_lisaDrawCommands': 6538684, '_g_menuRasterContext': 4818736, '_g_menuResolutionMode': 4974384, '_g_menuStartupTables': 4709424, '_g_menuFrameBuffer': 4974656, '_g_menuShadeTablePtr': 4974096, '_g_menuCarCameraCoefficients': 4690568, '_g_menuCameraObject': 4974616, '_g_menuModelObjects': 4973936, '_g_lisaVisibleObjects': 6538700, '_g_lisaRasterClipRightBound': 4835892}
        assert pe.get_data(COEFFICIENTS-BASE,24)==struct.pack('<3d',240.,1000.,-460.)
        self._vms={}
        ram_buf=bytearray(b'\xa5'*(END-RAM))
        for i,n in enumerate(range(100,111)):
            struct.pack_into('<5I',ram_buf,PLACEMENTS+i*20-RAM,0x11223344,0x55667788,n,0x8899aabb,0xccddeeff)
        for root,alt in [(MODELS,False),(ALT_MODELS,True)]:
            angle=-7199 if alt else 3590
            for i in range(11):
                struct.pack_into('<8I',ram_buf,root+i*32-RAM,OBJECTS+i*64,10+i,5,20+i,33,angle&0xffffffff,44,0)
        for root in [CAMERA,ALT_CAMERA]:
            struct.pack_into('<3d',ram_buf,root-RAM,123.25,9999.,8888.)
            struct.pack_into('<I',ram_buf,root+0x60-RAM,0x12345678)
        struct.pack_into('<4I',ram_buf,COMMANDS-RAM,0,0x22222222,0x33333333,0x44444444)
        self._ram_init=bytes(ram_buf)
        img_buf=bytearray(self.image)
        struct.pack_into('<8I',img_buf,CTX-BASE,*([0xcccccccc]*8))
        for a,v in [(0x4be604,PLACEMENTS),(0x63c5bc,COMMANDS),(0x4be730,0),(0x4be840,FRAME),(0x4be610,LOOKUP),(CAMERA_ROOT,CAMERA),(MODEL_ROOT,MODELS),(VISIBLE_ROOT,VISIBLE),(0x49ca34,0xaabbccdd)]:
            struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
        self._img_init=bytes(img_buf)
    def _get_vm(self,body):
        vm=self._vms.get(body)
        if vm is None:
            regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
            if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
            vm=CachedOracleVM(regions,readonly_pages=(COEFFICIENTS&~4095,),
                              read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                              code_hook_addrs=tuple(CALLS.values()))
            vm.add_hasher(RAM,self._ram_init);vm.add_hasher(BASE,self._img_init)
            if len(self._vms)<4:self._vms[body]=vm
        return vm
    def linked_body(self,raw):return bind_body(Coff(raw).function('_Menu_DrawCarModel'),CANDIDATE,CALLS,self.bindings)
    def fp(self,e,c):
        return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
    def capture(self,body,c):
        if 'mode' in c:return self._capture_fresh(body,c)
        vm=self._get_vm(body)
        dims_addr=at(RESOLUTIONS,c.get('mode_index',0),8) if 'dims' in c else None
        if dims_addr is not None and not vm.is_writable_span(dims_addr,8):return self._capture_fresh(body,c)
        vm.reset();e=vm.uc
        distance=c.get('distance',bits(1.01));args=(c.get('car',100),c.get('delta',15),distance&0xffffffff,distance>>32,c.get('cx',78),c.get('cy',158))
        vm.write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,val in zip(PRESERVED,VALUES):e.reg_write(reg,val)
        e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f));depth=c.get('depth',0)
        for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
        e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
        if 'ids' in c:
            for i,n in enumerate(c['ids']):vm.write(PLACEMENTS+i*20,words(0x11223344,0x55667788,n,0x8899aabb,0xccddeeff))
        if 'angle' in c:
            for i in range(11):vm.write(MODELS+i*32+20,words(c['angle']))
        if 'alt_angle' in c:
            for i in range(11):vm.write(ALT_MODELS+i*32+20,words(c['alt_angle']))
        for a,k in [(0x4be604,'placements'),(0x4be730,'mode_index'),(0x4be840,'frame'),(0x4be610,'lookup'),(CAMERA_ROOT,'camera'),(MODEL_ROOT,'models'),(VISIBLE_ROOT,'visible')]:
            if k in c:vm.write(a,words(c[k]))
        if dims_addr is not None:vm.write(dims_addr,words(*c['dims']))
        trace=[];faults=[];conversions=[]
        def access(uc,kind,a,size,value,op):
            if not (BASE<=a<BASE+self.size or RAM<=a<END):return
            if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
            trace.append((op,a,size,value&((1<<(8*size))-1)))
        def helper(uc,a,size,data):
            if a==CALLS['__ftol']:
                top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
                observation=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
                conversions.append(observation);trace.append(('convert',observation['value'],observation['cw'],observation['flags']));return
            names=[n for n,v in CALLS.items() if n!='__ftol' and v==a]
            if not names:return
            name,=names;sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little')
            values=tuple(struct.unpack('<I',uc.mem_read(sp+4,4))) if name!='_Lisa_RenderScene' else ()
            trace.append(('call',name,values))
            if name=='_Lisa_UpdateObjectSpatialGrid':result=c.get('update_result',0x12345678)
            elif name=='_Lisa_RenderScene':result=c.get('scene_result',0x87654321)
            else:result=c.get('result',0x8badf00d)
            uc.reg_write(UC_X86_REG_EAX,result&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
        def fault(uc,kind,a,size,val,data):faults.append((kind,a,size));return False
        vm.on_mem=access;vm.on_code=helper;vm.on_invalid=fault
        try:
            try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
            except UcError:
                if not faults:raise
        finally:
            vm.on_mem=vm.on_code=vm.on_invalid=None
        returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP
        assert returned or faults,('unexpected safety-cap exhaustion',c)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,28)==words(STOP,*args),('stack/argument words changed',c)
            assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
        final=dict(outcome='returned' if returned else 'fault',faults=faults,ram=vm.region_digest(RAM),image=vm.region_digest(BASE),fp=self.fp(e,c) if returned else [e.reg_read(UC_X86_REG_FPCW)],result=e.reg_read(UC_X86_REG_EAX) if returned else None)
        return dict(final=final,accesses=trace,conversions=conversions)
    def _capture_fresh(self,body,c):
        e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
        e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
        e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
        distance=c.get('distance',bits(1.01));args=(c.get('car',100),c.get('delta',15),distance&0xffffffff,distance>>32,c.get('cx',78),c.get('cy',158))
        e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
        for reg,val in zip(PRESERVED,VALUES):e.reg_write(reg,val)
        e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f));depth=c.get('depth',0)
        for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
        e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0))
        if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
        ids=c.get('ids',list(range(100,111)))
        for i,n in enumerate(ids):e.mem_write(PLACEMENTS+i*20,words(0x11223344,0x55667788,n,0x8899aabb,0xccddeeff))
        for root,alt in [(MODELS,False),(ALT_MODELS,True)]:
            for i in range(11):
                angle=c.get('alt_angle' if alt else 'angle',-7199 if alt else 3590)
                e.mem_write(root+i*32,words(OBJECTS+i*64,10+i,5,20+i,33,angle,44,0))
        for root in [CAMERA,ALT_CAMERA]:
            e.mem_write(root,struct.pack('<3d',123.25,9999.,8888.));e.mem_write(root+0x60,words(0x12345678))
        e.mem_write(COMMANDS,words(0,0x22222222,0x33333333,0x44444444))
        e.mem_write(CTX,words(*([0xcccccccc]*8)))
        for a,v in [(0x4be604,c.get('placements',PLACEMENTS)),(0x63c5bc,COMMANDS),(0x4be730,c.get('mode_index',0)),(0x4be840,c.get('frame',FRAME)),(0x4be610,c.get('lookup',LOOKUP)),(CAMERA_ROOT,c.get('camera',CAMERA)),(MODEL_ROOT,c.get('models',MODELS)),(VISIBLE_ROOT,c.get('visible',VISIBLE))]:e.mem_write(a,words(v))
        if 'dims' in c:e.mem_write(at(RESOLUTIONS,c.get('mode_index',0),8),words(*c['dims']))
        e.mem_write(0x49ca34,words(0xaabbccdd));e.mem_protect(COEFFICIENTS&~4095,4096,UC_PROT_READ)
        if c.get('mode')=='readonly-camera':e.mem_protect(CAMERA,4096,UC_PROT_READ)
        if c.get('mode')=='readonly-context':e.mem_protect(CTX&~4095,4096,UC_PROT_READ)
        trace=[];faults=[];conversions=[];fired=set();call_counts={}
        def access(uc,kind,a,size,value,op):
            if not (BASE<=a<BASE+self.size or RAM<=a<END):return
            if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
            trace.append((op,a,size,value&((1<<(8*size))-1)))
            mode=c.get('mode','')
            def change(name,address,val):
                if name in fired:return
                fired.add(name);uc.mem_write(address,words(val));trace.append(('inject',name,address,val))
            if op=='w' and a==CAMERA+8:
                if mode=='redirect-camera':change(mode,CAMERA_ROOT,ALT_CAMERA)
            if op=='w' and MODELS+20<=a<MODELS+352 and (a-MODELS)%32==20:
                if mode=='redirect-after-angle':change(mode,MODEL_ROOT,ALT_MODELS)
            if op=='w' and a==VISIBLE:
                if mode=='redirect-camera-after-visible':change(mode,CAMERA_ROOT,ALT_CAMERA)
        def helper(uc,a,size,data):
            if a==CALLS['__ftol']:
                top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
                observation=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f)
                conversions.append(observation);trace.append(('convert',observation['value'],observation['cw'],observation['flags']));return
            names=[n for n,v in CALLS.items() if n!='__ftol' and v==a]
            if not names:return
            name,=names;sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little')
            values=tuple(struct.unpack('<I',uc.mem_read(sp+4,4))) if name!='_Lisa_RenderScene' else ()
            trace.append(('call',name,values));call_counts[name]=call_counts.get(name,0)+1
            mode=c.get('mode','')
            if name=='_Lisa_UpdateObjectSpatialGrid':
                result=c.get('update_result',0x12345678)
                if mode=='redirect-after-update':uc.mem_write(MODEL_ROOT,words(ALT_MODELS));trace.append(('inject','after-update',MODEL_ROOT,ALT_MODELS))
                if mode=='redirect-visible-after-update':uc.mem_write(VISIBLE_ROOT,words(ALT_VISIBLE));trace.append(('inject','after-update',VISIBLE_ROOT,ALT_VISIBLE))
            elif name=='_Lisa_RenderScene':
                result=c.get('scene_result',0x87654321)
                if mode=='change-context-after-scene':uc.mem_write(CTX+12,words(LOOKUP+32));trace.append(('inject','after-scene',CTX+12,LOOKUP+32))
            else:result=c.get('result',0x8badf00d)
            uc.reg_write(UC_X86_REG_EAX,result&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
        def fault(uc,kind,a,size,val,data):faults.append((kind,a,size));return False
        e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,helper);e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
        except UcError:
            if not faults:raise
        returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP
        assert returned or faults,('unexpected safety-cap exhaustion',c)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,28)==words(STOP,*args),('stack/argument words changed',c)
            assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
        final=dict(outcome='returned' if returned else 'fault',faults=faults,ram=memory_digest(e, RAM, END-RAM),image=memory_digest(e, BASE, self.size),fp=self.fp(e,c) if returned else [e.reg_read(UC_X86_REG_FPCW)],result=e.reg_read(UC_X86_REG_EAX) if returned else None)
        return dict(final=final,accesses=trace,conversions=conversions)
    def base_cases(self):
        out=[dict(car=i) for i in [100,101,105,110,111,-1,0x7fffffff,0x80000000]]
        out += [dict(angle=a,delta=d) for a,d in product([-0x80000000,-7200,-1,0,3599,3600,7199,0x7fffffff],[-0x80000000,-25,-1,0,1,25,0x7fffffff])]
        out += [dict(mode_index=i) for i in [-2,-1,0,1,2,3,4,5,6,7,8,0x20000000,0x40000000,0x7fffffff,0x80000000]]
        out += [dict(dims=dim,cx=x,cy=y) for dim in [(1,1),(3,5),(-3,5),(3,-5),(-3,-5),(0x7fffffff,3),(-0x80000000,3),(320,200)] for x,y in [(0,0),(-1,-1),(0x7fffffff,-0x80000000)]]
        distances=[bits(v) for v in [0.,-0.,1.,-1.,1.01,1.61,.5,-.5,float('inf'),-float('inf')]]+[0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000043,0xfff0000000000043,1,0x8000000000000001,0x7fefffffffffffff]
        for numerator in [240.,-460.]:
            for target in [-0x80000001,-0x80000000,-1,0,1,999,1001,1010,2000,16777215,16777216,0x7fffffff,0x80000000]:
                x=numerator/(target-1000)
                distances.extend([bits(math.nextafter(x,-math.inf)),bits(x),bits(math.nextafter(x,math.inf))])
        out += [dict(distance=d) for d in dict.fromkeys(distances)]
        return out
    def scenarios(self):
        out=self.base_cases()
        out += [dict(mode=m) for m in ['redirect-camera','redirect-after-angle','redirect-after-update','redirect-visible-after-update','redirect-camera-after-visible','change-context-after-scene','readonly-camera','readonly-context']]
        out += [{name:value} for name in ['placements','camera','models','visible'] for value in [0,END,END-4]]
        out += [dict(camera=CTX),dict(models=CTX),dict(camera=COEFFICIENTS),dict(models=COEFFICIENTS)]
        out += [dict(depth=d,cw=cw,sticky=0x21) for d,cw in product([0,2],[0x7f,0x27f,0x37f,0xf7f])]
        out += [dict(ids=[105]*11,car=105),dict(result=0),dict(result=-1),dict(update_result=-1),dict(scene_result=0)]
        return out

    def cases(self):
        controls=[0x7f|pc|(rc<<10) for pc,rc in product([0,0x200,0x300],range(4))]
        scenarios=self.scenarios()+[dict(car=i) for i in [102,103,104,106,107,108,109]]
        return [dict(c,cw=cw,depth=d) for c,cw,d in product(scenarios,controls,[0,2])]

    def compare(self, variants):
        from table_init.contract import row
        return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),
                    {n:self.capture(body,c) for n,body in variants.items()})
                for i,c in enumerate(self.cases())]
