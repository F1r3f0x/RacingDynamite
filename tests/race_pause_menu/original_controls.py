"""Independent original pause layout, calls, input capture and clear semantics."""
from collections import Counter
import struct
DATA=0xa10000;SURFACE=DATA+0x25800;STRINGS=0x494d58;SYSTEM=0x552fd0;LOOKUP=0x63f2d8

def check(case,observation):
 result=Counter(original_case=1);trace=observation['accesses'];final=observation['final']
 fault=case.get('fault')
 if fault in ('surface','scratch','lookup'):
  expected={'surface':(20,0xb00000,4),'scratch':(22,SURFACE,4),'lookup':(22,LOOKUP,4)}[fault]
  assert not final['returned'] and final['faults']==[list(expected)] and final['fp'] is None and final['df'] is None
  pointer=0xb00000-0x25800 if fault=='surface' else DATA
  prefix=[['read',0x563d40,4,pointer],['call','_Gfx_ConfigureDispatch',[0xb00000 if fault=='surface' else SURFACE,320,320,480,8]],['read',0x525e64,4,DATA+0x2000],['write',LOOKUP,4,DATA+0x2000]]
  if fault=='scratch':prefix.append(['write',SURFACE,4,0])
  assert trace==prefix
  result['selected_fault_address_width_and_prefix']=1
  return result
 if fault=='font-high':
  assert not final['returned'] and final['faults']==[[20,0x63f2e0+0x10000*1600+4,4]] and final['fp'] is None and final['df'] is None
  assert trace[:4]==[['read',0x563d40,4,DATA],['call','_Gfx_ConfigureDispatch',[SURFACE,320,320,480,8]],['read',0x525e64,4,DATA+0x2000],['write',LOOKUP,4,DATA+0x2000]]
  clear=[e for e in trace if e[0]=='write' and DATA<=e[1]<DATA+0x50000];assert len(clear)==8000
  stride=-4 if case.get('df') else 4
  for i,event in enumerate(clear):assert event==['write',SURFACE+stride*i,4,0]
  calls=[e for e in trace if e[0]=='call'];assert len(calls)==20 and calls[11]==['call','_Font_GetTextWidth',[STRINGS+150,0x10000]]
  assert calls[-1]==['call','_sprintf',['private-output',0x4920e8,STRINGS+150]] and trace[-1]==['read',SYSTEM+12,4,0x10000]
  result['invalid_font_alignment_fault_after_format']=1
  return result
 assert final['returned'] and not final['faults']
 assert final['df']==bool(case.get('df'));depth=case.get('depth',0);assert final['fp'][:3]==[case.get('cw',0x37f),6<<11 if depth else 0,0x0fff if depth else 0xffff]
 assert tuple(tuple(x) for x in final['fp'][3:])==(((0xc000000000000000,0x3fff),(0xc000000000000000,0x4000)) if depth else ())
 result['defined_fp_and_direction']=1
 calls=[e for e in trace if e[0]=='call'];assert calls[0]==['call','_Gfx_ConfigureDispatch',[SURFACE,320,320,480,8]]
 assert trace[0]==['read',0x563d40,4,DATA]
 prefix=[['external-effect',0x639933,4,1],['external-effect',0x552f28,4,2]] if case.get('effect')=='configure-change' else []
 assert trace[2:4+len(prefix)]==prefix+[['read',0x525e64,4,DATA+0x2000],['write',LOOKUP,4,DATA+0x2000]]
 clear=[e for e in trace if e[0]=='write' and DATA<=e[1]<DATA+0x50000];assert len(clear)==8000
 stride=-4 if case.get('df') else 4
 for i,event in enumerate(clear):assert event==['write',SURFACE+stride*i,4,0]
 result['configure_lookup_and_32000_byte_clear']=1
 if case.get('df'):result['backward_clear_preserves_direction']=1
 effect=case.get('effect');language=case['language']
 if effect=='configure-change':language=1
 options=[]
 for i in range(4):
  lang=1 if effect=='first-width-change' and i>0 else language
  options += [['call','_Font_GetTextWidth',[STRINGS+210*lang+30*i,1]],['call','_Menu_AddBackgroundNode',[57,i,17,0,0]]]
 assert calls[1:9]==options
 assert calls[9:11]==[['call','_Menu_DrawBackground',[SURFACE,320]],['call','_Menu_ClearBackgroundNodes',[]]]
 result['four_localized_widths_and_background_nodes']=1
 language=1 if effect in ('first-width-change','background-change') else language
 cd=-1 if effect=='background-change' else case['cd'];font=0x40000000 if fault=='font' else 5 if effect=='first-width-change' else 3
 width_pointer=STRINGS+210*language+(150 if cd==0 else 180) if cd in (0,-1) else 0x499504
 assert calls[11]==['call','_Font_GetTextWidth',[width_pointer,font]]
 assert calls[12:15]==[['call','_Menu_AddBackgroundNode',[104,3,17,0,1]],['call','_Menu_DrawBackground',[SURFACE,320]],['call','_Menu_ClearBackgroundNodes',[]]]
 result['cd_width_and_second_background']=1
 # No supplied effect changes the restart gate before its initial snapshot.
 credits=2 if effect=='configure-change' else case['credits'];network=case.get('network',2);enabled=network in (2,3) and case.get('tt',0)!=1 and case.get('demo',0)!=1 and credits>0 and case.get('car',0)<=5
 selection=case['selection']
 for i in range(4):
  if effect=='draw-change' and i>0:selection=3
  selected=(selection==i);font_value=(1 if selected else 0) if i!=1 or enabled else 4
  assert calls[15+i]==['call','_Font_DrawText',[STRINGS+210*language+30*i,font_value,70,12+19*i]]
 result['restart_gates_and_option_fonts']=1
 format_call=calls[19];fmt=0x4920e8 if cd in (0,-1) else 0x493c78;arg=(STRINGS+210*language+(150 if cd==0 else 180)) if cd in (0,-1) else 7
 assert format_call==['call','_sprintf',['private-output',fmt,arg]]
 final_font=0x40000000 if fault=='font' else 5 if effect in ('first-width-change','fifth-language-read') else 3
 assert calls[20]==['call','_Font_DrawText',[['private-text','434400'],final_font,125,69]]
 result['format_branch_and_text_position']=1
 if fault=='font':result['wrapped_font_index_returns']=1
 if effect=='fifth-language-read':assert calls[11][2][1]==3 and final_font==5;result['font_captured_before_language']=1
 draws=[e for e in calls if e[1]=='_Gfx_DrawDispatch'];expected_count=0 if case['mode'] else (1 if effect in ('third-credit-read','draw-change') else credits)
 assert len(draws)==expected_count
 for i,event in enumerate(draws):
  assert event==['call','_Gfx_DrawDispatch',[DATA+0x4000,['private-position',struct.pack('<ii',(120+26*i)*256,0x1b00).hex()],0]]
 result['credit_sprite_positions']=1
 if effect=='third-credit-read':assert len(draws)==1;result['first_credit_before_count_reload']=1
 assert calls[-2:]==[['call','_Race_ShadeBlit',[SURFACE,0,0,320,100,0x563db0,0,50,DATA+0x3000,320,320]],['call','_Gfx_ConfigureDispatch',[0x563db0,320,320,200,8]]]
 assert trace[-1]==['write',LOOKUP,4,DATA+0x3000]
 result['shade_blit_and_restore_order']=1
 return result
