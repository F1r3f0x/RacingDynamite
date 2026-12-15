"""Authenticate the two already-approved VC4.2 compiler runtime bodies."""
import json
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from table_init.contract import digest

def authenticate(root):
 archive=(toolchain(root)/'lib/LIBC.LIB').read_bytes()
 assert digest(archive)==json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files']['lib/LIBC.LIB']
 members={offset:raw for offset,_name,raw in archive_records(archive)}
 result={}
 for offset,member_sha,symbol,name,size,code_sha in (
  (359162,'e7d326d75a30de41279408e5781707ea6af792b720bd33bceef874bed32edc2c','__allmul','llmul.obj',52,'3d0898d998acc8af3ea17032ff56fd1b963c685b072f669c52d4b8267f9d0a78'),
  (361440,'3a6993f73f1c6f01677c13346ef5eb4b47bcddd109802c78fb350340e9b4989c','__aullshr','ullshr.obj',31,'909b1a39b7337f2fa8d8626167f578bf92643cf163ee37f401893b5b813db166')):
  raw=members[offset];assert digest(raw)==member_sha
  obj=Coff(raw);text,empty=obj.sections
  assert [(s['name'],s['section'],s['value']) for s in obj.symbols.values() if s['storage']==2 and s['section']>0]==[(symbol,1,0)]
  assert not text['relocations'] and not empty['size']
  code=text['data'];assert len(code)==size and digest(code)==code_sha
  result[symbol]=(name,code)
 return result
