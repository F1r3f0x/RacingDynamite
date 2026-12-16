"""Independent step,conversion,drain,callback and exit-schedule observations."""
from collections import Counter
import math,struct
from oracle import STATE,STEP,DELTA,FRAC,DISTANCE,FIRST,PAGE

def signed(value):return value if value<0x80000000 else value-0x100000000

def conversion(value):
    # The locked CRT converts to int64;this caller consumes its signed low word.
    whole=math.trunc(value) if math.isfinite(value) and -(1<<63)<=value<(1<<63) else -(1<<63)
    return signed(whole&0xffffffff)

def check(case,observation):
    result=Counter(original_case=1);trace=observation['accesses'];final=observation['final']
    assert trace[:3]==[['read',STATE+0x2d0,4,PAGE],['read',PAGE+20,4,case.get('selection',7)],['write',STATE+0x104,4,case.get('selection',7)]]
    calls=[e[1] for e in trace if e[0]=='call'];assert calls[0]=='_Menu_GetVehiclePreviewDeltaTime'
    result['selection_before_clock']=1
    steps=[(i,e) for i,e in enumerate(trace) if e[:3]==['write',STEP,4]]
    assert steps and steps[0][1][3]==0 and trace[steps[0][0]-1][:3]==['read',DELTA,8]
    for i,e in steps[1:]:
        assert trace[i-2][:3]==['read',DELTA,8] and trace[i-1][:3]==['read',STEP,4]
        assert e[3]==(trace[i-1][3]+1)&0xffffffff
    result['time_capture_before_index_publication']=1
    full=[i for i,e in enumerate(trace) if e[:3]==['write',FRAC,4]]
    for i in full:assert trace[i][3]==0 and trace[i+1]==['write',FRAC+4,4,0x3ff00000]
    if full:result['full_step_word_pair']=1
    changed=[e for e in trace if e[:3]==['write',STATE+0x36e,4]]
    assert changed==([] if case.get('first',1) else [['write',STATE+0x36e,4,0]])
    result['first_frame_change_flag']=1
    if final['outcome']=='bounded':
        assert len(steps)==17 and final['result'] is None and final['fp'] is None
        assert '_Menu_PollAudio' not in calls and not any(e[:3]==['write',FIRST,4] for e in trace)
        result['semantic_execution_prefix']=1
        return result
    assert final['outcome']=='returned' and not final['faults']
    delta=struct.unpack('<d',bytes.fromhex(final['state']['delta']))[0];whole=conversion(delta)
    count=max(0,whole+1);assert final['state']['step']==count and len(steps)==count+1
    assert final['state']['distance']==max(0,case.get('distance',50)-25*count)
    result['inclusive_truncated_step_count']=1;result['distance_drain_and_clamp']=1
    if count and math.isfinite(delta) and 'cw' not in case:
        assert bytes.fromhex(final['state']['fraction'])==struct.pack('<d',delta-whole)
        result['fractional_last_step']=1
    controls=calls.count('_Menu_ProcessControls')
    if case.get('distance',50)<=0 and count:assert controls==count
    elif case.get('distance',50)>0:assert controls==max(0,count-(case['distance']+24)//25)
    result['controls_only_after_distance_drain']=1
    suffix=[n for n in calls if n not in ('_Menu_GetVehiclePreviewDeltaTime','_Menu_ProcessControls')]
    if case.get('exit'):
        assert final['result']==0xffffffff and not suffix
        assert [e for e in trace if e[:3]==['write',STATE+0x16c,4]]==[['write',STATE+0x16c,4,0]]
        assert not any(e[:3]==['write',FIRST,4] for e in trace)
        result['exit_after_steps_preserves_first_frame']=1
    else:
        expected=['_Menu_PollAudio','_Menu_SaveVehiclePreviewState']
        if case.get('callback'):expected+=['callback','_Menu_SaveVehiclePreviewState']
        assert final['result']==1 and suffix==expected and trace[-1]==['write',FIRST,4,0]
        result['poll_save_callback_save_schedule']=1;result['normal_return_clears_first_frame']=1
    if case.get('effect'):result['live_control_effect']=1
    if 'cw' in case:result['masked_fp_modes_and_live_values']=1
    if not math.isfinite(delta) or whole<0:result['exceptional_conversion_or_negative_time']=1
    return result
