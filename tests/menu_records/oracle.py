"""Complete record drawing: state captures, call arguments/order, partial faults and FP ABI."""
import struct,itertools
from unicorn import UC_PROT_READ,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UcError
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG,UC_X86_REG_FP6,UC_X86_REG_FP7
from memory_digest import memory_digest
from table_init.contract import OriginalImage,words,execute,CANDIDATE,digest,row
from matching_core import Coff
from port_leaf_contract import bind_body
ENTRY=0x40c1e0;DATA=0x710000
PUBLIC={'_g_menuKeyOptionLabels': 4792200, '_g_menuResolutionMode': 4974384, '_g_menuStartupTables': 4709424, '_g_menuPageBackgroundBuffer': 4974776, '_g_pGameColorLookup': 5398116, '_g_spriteRenderLookup': 6550232, '_g_menuPersistentSettings': 4978048, '_g_SystemFonts': 5582800, '_g_fonts': 6550240, '_g_menuShadeTablePtr': 4974096, '_g_menuFrameBuffer': 4974656}
CALLS={'_Gfx_ConfigureDispatch': 4549824, '_Menu_ClearBackgroundNodes': 4198640, '_Menu_AddBackgroundNode': 4198720, '_Menu_DrawBackground': 4198800, '_Font_DrawText': 4548192, '_Menu_FormatLapTime': 4244768}
S=PUBLIC['_g_menuPersistentSettings'];FONTS=PUBLIC['_g_fonts'];SYS=PUBLIC['_g_SystemFonts'];MODE=PUBLIC['_g_menuResolutionMode'];LOOKUP=PUBLIC['_g_spriteRenderLookup']
class Oracle(OriginalImage):
 def __init__(self,root):
  super().__init__(root,ENTRY,819,'46bb545b9e2a44fe543c66a6b55275c0baf21b5b5671e976658332e35555738d',0x409fb0,0x40a3cf,6127,'0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f')
  assert self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  assert struct.unpack('<Bi',self.image[0xa56e:0xa573])[0]==0xe8 and 0x40a573+struct.unpack('<Bi',self.image[0xa56e:0xa573])[1]==ENTRY
 def observe(self,body,c):
  e=self.mapped((),body);e.mem_map(DATA,0x10000);e.mem_write(DATA,b'\xa5'*0x10000)
  e.mem_write(S,b'\x99'*1431);e.mem_write(S+0x57f,words(c['track'],c['mode']))
  for track,mode,rank in itertools.product(range(7),range(2),range(5)):
   at=S+0x1bf+(track*2+mode)*60;e.mem_write(at+rank*4,('N'+str(track)+str(rank)).encode()+b'\0');e.mem_write(at+20+rank*8,struct.pack('<d',track*60+mode*10+rank+.25))
  if c.get('time_bits'):e.mem_write(S+0x1bf+20,bytes.fromhex(c['time_bits']))
  e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  if c.get('depth'):
   e.reg_write(UC_X86_REG_FP7,(0xc000000000000000,0x3fff));e.reg_write(UC_X86_REG_FP6,(0xc000000000000000,0x4000));e.reg_write(UC_X86_REG_FPTAG,0x0fff);e.reg_write(UC_X86_REG_FPSW,6<<11)
  def fp():return [e.reg_read(reg) for reg in (UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG,UC_X86_REG_FP7,UC_X86_REG_FP6)]
  before_fp=fp()
  e.mem_write(FONTS,b'\x88'*(30*1600));e.mem_write(SYS+8,words(c['font']));e.mem_write(MODE,words(c['resolution']))
  for name,value in [('_g_menuPageBackgroundBuffer',DATA+0x1000),('_g_menuFrameBuffer',DATA+0x2000),('_g_pGameColorLookup',DATA+0x3000),('_g_menuShadeTablePtr',DATA+0x4000)]:e.mem_write(PUBLIC[name],words(value))
  if c.get('readonly'):e.mem_protect(c['readonly'],4096,UC_PROT_READ)
  accesses=[];calls=[];faults=[];fired=set();reads={}
  def access(uc,kind,a,n,v,op):
   if op=='read':
    reads[a]=reads.get(a,0)+1
    if c.get('effect')=='second-font-read' and a==SYS+8 and reads[a]==2:uc.mem_write(SYS+8,words(29));accesses.append(['external-effect',SYS+8,4,29])
    if c.get('effect')=='mode-read-change' and a==S+0x583:uc.mem_write(LOOKUP,words(DATA+0x6000));accesses.append(['external-effect',LOOKUP,4,DATA+0x6000])
    if c.get('effect')=='time-high-change' and a==S+0x1bf+24:uc.mem_write(S+0x1bf+20,words(0xfeedface));accesses.append(['external-effect',S+0x1bf+20,4,0xfeedface])
    if c.get('effect')=='track-read-change' and a==S+0x57f:uc.mem_write(SYS+8,words(29));accesses.append(['external-effect',SYS+8,4,29])
    v=int.from_bytes(uc.mem_read(a,n),'little')
   else:
    v&=(1<<(n*8))-1
    if c.get('effect')=='alignment-write-change' and a==FONTS+c['font']*1600+4 and 'alignment' not in fired:uc.mem_write(SYS+8,words(29));accesses.append(['external-effect',SYS+8,4,29]);fired.add('alignment')
   accesses.append([op,a,n,v])
  def helper(uc,a,size,user):
   names=[n for n,v in CALLS.items() if a==v]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);ret=int.from_bytes(uc.mem_read(sp,4),'little');width={'_Gfx_ConfigureDispatch':20,'_Menu_ClearBackgroundNodes':0,'_Menu_AddBackgroundNode':20,'_Menu_DrawBackground':8,'_Font_DrawText':16,'_Menu_FormatLapTime':8}[name];args=uc.mem_read(sp+4,width).hex();lookup=int.from_bytes(uc.mem_read(LOOKUP,4),'little') if name in ('_Menu_DrawBackground','_Font_DrawText') else None;calls.append([name,args,lookup]);accesses.append(['call',name,args,lookup]);value=DATA+0x5000 if name=='_Menu_FormatLapTime' else c.get('child_result',0x11220000+len(calls))
   effect=c.get('effect');effects={'configure-state-change':('_Gfx_ConfigureDispatch',[(S+0x583,1),(MODE,2)]),'clear-state-change':('_Menu_ClearBackgroundNodes',[(S+0x583,1),(S+0x57f,3)]),'background-state-change':('_Menu_DrawBackground',[(MODE,2),(SYS+8,29)]),'rank-state-change':('_Font_DrawText',[(SYS+8,29),(S+0x57f,6)])}
   if effect in effects and effect not in fired and effects[effect][0]==name:
    fired.add(effect)
    for at,value2 in effects[effect][1]:uc.mem_write(at,words(value2));accesses.append(['external-effect',at,4,value2])
   if c.get('effect')=='formatter-font-change' and name=='_Menu_FormatLapTime':uc.mem_write(SYS+8,words(29));accesses.append(['external-effect',SYS+8,4,29])
   uc.reg_write(UC_X86_REG_EAX,value);uc.reg_write(UC_X86_REG_ECX,0xdeadbeef);uc.reg_write(UC_X86_REG_EDX,0xcafebabe);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
  e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=0x400000,end=0x400000+self.size-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=0x400000,end=0x400000+self.size-1);e.hook_add(UC_HOOK_CODE,helper)
  faults=execute(e,ENTRY if body is None else CANDIDATE)
  if not faults:assert fp()==before_fp,('FP change',c,fp(),before_fp)
  return dict(final=dict(fp=fp(),faults=faults,calls=calls,image=memory_digest(e, 0x400000, self.size),data=digest(e.mem_read(DATA,0x10000))),accesses=accesses)

 def cases(self):
  inputs=[dict(track=t,mode=m,font=f,resolution=r,effect=None) for t,m,f,r in itertools.product(range(7),(0,1,-1),(0,2,29),(0,1,2))]
  inputs += [dict(track=0,mode=0,font=2,resolution=0,effect=effect) for effect in ('mode-read-change','time-high-change','track-read-change','formatter-font-change','configure-state-change','clear-state-change','background-state-change','rank-state-change','second-font-read','alignment-write-change')]
  inputs += [dict(track=0,mode=0,font=2,resolution=0,effect=None,time_bits=bits,cw=0x7f|pc|(rc<<10),depth=depth) for bits,pc,rc,depth in itertools.product(('010000000000f07f','010000000000f87f','000000000000f07f','000000000000f0ff','0000000000000080','ffffffffffffef7f'),(0,0x200,0x300),range(4),(0,2))]
  inputs += [dict(track=t,mode=m,font=2,resolution=0,effect=None) for t,m in itertools.product((-1,7,8,0x7fffffff,-0x80000000),(0,-1))]
  inputs += [dict(track=0,mode=0,font=f,resolution=0,effect=None) for f in (-1,30,31,0x7fffffff,-0x80000000,0x40000000)]
  inputs += [dict(track=0,mode=0,font=2,resolution=r,effect=None) for r in (-1,3,8,0x7fffffff,-0x80000000,0x40000000)]
  inputs += [dict(track=0,mode=0,font=29,resolution=0,effect=None,readonly=page) for page in (LOOKUP&~4095,(FONTS+29*1600)&~4095)]
  inputs += [dict(track=0,mode=mode,font=2,resolution=0,effect=None,child_result=value) for mode,value in itertools.product((0,-1),(0,0xffffffff))]
  return inputs

def linked_body(raw):
 coff=Coff(raw)
 return bind_body(coff.function('_Menu_DrawTrackRecords'),CANDIDATE,CALLS,PUBLIC)
