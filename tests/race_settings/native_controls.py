"""Execute real original/C full completion caller and reject persisted-resolution mutation."""
import json,re
from port_records import ROOT
from table_init.contract import digest
from original_controls import render,boundary
from native_calls import install
from port_leaf_contract import native as native_images
def native(output,variants,report,fixture,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,runtime):
 header,reference=render(ROOT)
 (output/'reference.h').write_text(header);(output/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 source=fixture.read_bytes();driver=output/'native-fixture.c';driver.write_bytes(source)
 install(boundary,env)
 results=native_images(output,variants,report,driver,owner,caller_owner,caller_symbol,symbol,compiler,env,targets,{},runtime)
 for name,result in results.items():
  lines=(output/name/'run.log').read_text().splitlines()
  counts=[m.groups() for s in lines if (m:=re.fullmatch(r'settings-controls (\d+) original (\d+)',s))]
  failures=[m.groups() for s in lines if (m:=re.fullmatch(r'settings-failure (\d+) (\d+) (\d+)',s))]
  total=reference['total_cases']
  if name=='candidate':assert result['exit_code']==0 and counts==[(str(total),str(total))] and not failures
  else:assert name=='negative' and result['exit_code']==181 and not counts and failures==[('0','2','12')]
  io=[];directories=[]
  for path in sorted((output/name).glob('io*-*/ign_win.btz')):
   if path.is_dir():directories.append(str(path.relative_to(output)))
   else:
    data=path.read_bytes();assert len(data)==1431;io.append(dict(path=str(path.relative_to(output)),bytes=len(data),sha256=digest(data)))
  assert (len(io),len(directories))==((1296,96) if name=='candidate' else (2,0)),(name,len(io),len(directories))
  result['filesystem']=dict(files=io,directories=directories,scope='Retained owned per-phase filesystem outputs. Successful files1431 bytes;existing-directory cases returned with directory intact. Contents compared with live settings inside native fixture;file timestamps/metadata beyond directory-kind/length excluded.')
  result.update(counts=counts,failures=failures,original_reference=reference,reference_header_sha256=digest(header.encode()),native_original_completed_cases=total if name=='candidate' else 1,native_candidate_completed_cases=total if name=='candidate' else 0,fixture_source_sha256=digest(source),generated_driver_sha256=digest(driver.read_bytes()))
 return results
