"""Independent original call/value/order and first-fault controls."""
from collections import Counter
import struct
from oracle import DATA,S,FONTS,LOOKUP,PUBLIC

def args(call):
 return struct.unpack('<'+'I'*(len(call[1])//8),bytes.fromhex(call[1]))

def check(case,observation):
 calls=observation['final']['calls'];faults=[tuple(f) for f in observation['final']['faults']];controls=Counter(original_case=1)
 writes=[(v[1],v[2],v[3]) for v in observation['accesses'] if v[0]=='write']
 if faults:
  assert len(faults)==1 and faults[0][0]==22
  if case['readonly']==LOOKUP&~4095:
   assert faults[0][1:]==(LOOKUP,4) and len(calls)==1
   controls['lookup_publication_first_fault']=1
  else:
   assert faults[0][1:]==(FONTS+29*1600+4,4) and len(calls)==18
   assert not any(c[0]=='_Font_DrawText' for c in calls)
   controls['alignment_first_fault_after_background']=1
  return controls
 assert len(calls)==39
 assert [c[0] for c in calls]==['_Gfx_ConfigureDispatch','_Menu_ClearBackgroundNodes']+['_Menu_AddBackgroundNode']*15+['_Menu_DrawBackground']+['_Font_DrawText','_Font_DrawText','_Menu_FormatLapTime','_Font_DrawText']*5+['_Gfx_ConfigureDispatch']
 controls['complete_call_order']=1
 nodes=[args(c) for c in calls if c[0]=='_Menu_AddBackgroundNode']
 assert nodes==[(x,y//19,w,(y%19-12)&0xffffffff,1) for y in range(77,172,19) for x,w in ((39,15),(81,45),(153,102))]
 controls['fifteen_node_values']=1
 text=[c for c in calls if c[0]=='_Font_DrawText'];formatted=[c for c in calls if c[0]=='_Menu_FormatLapTime']
 for row in range(5):
  assert args(text[row*3])[0]==PUBLIC['_g_menuKeyOptionLabels']+36-row*4
  for column,x in enumerate((59,116,217)):
   assert args(text[row*3+column])[2:]==(x,77+row*19)
 assert args(calls[-1])[0]==DATA+0x2000 and writes[-1]==(LOOKUP,4,DATA+0x4000)
 controls['rows_columns_and_lookup_restore']=1
 if not case.get('effect') and 0<=case['track']<7 and case['font'] in (0,2,29) and case['resolution'] in (0,1,2):
  width,height=((320,200),(640,480),(800,600))[case['resolution']]
  assert args(calls[0])==(DATA+0x1000,width,width,height,8) and args(calls[-1])==(DATA+0x2000,width,width,height,8)
  for row in range(5):
   assert args(text[row*3+1])[:2]==(S+0x1bf+(case['track']*2+(case['mode']!=0))*60+row*4,case['font'])
   expected=bytes.fromhex(case['time_bits']) if row==0 and case.get('time_bits') else struct.pack('<d',case['track']*60+(case['mode']!=0)*10+row+.25)
   assert bytes.fromhex(formatted[row][1])==expected
   assert args(text[row*3+2])[:2]==(DATA+0x5000,case['font'])
  assert all(c[2]==DATA+0x3000 for c in calls if c[0] in ('_Menu_DrawBackground','_Font_DrawText'))
  controls['record_kind_name_stride_and_time_bits']=1
 effect=case.get('effect')
 if effect=='mode-read-change':
  assert all(c[2]==DATA+0x3000 for c in calls if c[0] in ('_Menu_DrawBackground','_Font_DrawText'))
  controls['mode_captured_before_lookup_publication']=1
 if effect=='track-read-change':assert args(text[1])[1]==2 and args(text[2])[1]==29;controls['font_captured_before_track']=1
 if effect=='time-high-change':assert args(formatted[0])[0]==0xfeedface;controls['high_then_low_time_words']=1
 if effect=='configure-state-change':assert args(text[1])[0]==S+0x1bf+60 and args(calls[-1])[1:4]==(800,800,600);controls['state_after_configure']=1
 if effect=='clear-state-change':assert args(text[1])[0]==S+0x1bf+3*120;controls['cached_kind_after_clear']=1
 if effect=='background-state-change':assert args(text[0])[1]==29 and args(calls[-1])[1:4]==(800,800,600);controls['state_after_background']=1
 if effect=='rank-state-change':assert args(text[1])[:2]==(S+0x1bf+6*120,29);controls['live_track_after_text']=1
 if effect=='formatter-font-change':assert args(text[2])[1]==2 and args(text[3])[1]==29;controls['font_argument_before_formatter']=1
 if effect=='second-font-read':assert args(text[0])[1]==29;controls['two_font_reads_before_alignment']=1
 if effect in ('alignment-write-change','rank-state-change','formatter-font-change','second-font-read','track-read-change'):
  assert [v for a,n,v in writes if a==FONTS+2*1600+4][-1]==1
  assert [v for a,n,v in writes if a==FONTS+29*1600+4][-1]==0
  controls['live_alignment_reset_retains_prior_font']=1
 if case.get('time_bits'):controls['exceptional_time_bits_and_fp_abi']=1
 if case['track'] not in range(7) or case['font'] not in (0,2,29) or case['resolution'] not in (0,1,2):controls['unchecked_index_and_wrap']=1
 if 'child_result' in case:controls['ignored_child_result']=1
 return controls
