"""Independent loader reset/callback/free/forward-copy observations;original-only independent controls."""
import json
from collections import Counter
def check(c,observation):
 from oracle import OMIT,LISTS,COUNTS,CURSOR,PREFIX,TEXTURE_HEAD,HEAD,APPEND,PRIMITIVE,POINT,OUTPUT,TEXTURES,OTHER_TEXTURES,LINKS,OTHER_LINKS,ARRAYS
 o=json.loads(json.dumps(observation));t=o['accesses'];checked=Counter();expected=[(OMIT,0)]+[(LISTS+i*4,0) for i in range(5)]+[(COUNTS+i*4,0) for i in range(5)]+[(CURSOR,c.get('cursor',0x12345678)&0xffffffff),(PREFIX,c.get('prefix',0x23456789)&0xffffffff)]
 assert t[:13]==[['w',a,4,v] for a,v in expected],(c,t[:13],expected);checked['reset_publication_prefix']+=1
 if o['final']['outcome']!='returned':checked[o['final']['outcome']]+=1;return checked
 checked['returned']+=1
 omit=int(c.get('option_a',1)==0 or c.get('option_b',1)==0);writes=[s[3] for s in t if s[0]=='w' and s[1]==OMIT];assert writes==([0,1] if omit else [0]);checked['omit_option_logic']+=1
 calls=[s for s in t if s[0]=='call'];fixed=[('_Gfx_CopyPrimitiveDescriptor',[PRIMITIVE,7]),('_Gfx_CopyPrimitiveDescriptor',[POINT,2]),('_ChunkInput_ParseResourceEntries',[]),('_Gfx_FreePrimitiveOwnedFields',[POINT]),('_Gfx_FreePrimitiveOwnedFields',[PRIMITIVE]),('_Gfx_AppendResourceId',[LISTS+4,COUNTS+4,0]),('_Gfx_AppendResourceId',[LISTS+16,COUNTS+16,0]),('_Gfx_AppendResourceId',[LISTS+12,COUNTS+12,0]),('_Gfx_AppendResourceId',[LISTS+8,COUNTS+8,0])]
 assert [(s[1],s[2]) for s in calls[:9]]==fixed,(c,calls);checked['child_order_arguments']+=1
 n=c.get('links',3);base=LINKS
 if c.get('resource_head')==0:n=0
 if c.get('mode')=='links-at-first-append':n=2;base=OTHER_LINKS
 if 'resource_head' not in c or c['resource_head'] in [0,LINKS]:
  assert [(s[1],s[2]) for s in calls[9:]]==[('_free',[base+i*12]) for i in range(n)];checked['cached_next_free_order']+=1
 head_read=next(i for i,s in enumerate(t) if s[:3]==['r',TEXTURE_HEAD,4]);head_clear=next(i for i,s in enumerate(t) if s[:3]==['w',HEAD,4]);append_publish=next(i for i,s in enumerate(t) if s[:3]==['w',APPEND,4]);assert head_read<head_clear<append_publish;checked['texture_snapshot_before_link_reset']+=1
 if 'texture_head' not in c:
  texture_steps=[s for s in t[append_publish+1:] if s[0] in ['r','w']][:2*c.get('textures',3)]
  expected=[]
  for j in range(c.get('textures',3)):
   expected += [['w',TEXTURES+36*j+4,4,0],['r',TEXTURES+36*j+32,4,TEXTURES+36*(j+1) if j+1<c.get('textures',3) else 0]]
  assert texture_steps==expected,(c,texture_steps,expected);checked['identifier_clear_then_live_next']+=1
 output=c.get('output',OUTPUT);last_call=max(i for i,s in enumerate(t) if s[0]=='call');copy=[s for s in t[last_call+1:] if s[0] in ['r','w']];
 if not calls[9:]:
  assert copy[0]==['r',HEAD,4,0],(c,copy);copy=copy[1:];checked['empty_link_head_before_return']+=1
 assert len(copy)==10,(c,copy)
 for i in range(5):assert copy[2*i][:3]==['r',LISTS+4*i,4] and copy[2*i+1][:3]==['w',output+4*i,4] and copy[2*i][3]==copy[2*i+1][3],(c,copy)
 checked['forward_live_five_word_return']+=1
 if output==LISTS+4:
  assert len({copy[i][3] for i in range(1,10,2)})==1;checked['overlap_amplification']+=1
 assert o['final']['result']==output;checked['hidden_output_eax']+=1
 return checked
