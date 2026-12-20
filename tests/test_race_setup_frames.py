"""Native frame/data guards; synthetic metadata fixtures are never build inputs."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import race_setup_frames as f
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def debug_fixture(name, fields=None, flags=0x42101048, kind=7):
    """A code-free debug contribution with one undefined native owner."""
    r = f.REGIONS[name]
    payload = FPO.pack(*(fields or (0,r.size,0,r.arguments,0)))
    strings = name.encode()+b'\0'
    return (struct.pack('<HHIIIHH',0x14c,1,0,86,1,0,0) + b'.debug$F'
            + struct.pack('<IIIIIIHHI',0,0,16,60,76,0,1,0,flags) + payload
            + struct.pack('<IIH',0,0,kind)
            + struct.pack('<IIIhHBB',0,4,0,0,0x20,2,0)
            + struct.pack('<I',4+len(strings))+strings)


def text_fixture():
    obj = SimpleNamespace(
        symbols={0:dict(name=f.TEXT_SYMBOL,section=1,value=0)},
        sections=[dict(size=84,data=f.TEXT_BYTES,flags=0xc0400040,relocations=[])],
        operands=struct.pack('<III',0,48,48),
        refs=[(at,f.TEXT_SYMBOL,6) for at in [0,4,8]])
    obj.function=lambda _: (obj.operands,obj.refs)
    return obj


class RaceSetupFramesTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _,cls.original=load_target()
        cls.image=pefile.PE(data=cls.original)
        cls.rows=list(FPO.iter_unpack(debug_overlay(cls.original)[2]))
        cls.addresses={'_g_raceActiveRacerCount':0x553280,'_g_raceCountdownClearedFlag':0x553070,
                       '_g_joystickDevices':0x4ba9f0,'_g_NumRacers':0x6192f0,
                       '_g_WeatherType':0x553774,'_g_CurrentTrackIndex':0x552fc4,
                       '_g_weatherTick':0x563cf4,'_g_WeatherActive':0x552f30,
                       f.TEXT_SYMBOL:0x498f78}
        cls.codes={n:cls.image.get_data(r.rva,r.size) for n,r in f.REGIONS.items()}
        cls.symbols={n:dict(address=0x400000+r.rva,function=True,
                           owner=Path(r.source).stem+'.obj') for n,r in f.REGIONS.items()}
        cls.symbols[f.TEXT_SYMBOL]=dict(address=0x498f78,function=False,owner='weather_init.obj')

    def derive(self,name,code=None,addresses=None):
        return f.original_frame(name,self.codes[name] if code is None else code,
                                0x400000+f.REGIONS[name].rva,addresses or self.addresses)

    def owner(self,name,code=None):
        return SimpleNamespace(data=b'code-free debug fixture',
                               function=lambda _: (self.codes[name] if code is None else code,[]))

    def test_all_original_frames_follow_native_rows_and_argument_counts(self):
        self.assertEqual(len(f.REGIONS),5)
        self.assertEqual({n:self.derive(n) for n in f.REGIONS},
                         {n:f.frame_fields(n) for n in f.REGIONS})
        for n,r in f.REGIONS.items():self.assertIn((r.rva,*f.frame_fields(n)[1:]),self.rows)
        self.assertEqual(f.frame_fields(f.TORQUE),(0,734,19,9,0x140e))
        self.assertEqual(f.frame_fields(f.BOUNDS),(0,703,0,0,0x106))

    def test_original_entries_and_every_return_tail_are_required(self):
        md=Cs(CS_ARCH_X86,CS_MODE_32)
        for name,r in f.REGIONS.items():
            ins=list(md.disasm(self.codes[name],0))
            offsets=set(range(r.prologue))
            for index,i in enumerate(ins):
                if i.mnemonic=='ret':
                    for prev in ins[index-2:index+1]:offsets.update(range(prev.address,prev.address+prev.size))
            for off in offsets:
                raw=bytearray(self.codes[name]);raw[off]^=1
                with self.subTest(name=name,offset=off),self.assertRaises(ValueError):
                    self.derive(name,bytes(raw))

    def test_truncated_added_and_missing_returns_fail(self):
        for name,r in f.REGIONS.items():
            for code in [self.codes[name][:-1],self.codes[name]+b'\x90']:
                with self.subTest(name=name),self.assertRaises(ValueError):self.derive(name,code)
            raw=bytearray(self.codes[name]);raw[0]=0xc3
            with self.assertRaises(ValueError):self.derive(name,bytes(raw))
            raw=bytearray(self.codes[name]);raw[-1]=0x90
            with self.assertRaises(ValueError):self.derive(name,bytes(raw))

    def test_entry_global_and_interleaved_joystick_identity_is_required(self):
        for name,keys in [(f.RESET,['_g_raceActiveRacerCount','_g_raceCountdownClearedFlag','_g_joystickDevices']),
                          (f.AI,['_g_NumRacers']),(f.BOUNDS,['_g_WeatherType','_g_WeatherActive']),
                          (f.WEATHER,['_g_CurrentTrackIndex','_g_weatherTick','_g_WeatherType'])]:
            for key in keys:
                addresses=dict(self.addresses);addresses[key]+=4
                with self.subTest(name=name,key=key),self.assertRaises(ValueError):
                    self.derive(name,addresses=addresses)

    def test_binding_changes_only_qualified_debug_payload_fields(self):
        for name,r in f.REGIONS.items():
            raw=debug_fixture(name);frame=f.frame_fields(name)
            bound=f.bind_frames(raw,r.source,{name:frame});a,b=Coff(raw),Coff(bound)
            self.assertEqual(a.symbols,b.symbols)
            self.assertEqual(a.sections[0]['flags'],b.sections[0]['flags'])
            self.assertEqual(a.sections[0]['relocations'],b.sections[0]['relocations'])
            self.assertEqual(FPO.unpack(b.sections[0]['data']),frame)
            self.assertTrue({i for i,(x,y) in enumerate(zip(raw,bound)) if x!=y}<={68,69,70,71,74,75})
            self.assertEqual(len(raw),len(bound))

    def test_partial_foreign_changed_frames_and_compiler_placeholders_fail(self):
        for name,r in f.REGIONS.items():
            frame=f.frame_fields(name);raw=debug_fixture(name)
            for frames in [{},{name:frame,'foreign':frame}]:
                with self.assertRaisesRegex(ValueError,'every complete'):f.bind_frames(raw,r.source,frames)
            for field in range(5):
                changed=list(frame);changed[field]^=1
                with self.assertRaisesRegex(ValueError,'native layout'):
                    f.bind_frames(raw,r.source,{name:changed})
            for data in [debug_fixture(name,fields=frame),debug_fixture(name,flags=0x40101040),
                         debug_fixture(name,kind=6),debug_fixture(name,fields=(0,r.size-1,0,r.arguments,0))]:
                with self.assertRaises(ValueError):f.bind_frames(data,r.source,{name:frame})
        with self.assertRaises(ValueError):
            f.bind_frames(debug_fixture(f.TORQUE,fields=(0,734,0,0,0)),f.REGIONS[f.TORQUE].source,
                          {f.TORQUE:f.frame_fields(f.TORQUE)})

    def test_every_source_guard_requires_full_native_body(self):
        for name,r in f.REGIONS.items():
            with patch.object(f,'bind_frames',return_value=b'bound') as bind:
                self.assertEqual(f.verify_source(self.owner(name),r.source,self.original,self.addresses),
                                 {name:f.frame_fields(name)})
                bind.assert_called_once()
            for code in [self.codes[name][:-1],self.codes[name][:30]+b'\x90'+self.codes[name][31:]]:
                # Force a changed byte even when the selected instruction was already NOP.
                if code==self.codes[name]:code=code[:30]+b'\xcc'+code[31:]
                with self.assertRaisesRegex(ValueError,'complete matching'):
                    f.verify_source(self.owner(name,code),r.source,self.original,self.addresses)

    def test_changed_original_fpo_rows_fail_independently(self):
        debug=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        for name,r in f.REGIONS.items():
            index=next(i for i,row in enumerate(self.rows) if row[0]==r.rva)
            for field in [4,8,12,14]:
                raw=bytearray(self.original);raw[debug.PointerToRawData+16*index+field]^=1
                with self.subTest(name=name,field=field),self.assertRaisesRegex(ValueError,'FPO fields'):
                    f.verify_source(self.owner(name),r.source,bytes(raw),self.addresses)

    def test_adopted_scope_requires_all_five_complete_owners(self):
        expected={(r.source,n) for n,r in f.REGIONS.items()}
        self.assertFalse(f.require_scope({},set()))
        self.assertTrue(f.require_scope(dict.fromkeys(f.SOURCES),expected))
        for name,r in f.REGIONS.items():
            with self.assertRaisesRegex(ValueError,'all five'):
                f.require_scope(dict.fromkeys(f.SOURCES-{r.source}),expected)
            with self.assertRaisesRegex(ValueError,'all five'):
                f.require_scope(dict.fromkeys(f.SOURCES),expected-{(r.source,name)})

    def test_complete_writable_text_and_three_addends_are_required(self):
        result=f.verify_text_owner(text_fixture(),self.original,self.addresses)
        self.assertEqual((result['initialized_bytes'],result['native_references']),(84,3))
        for mutation in ['readonly','short','bytes','pointer','value','duplicate','missing']:
            obj=text_fixture()
            if mutation=='readonly':obj.sections[0]['flags']=0x40400040
            elif mutation=='short':obj.sections[0]['size']=83
            elif mutation=='bytes':obj.sections[0]['data']=obj.sections[0]['data'][:-1]+b'!'
            elif mutation=='pointer':obj.sections[0]['relocations']=[(0,0,6)]
            elif mutation=='value':obj.symbols[0]['value']=4
            elif mutation=='duplicate':obj.symbols[1]=dict(obj.symbols[0])
            else:obj.symbols.clear()
            with self.subTest(mutation=mutation),self.assertRaises(ValueError):
                f.verify_text_owner(obj,self.original,self.addresses)
        with self.assertRaises(ValueError):
            f.verify_text_owner(text_fixture(),self.original,dict(self.addresses,**{f.TEXT_SYMBOL:0x498f7c}))

    def test_text_pointer_operand_shape_and_addends_fail_closed(self):
        for mutation in ['count','kind','addend','symbol','bounds']:
            obj=text_fixture()
            if mutation=='count':obj.refs.pop()
            elif mutation=='kind':obj.refs[0]=(0,f.TEXT_SYMBOL,20)
            elif mutation=='addend':obj.operands=struct.pack('<III',0,47,48)
            elif mutation=='symbol':obj.refs[0]=(0,'foreign',6)
            else:obj.refs[0]=(12,f.TEXT_SYMBOL,6)
            with self.subTest(mutation=mutation),self.assertRaises(ValueError):
                f.verify_text_owner(obj,self.original,self.addresses)

    def test_retired_foreign_and_duplicate_text_payloads_fail(self):
        for name in f.RETIRED:
            obj=text_fixture();obj.symbols[1]=dict(name=name,section=1,value=0)
            with self.assertRaises(ValueError):f.check_text_duplicates(obj,f.TEXT_SOURCE)
        with self.assertRaises(ValueError):f.check_text_duplicates(text_fixture(),'foreign.c')
        obj=text_fixture();obj.sections.append(dict(data=f.TEXT[0],size=48,flags=0xc0400040,relocations=[]))
        with self.assertRaises(ValueError):f.check_text_duplicates(obj,f.TEXT_SOURCE)
        empty=SimpleNamespace(symbols={},sections=[])
        f.check_text_duplicates(empty,'foreign.c')

    def test_reference_map_checks_all_actual_native_frames_and_text(self):
        result=f.verify_linked(self.original,self.original,self.symbols)
        self.assertEqual(len(result),6)
        for name in [*f.REGIONS,f.TEXT_SYMBOL]:
            for field,value in [('address',self.symbols[name]['address']+1),('owner','foreign.obj'),
                                ('function',not self.symbols[name]['function'])]:
                symbols=deepcopy(self.symbols);symbols[name][field]=value
                with self.subTest(name=name,field=field),self.assertRaises(ValueError):
                    f.verify_linked(self.original,self.original,symbols)

    def test_linked_text_bytes_writability_and_pointer_relocations_are_required(self):
        offset=self.image.get_offset_from_rva(f.TEXT_RVA)
        raw=bytearray(self.original);raw[offset+83]=1
        with self.assertRaises(ValueError):f.verify_linked(self.original,bytes(raw),self.symbols)
        raw=bytearray(self.original);section=self.image.get_section_by_rva(f.TEXT_RVA)
        struct.pack_into('<I',raw,section.get_file_offset()+36,0x40000040)
        with self.assertRaises(ValueError):f.verify_linked(self.original,bytes(raw),self.symbols)
        raw=bytearray(self.original);block=self.image.DIRECTORY_ENTRY_BASERELOC[0].struct.get_file_offset()
        struct.pack_into('<I',raw,block,f.TEXT_RVA&~0xfff)
        struct.pack_into('<H',raw,block+8,0x3000|(f.TEXT_RVA&0xfff))
        with self.assertRaisesRegex(ValueError,'pointer relocation'):
            f.verify_linked(self.original,bytes(raw),self.symbols)
