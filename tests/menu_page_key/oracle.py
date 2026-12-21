"""Complete original/C memory,ordering,API,ABI and masked-FP comparison."""
import itertools,struct
from unicorn import UcError,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID
from unicorn.x86_const import *
from memory_digest import memory_digest
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import OriginalImage,words,digest,CANDIDATE,STACK,STOP,PRESERVED,VALUES
from menu_cheats.contract import CheatOracle
from font_scan.contract import locked_conversion
ENTRY=0x409610
PUBLIC={'_g_menuTimer598': 4973976, '_g_menuPageKeyTimers': 4690320, '_g_menuPageRedrawRequired': 4973964, '_g_menuTimer850': 4974672, '_g_menuPaletteBufferPrimary': 4973952, '_g_menuIntroVoiceHandleA': 4974768, '_g_menuAudioVoiceHandle': 4973956, '_g_menuIntroVoiceHandleB': 4974772, '_g_menuPageRuntime': 5001160, '_g_menuItemPointers': 4974440, '_g_menuCarNetworkState': 4974304, '_g_networkPlayerCount': 5306280, '_g_menuPersistentSettings': 4978048, '_g_menuLanguageFlagsDirty': 4974296, '_g_menuLanguageIndex': 4974092, '_g_menuLocalizedPages': 4974792, '_g_menuAvailableCarCount': 4974680, '_g_menuStartupTables': 4709424, '_g_menuFrameBuffer': 4974656, '_g_menuTimer560': 4973920, '_g_menuCdpClipIndex': 4973932, '_g_SystemFonts': 5582800, '_g_menuTextResources': 4710376, '_g_menuCdpFileBuffers': 4974720, '_g_menuCdpStream': 4974008, '_g_menuTimer5a8': 4973992, '_g_menuTrackPreviewAnimTimer': 4974372, '_g_menuPageKeyDelayLimit': 4690344, '_g_menuTrackPreviewDirty': 4974376, '_g_menuCarSelectAnimTimer': 4974716, '_g_menuCarSlideDirection': 4974076, '_g_menuKeyConflictTimer': 4978020}
CALLS={'_Menu_UpdateCheatCodes': 4234992, '_Menu_ReadKeyTimer': 7864320, '_Gfx_SetPaletteNative': 4549696, '_Audio_ResolveVoiceHandle': 4553376, '_Audio_SilenceOutputThunk': 4552976, '_Menu_PlaySound': 4209984, '_Font_GetTextWidth': 4547792, '_Font_DrawText': 4548192, '_Menu_FlipScreen': 4210080, '_File_GetSize': 4552240, '_Crt_New': 4625584, '_File_ReadAt': 4551712, '_Menu_CdpOpenFile': 4269440, '_Audio_FreeSampleEntry': 4558208, '_Menu_InitSceneResources': 4246112, '_Menu_ReadKeyDelay': 7868416, '_Gfx_SetViewDistance': 4263280}
calls=CALLS
HELPERS={'_Menu_UpdateCheatCodes': {'va': 4234992, 'bytes': 185, 'sha256': 'e43e782b9ac45e967bca25cef05bca1412fa1c47206e9370f299afc27a02ca88'}, '_Gfx_SetPaletteNative': {'va': 4549696, 'bytes': 15, 'sha256': '2f73ffb25305361147dd76513ce9b4125182485565ad60410532f9cc6f60f308'}, '_Audio_ResolveVoiceHandle': {'va': 4553376, 'bytes': 58, 'sha256': 'd6649c02e230173285a7353f6c16b5c4ddc7920ad90fe3bc166c5dc2f8f1eda9'}, '_Audio_SilenceOutputThunk': {'va': 4552976, 'bytes': 5, 'sha256': '42cfa1ac91d65ef91191af818fef4239798ef8bd0049da229a050535ce0bb142'}, '_Menu_PlaySound': {'va': 4209984, 'bytes': 96, 'sha256': 'd4bf7c2a1ba6672dc4778d09af3e70fae8a2876c8a222c3b87c0412550aa4a9f'}, '_Font_GetTextWidth': {'va': 4547792, 'bytes': 397, 'sha256': 'f69343cc05e2d5113fe34847fd7ab817a81c430ebe0b59cd7320ca7193dbf066'}, '_Font_DrawText': {'va': 4548192, 'bytes': 978, 'sha256': 'f726ad45a7e5cf42d9fa835cdfcdaf008d57a7540556d9e8ff6c044d5e27d147'}, '_Menu_FlipScreen': {'va': 4210080, 'bytes': 68, 'sha256': '9a32c015a03b34d652eee9ddec6d993283b290852a8432df005fb828b254cee4'}, '_File_GetSize': {'va': 4552240, 'bytes': 47, 'sha256': '74b545b88eaa717b908b4d812074e28954eb30ea5fc0560f0810492515a5d19f'}, '_Crt_New': {'va': 4625584, 'bytes': 16, 'sha256': 'c134063cf133763b447d18fbceec21f3a7ee77d1bca44283a592c4b3ee1ccac6'}, '_File_ReadAt': {'va': 4551712, 'bytes': 123, 'sha256': '36a70e26ad888272691cc85c8761d1b0c72388e5cd760f047b6963b57a868025'}, '_Menu_CdpOpenFile': {'va': 4269440, 'bytes': 131, 'sha256': '30dd2a5b838aa41cbe5ebf09a7c9c9c8a1e8449de6d9fede5152b4b0fc911da7'}, '_Audio_FreeSampleEntry': {'va': 4558208, 'bytes': 113, 'sha256': '280cd203576590f3e6ad353c8646afa8a3b169ffc811364b0767147c53374c78'}, '_Menu_InitSceneResources': {'va': 4246112, 'bytes': 760, 'sha256': 'd69fbcc27ff1192a47e216a88ba70901d0652e0bd1addf885f191ad300135caf'}, '_Gfx_SetViewDistance': {'va': 4263280, 'bytes': 15, 'sha256': '6b5293c4cbc3bf4f871dd5f82b0505480098c145487267523b162e6bc471bd79'}}
DATA=0x710000;FRAME=0x720000;ALLOC=0x730000
STATE=PUBLIC['_g_menuPageRuntime'];ITEMS=PUBLIC['_g_menuItemPointers'];LOCAL=PUBLIC['_g_menuLocalizedPages'];SETTINGS=PUBLIC['_g_menuPersistentSettings'];CREDIT=PUBLIC['_g_menuTimer598'];PREVIEW=PUBLIC['_g_menuTimer850']
helper_addresses={'_Menu_ReadKeyTimer': 7864320, '_Menu_ReadKeyDelay': 7868416}
cfg={name:dict(va=address) for name,address in PUBLIC.items()}
def page(lang,index):return DATA+0x100+lang*600+index*24
def item(lang,index,slot=0):return DATA+0x2000+(lang*75+index*3+slot)*28
def editor(lang,index,slot=0):return DATA+0x6000+(lang*75+index*3+slot)*22
def text(lang,index,slot=0):return DATA+0x9000+lang*75+index*3+slot
class Oracle(CheatOracle):
    def __init__(self,root):
        super().__init__(root)
        self.helpers=HELPERS
        for name,record in HELPERS.items():
            address=record['va']-0x400000;assert digest(self.image[address:address+record['bytes']])==record['sha256']
    def observe(self,body,c):
        args=(c.get('scan',0x55)|0x12340000,(c.get('action',0)&255)|0x56780000)
        e=self.mapped(args,None)
        if body is not None:
            code=body['entry'];e.mem_map(CANDIDATE,(len(code)+4095)&~4095);e.mem_write(CANDIDATE,code)
            for name,value in body['helpers'].items():e.mem_map(helper_addresses[name],0x1000);e.mem_write(helper_addresses[name],value)
        e.mem_write(STACK+12,bytes((3,4,5,7,8,2,0,10,9,6,1,0))*8)
        if 'caller_fill' in c:e.mem_write(STACK+12,bytes([c['caller_fill']])*(0x1000-(STACK&0xfff)-12))
        e.mem_map(DATA,0x10000);e.mem_write(DATA,b'\xa5'*0x10000)
        e.mem_map(FRAME,0x20000);e.mem_write(FRAME,b'\x9b'*0x20000)
        e.mem_write(STATE,b'\0'*0x372);e.mem_write(SETTINGS,b'\0'*0x597)
        for lang in range(6):
            e.mem_write(LOCAL+lang*100,words(*(page(lang,p) for p in range(25))))
            e.mem_write(LOCAL+600+lang*4,words(page(lang,0)))
            for p in range(25):
                e.mem_write(page(lang,p),words(0,0,0,3,item(lang,p),0))
                for i in range(3):
                    e.mem_write(item(lang,p,i),words(DATA+0xa000+i*4,0,2,0)+struct.pack('<hIIh',0,0,editor(lang,p,i),1))
                    e.mem_write(editor(lang,p,i),words(0,text(lang,p,i))+b'\0'*14)
                    e.mem_write(text(lang,p,i),bytes([(p*3+i+lang)&255]))
        e.mem_write(ITEMS,words(*(page(0,p) for p in range(25))))
        e.mem_write(STATE+0x358,words(page(0,c.get('page',23))))
        e.mem_write(STATE+0x364,words(c.get('selection',0)))
        e.mem_write(STATE+0x36c,struct.pack('<H',c.get('editor_mode',0)))
        e.mem_write(CREDIT,struct.pack('<d',c.get('credit',0.)))
        e.mem_write(PREVIEW,struct.pack('<d',c.get('preview',0.)))
        e.mem_write(0x4be710,words(c.get('network_mode',0)))
        e.mem_write(cfg['_g_networkPlayerCount']['va'],words(c.get('network_count',1)))
        e.mem_write(0x4bf6a3,words(c.get('paired_a',0)));e.mem_write(0x4bf6a7,words(c.get('paired_b',0)))
        e.mem_write(0x4bfb07,words(c.get('players',4),c.get('player_mode',0),0,c.get('language',0)))
        e.mem_write(0x4bf5c0,words(c.get('car_a',15),c.get('car_b',15)))
        e.mem_write(0x4be724,words(c.get('delay',0)));e.mem_write(0x47dc68,words(c.get('intro',0)))
        e.mem_write(cfg['_g_menuFrameBuffer']['va'],words(FRAME))
        e.mem_write(page(0,2)+20,words(c.get('page2_selection',0)))
        e.mem_write(item(0,15)+8,words(c.get('track_maximum',2)))
        e.mem_write(0x4be8b0,words(1,2));e.mem_write(0x4be580,words(DATA+0xd000));e.mem_write(DATA+0xd000,bytes(i%64 for i in range(768)));e.mem_write(cfg['_g_SystemFonts']['va']+28,words(7))
        if c.get('page') in (13,14):
            own=c['page'];other=27-own;e.mem_write(page(0,own)+12,words(c.get('own_count',3)));e.mem_write(page(0,other)+12,words(c.get('other_count',3)));e.mem_write(page(0,own)+20,words(c.get('binding_selection',0)))
        if c.get('fault')=='item':e.mem_write(page(0,15)+16,words(0))
        if c.get('fault')=='editor':e.mem_write(item(0,14)+22,words(0))
        e.reg_write(UC_X86_REG_FPTAG,0xffff);e.reg_write(UC_X86_REG_FPSW,0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f));depth=c.get('depth',0)
        if depth:
            e.reg_write(UC_X86_REG_FP7,(0xc000000000000000,0x3fff));e.reg_write(UC_X86_REG_FP6,(0xc000000000000000,0x4000))
            e.reg_write(UC_X86_REG_FPTAG,0x0fff);e.reg_write(UC_X86_REG_FPSW,6<<11)
        if c.get('df'):e.reg_write(UC_X86_REG_EFLAGS,0x602)
        trace=[];faults=[];count={};allocations=0;fired=False
        nargs={'_Menu_UpdateCheatCodes':0,'_Gfx_SetPaletteNative':1,'_Audio_ResolveVoiceHandle':1,'_Audio_SilenceOutputThunk':0,'_Menu_PlaySound':4,'_Gfx_SetViewDistance':1,'_Font_GetTextWidth':2,'_Font_DrawText':4,'_Menu_FlipScreen':0,'_File_GetSize':1,'_Crt_New':1,'_File_ReadAt':4,'_Menu_CdpOpenFile':1,'_Audio_FreeSampleEntry':3,'_Menu_InitSceneResources':0}
        assert set(calls)-set(helper_addresses)==set(nargs)
        def write(a,b):e.mem_write(a,b);trace.append(['effect',a,b.hex()])
        def dispatch(uc,pc,n,user):
            nonlocal allocations,fired
            names=[name for name,a in calls.items() if a==pc]
            if not names:return
            name,=names;count[name]=count.get(name,0)+1
            if name in helper_addresses:return
            sp=uc.reg_read(UC_X86_REG_ESP)
            argv=list(struct.unpack('<'+'I'*nargs[name],uc.mem_read(sp+4,nargs[name]*4)))
            trace.append(['call',name,argv]);result=0xffffffff
            if name=='_Audio_ResolveVoiceHandle':result=0 if c.get('null_voice')==argv[0] else DATA+0xb000+argv[0]*64
            if name=='_Font_GetTextWidth':result=c.get('text_width',17)&0xffffffff
            if name=='_File_GetSize':result=c.get('file_size',32)
            if name=='_Crt_New':
                result=0 if c.get('null_alloc')==allocations else ALLOC+allocations*256
                allocations+=1
            result&=0xffffffff
            if name=='_File_ReadAt' and argv[1]:write(argv[1],bytes([count[name]])*min(argv[2],128))
            effect=c.get('effect')
            if not fired:
                if name=='_Menu_UpdateCheatCodes' and effect=='cheat-credit':write(CREDIT,struct.pack('<d',1080.));fired=True
                if name=='_Menu_PlaySound' and effect=='sound-page':write(STATE+0x358,words(page(0,4)));fired=True
                if name=='_Crt_New' and effect=='allocation-filename':write(0x47dc50,words(DATA+0xc000));write(DATA+0xc000,b'changed.cdp\0');fired=True
            trace.append(['return',name,result]);uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ECX,0xdeadbeef);uc.reg_write(UC_X86_REG_EDX,0xcafebabe)
            uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
        def access(uc,kind,a,n,v,op):
            if op=='read':v=int.from_bytes(uc.mem_read(a,n),'little')
            else:v&=(1<<(8*n))-1
            trace.append([op,a,n,v])
        def fault(uc,kind,a,n,v,user):faults.append([kind,a,n]);return False
        for start,end in ((0x470000,0x400000+self.size-1),(DATA,FRAME+0x1ffff)):
            e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
        e.hook_add(UC_HOOK_CODE,dispatch);e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try:e.emu_start(0x409610 if body is None else CANDIDATE,STOP,count=2000000)
        except UcError:
            if not faults:raise
        returned=e.reg_read(UC_X86_REG_EIP)==STOP and not faults
        assert returned or faults,('safety cap',c)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,12)==words(STOP,*args)
            assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
        fp=[e.reg_read(r) for r in (UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG)]+[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]
        return dict(final=dict(result=e.reg_read(UC_X86_REG_EAX) if returned else None,faults=faults,state=memory_digest(e,0x470000,self.size-0x70000),data=memory_digest(e,DATA,0x10000),frame=memory_digest(e,FRAME,0x20000),fp=fp if returned else None,df=bool(e.reg_read(UC_X86_REG_EFLAGS)&0x400) if returned else None),accesses=trace,helper_counts=count)
    def cases(self):
        inputs=[dict(page=page,action=action) for page,action in itertools.product(range(25),(-128,-7,-6,-4,-3,-2,-1,0,1,2,3,4,6,7,127))]
        inputs += [dict(credit=v) for v in (-0.,.5,1079.9,1080.,float('inf'),float('-inf'),float('nan'))]
        inputs += [dict(preview=v,null_voice=n) for v,n in itertools.product((-0.,.01,1277.9,1278.,float('inf'),float('-inf'),float('nan')),(0,1,2))]
        inputs += [dict(page=8,action=a,network_mode=m,network_count=n) for a,m,n in itertools.product((-6,6),(0,3,4),(-1,0,1))]
        inputs += [dict(page=p,selection=2,action=a,paired_a=x,paired_b=y) for p,a,x,y in itertools.product((11,12),(-3,3),range(4),range(4))]
        inputs += [dict(page=21,action=6,language=l,players=n,player_mode=m) for l,n,m in itertools.product(range(6),(-16,-5,-1,0,1,2,3,4,5),(0,1))]
        inputs += [dict(page=21,action=6,language=l,intro=1) for l in range(6)]
        inputs += [dict(page=21,action=6,players=-4096,caller_fill=0x55)]
        inputs += [dict(page=21,action=6,intro=1,**effect) for effect in (dict(null_alloc=0),dict(null_alloc=3),dict(file_size=0),dict(file_size=0xffffffff))]
        inputs += [dict(page=2,action=6,page2_selection=n) for n in (-1,0,1,2,0x10000,0x7fffffff)]
        inputs += [dict(page=6,action=a,delay=n) for a,n in itertools.product((-2,1),(0,1,200,201,0x7fffffff))]
        inputs += [dict(page=p,action=3,editor_mode=3,scan=s) for p,s in itertools.product((13,14),(39,40,41,42,43,44,0x55))]
        inputs += [dict(page=p,action=3,editor_mode=3,scan=s,own_count=n,other_count=0,binding_selection=1) for p,s,n in itertools.product((13,14),(39,40,42,43),(0,1,3))]
        inputs += [dict(page=21,action=6,intro=1,text_width=w) for w in (-17,0,0x80000000,0x7fffffff)]
        inputs += [dict(page=15,action=3,track_maximum=0),dict(page=15,action=3,fault='item'),dict(page=13,editor_mode=3,fault='editor')]
        inputs += [dict(page=21,action=6,intro=1,effect='allocation-filename'),dict(page=4,action=3,effect='sound-page'),dict(effect='cheat-credit')]
        inputs += [dict(preview=.5,cw=0x7f|pc|(rc<<10),depth=depth) for pc,rc,depth in itertools.product((0,0x200,0x300),range(4),(0,2))]
        inputs += [dict(page=21,action=6,intro=1,df=1)]
        return inputs

def linked_body(raw):
 coff=Coff(raw);functions={name:coff.function(name) for name in helper_addresses}
 helpers={name:bind_body(f,helper_addresses[name],{}, {key:cfg[key]['va'] for _,key,kind in f[1] if kind==6}) for name,f in functions.items()}
 return dict(entry=bind_body(coff.function('_Menu_ProcessPageKey'),CANDIDATE,CALLS,PUBLIC),helpers=helpers)
