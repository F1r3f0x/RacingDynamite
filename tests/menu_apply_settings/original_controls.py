"""Retail extraction,live operands,unchecked names,DF fills and fault prefixes."""
from collections import Counter
import struct
SETTINGS=0x4bf580;ITEMS=0x4be768;CARS=0x4be6e0;NAMES=0x47e560;DATA=0x710000

def signed(value):return value if value<0x80000000 else value-0x100000000

def check(case,observation):
    counts=Counter(original_case=1);trace=observation['accesses'];final=observation['final'];seed=case.get('seed',0x37)
    image=bytearray((seed+13*(i+16))&255 for i in range(1431))
    def put(offset,value):image[offset:offset+4]=struct.pack('<I',value&0xffffffff)
    put(4,0);put(8,case.get('old_difficulty',5));put(0x40,case.get('car_a',0));put(0x44,case.get('car_b',1));put(0x103,case.get('laps',3));put(0x68,case.get('second_active',3))
    length=case.get('custom_length',3);image[0xe4:0xe4+length+1]=b'Z'*length+b'\0'
    if case.get('map_fault'):put(0x40,(0xa00000-CARS)//4)
    initial=bytes(image)
    writes=[e for e in trace if e[0]=='write'];committed=writes[:-1] if final['faults'] and final['faults'][0][0]==22 else writes
    for _,address,width,value in committed:
        offset=address-SETTINGS;assert 0<=offset<=1431-width
        image[offset:offset+width]=value.to_bytes(width,'little')
    assert bytes.fromhex(final['settings'])==image
    assert not any(e[0] not in ('read','write','protection') for e in trace)
    counts['whole_object_and_opaque_bytes']=1
    # Each of25 pointer/selection/publication triples remains interleaved.
    cursor=0
    for i in range(25):
        pointer=0 if case.get('null_item')==i else SETTINGS+0x507-20 if i==24 and case.get('choice_alias') else DATA+i*32
        assert trace[cursor]==['read',ITEMS+4*i,4,pointer];cursor+=1
        if pointer==0:
            assert final['faults']==[[19,20,4]] and cursor==len(trace)
            counts['first_or_later_item_fault']=1
            return counts
        value={0:case.get('mode',1),2:case.get('split',0),3:case.get('difficulty',2),6:case.get('option',2)}.get(i,i)
        if i==24 and case.get('choice_alias'):value=case.get('mode',1)
        assert trace[cursor:cursor+2]==[['read',pointer+20,4,value&0xffffffff],['write',SETTINGS+0x507+i*4,4,value&0xffffffff]];cursor+=2
    counts['all25_interleaved_selections']=1
    if case.get('choice_alias'):counts['live_extraction_alias']=1
    first_car=next(i for i,e in enumerate(trace) if e[:3]==['read',SETTINGS+0x40,4])
    difficulty=case.get('difficulty',2)
    reads=[e for e in trace[cursor:first_car] if e[:3]==['read',SETTINGS+0x513,4]]
    expected_reads=difficulty+1 if 0<=difficulty<=3 else 4
    assert len(reads)==expected_reads
    changes=[e for e in trace[cursor:first_car] if e[:3]==['write',SETTINGS+8,4]]
    assert changes==([['write',SETTINGS+8,4,difficulty]] if 0<=difficulty<=3 else [])
    counts['invalid_difficulty_preserves_prior_value']=1
    selected=trace[first_car][3];split=trace[first_car+1][3];assert trace[first_car+1][:3]==['read',SETTINGS+4,4]
    if case.get('map_fault'):
        assert final['faults']==[[19,0xa00000,4]] and len(trace)==first_car+2
        counts['map_fault_after_split_capture']=1
        return counts
    address=(CARS+selected*4)&0xffffffff
    assert trace[first_car+2][:3]==['read',address,4]
    assert trace[first_car+3]==['write',SETTINGS+0x1c,4,trace[first_car+2][3]]
    counts['split_captured_before_map_and_car_publication']=1
    name_reads=[e for e in trace if e[0]=='read' and NAMES<=e[1]<NAMES+44]
    car1=((case.get('car_b',1)*3+seed)%case.get('car_modulus',8)) if split==1 else 1
    expected_ids=[car1,2,3,4,5,6,7]
    for i,event in enumerate(name_reads):
        car=expected_ids[i];pointer=0x47c680+(10-car)*4 if case.get('authentic_names') else DATA+0x2000+car*128
        if case.get('null_name') and i==0:pointer=0
        assert event==['read',NAMES+car*4,4,pointer]
    if not case.get('null_name'):
        at=trace.index(name_reads[0])+1
        if trace[at][0]=='protection':at+=1
        pointer=name_reads[0][3];direction=-1 if case.get('df') else 1;length_with_nul=0
        while True:
            event=trace[at+length_with_nul]
            assert event[:3]==['read',(pointer+direction*length_with_nul)&0xffffffff,1]
            length_with_nul+=1
            if event[3]==0:break
        # SCASB advances in the live direction;the original subtracts the
        # count afterward even when DF1 made that advance go backward.
        copy_source=(pointer+direction*length_with_nul-length_with_nul)&0xffffffff
        assert trace[at+length_with_nul][:3]==['read',copy_source,4 if length_with_nul>=4 else 1]
        counts['default_name_scan_count_and_copy_start']=1
        if case.get('df'):counts['backward_name_source_after_scan']=1
    if case.get('null_name'):
        assert len(name_reads)==1 and final['faults']==[[19,0,1]]
        counts['null_name_scan_fault']=1
        return counts
    if case.get('protect_destination'):
        assert len(name_reads)==1 and final['faults']==[[22,SETTINGS+0x7b,1 if case.get('df') else 4]]
        assert [e for e in trace if e[0]=='protection']==[['protection',SETTINGS&~4095,4096,1]]
        counts['first_name_store_fault_width_and_prefix']=1
        return counts
    assert len(name_reads)==7 and final['outcome']=='returned' and not final['faults'] and final['df']==bool(case.get('df'))
    counts['seven_default_names_and_actual_pointer_values']=1
    if case.get('authentic_names'):counts['authentic11_tags_and_live_preceding_word']=1
    # Both REP fills write six ones,following the original incoming DF.
    direction=-4 if case.get('df') else 4
    for offset in (0x50,0x167):
        pattern=[['write',SETTINGS+offset+i*direction,4,1] for i in range(6)]
        assert any(trace[i:i+6]==pattern for i in range(len(trace)-5))
    counts['two_exact_six_word_fills_with_df']=1
    # Read lap count,then live difficulty,before publishing wrapped subtraction.
    at,=[i for i,e in enumerate(trace) if e[:3]==['read',SETTINGS+0x103,4]]
    laps=trace[at][3];assert trace[at+1][:3]==['read',SETTINGS+8,4]
    assert trace[at+2]==['write',SETTINGS+0x107,4,(3-laps)&0xffffffff]
    assert trace[at+3]==['write',SETTINGS+0x153,4,2 if trace[at+1][3]==2 else 6]
    if trace[at+1][3]==2:
        assert trace[at+4][:3]==['read',SETTINGS+4,4]
        if trace[at+4][3]==0:assert trace[at+5]==['write',SETTINGS+0x153,4,1]
    counts['live_lap_difficulty_and_split_schedule']=1
    grid=[['write',SETTINGS+0x133+4*i,4,i] for i in range(8)]
    assert any(trace[i:i+8]==grid for i in range(at+3,len(trace)-7))
    assert trace[-3:]==[['read',CARS+48,4,(12*3+seed)%case.get('car_modulus',8)],['write',SETTINGS+0x197,4,(12*3+seed)%case.get('car_modulus',8)],['write',SETTINGS+0x58f,4,0]]
    counts['grid_mode_alias_and_dirty_publication']=1
    if not case.get('df'):
        expected_split=case.get('split',0)^1 if case.get('mode',1)==1 else 0
        def word(offset):return struct.unpack_from('<I',image,offset)[0]
        assert word(4)==expected_split
        assert word(8)==(difficulty if 0<=difficulty<=3 else case.get('old_difficulty',5))
        assert word(0x4c)==(case.get('second_active',3)&0xffffffff if expected_split==1 else 1)
        if expected_split==1:
            # A long default-name spill can change the custom source before
            # the later copy reads it. Recover that live input independently.
            before_copy=bytearray(initial);source=None
            for event in trace:
                if event[:3]==['read',SETTINGS+0xe4,1]:
                    end=before_copy.index(0,0xe4);source=bytes(before_copy[0xe4:end+1]);break
                if event[0]=='write':
                    _,address,width,value=event;offset=address-SETTINGS
                    before_copy[offset:offset+width]=value.to_bytes(width,'little')
            assert source is not None and image[0x7b:0x7b+len(source)]==source
            if source!=b'Z'*length+b'\0':counts['default_name_spill_changes_live_custom_source']=1
        counts['forward_options_and_unchecked_custom_name_spill']=1
    else:counts['backward_string_and_fill_side_effects']=1
    depth=case.get('depth',0)
    assert final['fp'][:3]==[case.get('cw',0x37f),6<<11 if depth else 0,0x0fff if depth else 0xffff]
    assert len(final['fp'])==3+depth
    assert tuple(tuple(value) for value in final['fp'][3:])==(((0xc000000000000000,0x3fff),(0xc000000000000000,0x4000)) if depth else ())
    counts['defined_fp_preserved']=1
    return counts
