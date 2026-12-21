"""Original callback values,NaN gates,block operations,ABI bugs and error prefixes."""
from collections import Counter
import math
from oracle import DATA,FRAME,STATE,ITEMS,LOCAL,CREDIT,PREVIEW,PUBLIC,page,item

def check(case,observation):
    controls=Counter(original_case=1);trace=observation['accesses'];final=observation['final']
    if 'cw' in case:controls['masked_fp_modes_and_live_values']=1
    calls=[e for e in trace if e[0]=='call'];writes=[e for e in trace if e[0]=='write']
    assert calls and calls[0]==['call','_Menu_UpdateCheatCodes',[]]
    assert [e[1:3] for e in trace if e[0]=='read'][:2]==[[CREDIT+4,4],[CREDIT,4]]
    controls['cheats_then_high_low_credit']=1
    if final['faults']:
        expected={'item':(8,4),'editor':(4,4)}
        address,width=expected[case['fault']] if case.get('fault') else (0x901000,1)
        assert final['faults']==[[19,address,width]] and final['result'] is None
        controls['first_fault_and_partial_state']=1
        if not case.get('fault'):controls['borrowed_caller_stack_boundary']=1
        return controls
    credit=1080. if case.get('effect')=='cheat-credit' else case.get('credit',0.)
    if credit>=1080.:
        assert final['result']==0x441 and calls==[['call','_Menu_UpdateCheatCodes',[]]]
        assert writes[:3]==[['write',CREDIT,4,0],['write',CREDIT+4,4,0],['write',PUBLIC['_g_menuPageRedrawRequired'],4,1]]
        controls['credit_suppression']=1
        return controls
    preview=case.get('preview',0.)
    if math.isnan(preview) or 0.<preview<1278.:
        assert final['result']==0x441
        assert [e[1] for e in calls]==['_Menu_UpdateCheatCodes','_Gfx_SetPaletteNative','_Audio_ResolveVoiceHandle','_Audio_ResolveVoiceHandle','_Audio_SilenceOutputThunk']
        assert calls[1][2]==[DATA+0xd000] and [e[2] for e in calls[2:4]]==[[1],[2]]
        at=next(i for i,e in enumerate(trace) if e[:3]==['read',PUBLIC['_g_menuPaletteBufferPrimary'],4])
        assert trace[at+1:at+3]==[['write',PREVIEW,4,0],['write',PREVIEW+4,4,0x4093f800]]
        for handle in (1,2):
            expected=[] if case.get('null_voice')==handle else [['write',DATA+0xb000+handle*64+16,4,0]]
            assert [e for e in writes if e[1]==DATA+0xb000+handle*64+16]==expected
        controls['palette_capture_before_timer_reset']=1;controls['two_voice_publications_and_frequency_null_checks']=1
        if math.isnan(preview):controls['preview_nan_suppresses']=1
        return controls
    if math.isnan(credit):assert final['result']==0;controls['credit_nan_continues']=1
    action=case.get('action',0);p=case.get('page',23)
    if p==8 and (action!=6 or case.get('network_mode',0)!=3 or case.get('network_count',1)<=0):
        assert final['result']==0x441 and len(calls)==1
        controls['network_confirmation_gate']=1
        return controls
    sounds=[e[2] for e in calls if e[1]=='_Menu_PlaySound']
    if p==15 and case.get('selection',0)==0 and case.get('track_maximum',2)==0 and abs(action)==3:
        assert final['result']==0x441 and sounds==[[0,2,65000,22000]]
        controls['disabled_track_error']=1
        return controls
    if p!=21 and 1<=abs(action)<=6:assert sounds and sounds[0]==[0,0 if abs(action)==6 else 1,50000,22000];controls['action_sound_values']=1
    if p==21 and action==6 and preview==0.:
        language=case.get('language',0);direction=-4 if case.get('df') else 4
        start=next(i for i,e in enumerate(trace) if e[:3]==['read',LOCAL+language*100,4])
        for i in range(25):
            read,write=trace[start+i*2:start+i*2+2]
            assert read[:3]==['read',LOCAL+language*100+i*direction,4] and write==['write',ITEMS+i*direction,4,read[3]]
        controls['localized_page_copy_and_direction']=1
        n=4-case.get('players',4)-(case.get('player_mode',0)!=0)
        if not case.get('df') and n<=4:
            cars=[car for car in range(11) if n>=0 and car not in (10,9,6,1)[:n]]
            assert ['write',PUBLIC['_g_menuAvailableCarCount'],4,len(cars)] in writes
            assert [e[3] for e in writes if PUBLIC['_g_menuCarNetworkState']<=e[1]<PUBLIC['_g_menuCarNetworkState']+44]==cars
            controls['original_car_exclusion_and_negative_count']=1
        if not case.get('df') and n in (5,8,9,19,20):
            expected={5:6,8:6,9:6,19:3,20:2}[n]
            assert ['write',PUBLIC['_g_menuAvailableCarCount'],4,expected] in writes
            controls['borrowed_return_argument_and_caller_bytes']=1
        names=[e[1] for e in calls]
        if case.get('intro'):
            assert names==['_Menu_UpdateCheatCodes','_Font_GetTextWidth','_Font_DrawText','_Menu_FlipScreen']+['_File_GetSize','_Crt_New','_File_ReadAt']*6+['_Menu_FlipScreen','_Menu_CdpOpenFile']
            runs=[i for i,e in enumerate(trace) if e==['write',FRAME,4,0]];assert len(runs)==2
            for start in runs:
                for i in range(16000):assert trace[start+i]==['write',FRAME+i*direction,4,0]
            controls['two_exact_frame_clears']=1;controls['six_file_calls_and_cdp_order']=1
            if case.get('effect')=='allocation-filename':
                sizes=[e for e in calls if e[1]=='_File_GetSize'];reads=[e for e in calls if e[1]=='_File_ReadAt']
                assert sizes[0][2][0]!=reads[0][2][0] and reads[0][2][0]==DATA+0xc000
                controls['filename_reloaded_after_allocation']=1
            if 'null_alloc' in case:assert [e for e in calls if e[1]=='_File_ReadAt'][case['null_alloc']][2][1]==0;controls['ignored_allocation_failure']=1
        else:assert names==['_Menu_UpdateCheatCodes','_Audio_FreeSampleEntry','_Menu_InitSceneResources'];controls['scene_path_call_order']=1
    if p==2 and action==6:
        value=((case.get('page2_selection',0)&0xffff)^1)&0xffff
        assert ['write',item(0,3)+26,2,value] in writes
        controls['selection_low_word_xor']=1
    if p==6 and abs(action) in (1,2):
        delay=case.get('delay',0)
        if delay:assert ['read',0x4791a8,8,0x4069000000000000] in trace
        controls['signed_delay_fp_comparison']=1
    if p in (13,14) and case.get('editor_mode')==3:controls['paired_binding_current_count_and_selected_skip']=1
    if case.get('df'):controls['backward_string_operations']=1
    if case.get('effect'):controls['modeled_child_state_effect']=1
    if 'cw' in case:controls['masked_fp_modes_and_live_values']=1
    return controls
