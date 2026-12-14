#ifndef IGNITION_AUDIO_H
#define IGNITION_AUDIO_H

#ifndef _CRTIMP
#define _CRTIMP
#endif
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stddef.h>

#pragma pack(push, 4)

typedef struct SoundRequest {
    int32_t bank_index;
    int32_t group_index;
    int32_t sample_index;
    int32_t loop_remaining;
    int32_t volume;
    int32_t frequency;
    int32_t priority_bias;
    int32_t retention_mode;
} SoundRequest;

typedef struct SoundSample {
    uint8_t *data;
    int32_t length;
    int32_t loop_start;
    int32_t loop_length;
    uint8_t envelope[64];
    int32_t bits_per_sample;
    int32_t sample_rate;
    uint32_t chunk_reciprocal;
    int32_t envelope_shift;
} SoundSample;

typedef struct SoundVoice {
    SoundSample *sample;
    int32_t position_int;
    uint32_t position_frac;
    int32_t volume;
    int32_t frequency;
    int32_t loop_remaining;
    int32_t priority_bias;
    int32_t retention_mode;
    struct SoundVoice *next_active;
} SoundVoice;

typedef struct SoundVoicePool {
    SoundVoice *active_head;
    SoundVoice voices[256];
    SoundVoice *free_stack[256];
    int32_t free_count;
    int32_t master_volume;
} SoundVoicePool;

typedef struct AudioMixerBinding {
    int16_t *volume_table;
    int32_t sample_rate;
    int32_t master_volume;
} AudioMixerBinding;

typedef struct AudioMixScratch {
    int32_t requested_count;
    int16_t *destination;
    SoundVoice *voice;
    const volatile AudioMixerBinding *binding;
    uint32_t chunk_count;
    uint32_t step_integer;
    uint32_t step_fraction;
    uint8_t *source_base;
} AudioMixScratch;

typedef struct AudioMixRowCursor {
    uint8_t *sample_position;
    int16_t *output;
    uint32_t count;
    uint32_t table_half_index;
    uint32_t fraction;
} AudioMixRowCursor;
#pragma pack(pop)

typedef char Audio_Request32[(sizeof(SoundRequest) == 32) ? 1 : -1];
typedef char Audio_Sample96[(sizeof(SoundSample) == 96) ? 1 : -1];
typedef char Audio_Voice36[(sizeof(SoundVoice) == 36) ? 1 : -1];
typedef char Audio_Pool10252[(sizeof(SoundVoicePool) == 10252) ? 1 : -1];
typedef char Audio_VoiceLoop14[(offsetof(SoundVoice, loop_remaining) == 0x14) ? 1 : -1];
typedef char Audio_VoicePriority18[(offsetof(SoundVoice, priority_bias) == 0x18) ? 1 : -1];
typedef char Audio_SampleLoop8[(offsetof(SoundSample, loop_start) == 8 && offsetof(SoundSample, loop_length) == 12) ? 1 : -1];
typedef char Audio_Binding12[(sizeof(AudioMixerBinding) == 12 && offsetof(AudioMixerBinding, sample_rate) == 4 && offsetof(AudioMixerBinding, master_volume) == 8) ? 1 : -1];
typedef char Audio_RowCursor20[(sizeof(AudioMixRowCursor) == 20) ? 1 : -1];
typedef char Audio_Scratch32[(sizeof(AudioMixScratch) == 32 && offsetof(AudioMixScratch, source_base) == 28) ? 1 : -1];
extern volatile AudioMixerBinding g_mixerBinding; /* VA0x005203F8..0x00520403 */
extern volatile AudioMixScratch g_mixerVoiceScratch; /* VA0x004BB06C..0x004BB08B */
#define g_mixerVolumeTable (g_mixerBinding.volume_table)
#define g_mixerSampleRate (g_mixerBinding.sample_rate)
#define g_mixerMasterVolume (g_mixerBinding.master_volume)
/* Private assembly entries: the retained typed C declarations describe the
 * logical inputs/legacy cursor view, not a callable stack ABI. Only inline
 * assembler may call these symbols; the public wrapper is the C interface.
 * Kernel: ESI voice, EBX output, EAX count, EDI binding.
 * Chunk: ESI voice, EDI binding, EAX source; preserves all GP registers.
 * Row: ESI source, EDI output, EDX fraction, EBX half-table index, ECX count;
 * returns advanced ESI/EDX, clobbers EAX/EBX/ECX/EDI/EBP, reads no cursor.
 * Formal parameter names/types stay intact for existing analysis consumers. */
void Audio_MixVoiceKernel(volatile SoundVoice *voice, int16_t *output, int32_t count, const volatile AudioMixerBinding *binding);
void Audio_MixVoiceChunk(volatile SoundVoice *voice, const volatile AudioMixerBinding *binding, uint8_t *source_data);
void Audio_MixSampleRow(AudioMixRowCursor *cursor);

extern char g_cdAudioReturnString[256]; /* VA 0x0050EF70 */
extern int32_t g_cdPlayEndFrame; /* VA 0x004BA7B0 */
extern int32_t g_cdLastLengthRaw; /* VA 0x004BA7B4 */
extern char g_cdTrackPosCommandA[36]; /* VA 0x004BA7B8 */
extern char g_cdSeekCommand[32]; /* VA 0x004BA7E0 */
extern char g_cdTrackPosCommandB[36]; /* VA 0x004BA800 */
extern char g_cdPlayCommand[40]; /* VA 0x004BA828 */
extern volatile int32_t g_cdAudioMediaPresent; /* VA 0x0050EF4C */
extern int32_t g_cdDiscChanged; /* VA 0x0050EF50 */
extern int32_t g_cdCurrentFrame; /* VA 0x0050EF54 */
extern int32_t g_cdTrackElapsedFrames; /* VA 0x0050EF58 */
extern int32_t g_cdCurrentTrack; /* VA 0x0050EF5C */
extern int32_t g_cdIsPlaying; /* VA 0x0050EF60 */
extern uint8_t g_cdTrackElapsedMinutes; /* VA 0x0050EF64 */
extern uint8_t g_cdTrackElapsedSeconds; /* VA 0x0050EF65 */
extern uint8_t g_cdTrackElapsedFramePart; /* VA 0x0050EF66 */
extern uint8_t g_cdTotalMinutes; /* VA 0x0050EF67 */
extern uint8_t g_cdTotalSeconds; /* VA 0x0050EF68 */
extern uint8_t g_cdTotalFramePart; /* VA 0x0050EF69 */
extern int32_t g_cdTrackCount; /* VA 0x0050F070 */
extern int32_t g_cdTrackStartFrames[150]; /* VA 0x0050F074 */
extern int32_t g_cdTrackLengths[150]; /* VA 0x0050F2CC */
extern int32_t g_soundInitialized; /* VA 0x004BA7A4 */
extern int32_t g_soundDisabled; /* VA 0x0050ED40 */
extern int16_t g_voiceGenerationIds[256]; /* VA 0x0050ED48 */
extern SoundSample ***g_soundSampleBanks[8]; /* VA 0x0050F528 */
extern SoundVoicePool g_voicePool; /* VA 0x0063CAA0 */
#define g_activeVoiceHead (g_voicePool.active_head)
#define g_soundVoices (g_voicePool.voices)
#define g_freeVoiceStack (g_voicePool.free_stack)
#define g_freeVoiceCount (g_voicePool.free_count)
#define g_soundMasterVolume (g_voicePool.master_volume)
extern int32_t g_mixerRightClearFlag; /* VA 0x005203D0 */
extern int32_t g_mixerSamplesPerTick; /* VA 0x005203D4 */
extern int32_t g_mixerChannels; /* VA 0x005203D8 */
extern int16_t *g_mixerMonoOrLeftBuffer; /* VA 0x005203DC */
extern int16_t *g_mixerSurroundBuffer; /* VA 0x005203E0 */
extern void *g_mixerVolumeTableRaw; /* VA 0x005203E4 */
extern int32_t g_mixerStepDivisor; /* VA 0x005203E8 */
extern int32_t g_mixerSurroundClearFlag; /* VA 0x005203EC */
extern uint8_t g_mixerFormatFlags; /* VA 0x005203F0 */
extern int32_t g_mixerMaxVoices; /* VA 0x005203F4 */
extern int32_t g_mixerOutputBufferBytes; /* VA 0x00520404 */
extern int32_t g_mixerBitsPerSample; /* VA 0x00520408 */
extern void *g_mixerScratchRaw; /* VA 0x0052040C */
extern int32_t g_mixerLeftClearFlag; /* VA 0x00520410 */
extern int16_t *g_mixerRightBuffer; /* VA 0x00520414 */
extern int16_t g_mixerConfigMaxVoices; /* VA 0x0063C670 */
extern int16_t g_mixerConfigChannels; /* VA 0x0063C672 */
extern int32_t g_mixerConfigSampleRate; /* VA 0x0063C674 */
extern int32_t g_mixerConfigBitsPerSample; /* VA 0x0063C678 */
extern int32_t g_mixerConfigFlags; /* VA 0x0063C67C */
extern int32_t g_mixerConfigSamplesPerTick; /* VA 0x0063C680 */
extern int32_t g_mixerConfigOutputBufferBytes; /* VA 0x0063C684 */

int32_t Audio_InitSoundRequest(SoundRequest *req);
int32_t Audio_PlaySoundRequest(const SoundRequest *req);
SoundVoice *Audio_ResolveVoiceHandle(int32_t handle);
int32_t Audio_SetMasterVolume(int32_t volume);
int32_t Audio_IsCDPlaying(void);
int32_t Audio_CheckCDMediaPresent(void);
int32_t Audio_SetCDAudioEnabled(int32_t mode);
int32_t Audio_SeekCDTrack(int32_t track);
int32_t Audio_SeekCDFrame(int32_t frame);
int32_t Audio_InitCDTracks(void);
int32_t Audio_PlayWholeCD(void);
int32_t Audio_PlayCDTrack(int32_t track);
int32_t Audio_PlayCDTrackRange(int32_t first_track, int32_t last_track);
int32_t Audio_PlayCDFrames(int32_t start_frame, int32_t length_frames);
int32_t Audio_StopCD(void);
int32_t Audio_ResumeCD(void);
int32_t Audio_NoopCD(void);
int32_t Audio_OpenCD(void);
int32_t Audio_CloseCD(void);
int32_t Audio_EjectCD(void);
int32_t Audio_ParseMSFFrames(const char *str);
int32_t Audio_ParseMSFPacked(const char *str);
int32_t Audio_FormatMSF(int32_t frames, char *out_str);
/* Low word of 2^32 / divisor; a zero divisor faults on the Windows target. */
uint32_t Audio_ComputeReciprocal32(uint32_t divisor);
SoundSample ****Audio_InitSampleBanks(void);
int32_t Audio_FreeAllSampleBanks(void);
int32_t Audio_FreeSampleBank(int32_t bank_index);
int32_t Audio_FreeSampleBankGroup(int32_t bank_index, int32_t group_index);
int32_t Audio_FreeSampleEntry(int32_t bank_index, int32_t group_index, int32_t sample_index);
SoundSample *Audio_GetSample(int32_t bank_index, int32_t group_index, int32_t sample_index);
SoundSample *Audio_AllocSample(int32_t data_bytes);
int32_t Audio_StoreSample(int32_t bank_index, int32_t group_index, int32_t sample_index, SoundSample *sample);
int32_t Audio_InitOrResetSampleBank(int32_t bank_index);
int32_t Audio_InitOrResetSampleGroup(int32_t bank_index, int32_t group_index);
int32_t Audio_FreeSampleGroup(SoundSample **group);
int32_t Audio_FreeSample(SoundSample *sample);
int32_t Audio_ConvertSampleSign(SoundSample *sample);
int32_t Audio_BuildSampleEnvelope(SoundSample *sample);
uint32_t Audio_AdvanceVoiceCursor(uint32_t frequency, uint32_t *pos_int, uint32_t *pos_frac, uint32_t divisor);
uint32_t Audio_MulHighU32(uint32_t a, uint32_t b);
int32_t Audio_InitMixerBuffers(void);
int32_t Audio_FreeMixerBuffers(void);
int32_t Audio_InitVoicePool(SoundVoicePool *pool);
void Audio_BuildMixerVolumeTable(volatile int32_t step);
void Audio_ClearMixerScratchBuffers(void);
int32_t Audio_ReclaimFinishedVoices(SoundVoicePool *pool);
int32_t Audio_SortVoicesByPriority(SoundVoicePool *pool);
int32_t Audio_MixCallback(void);

typedef struct SoundInitConfig {
    int32_t latency_ticks;
    int32_t channels;
    int16_t max_voices;
    int16_t reserved_0a;
} SoundInitConfig;

typedef struct SoundLockInfo {
    void *ptr1;
    void *ptr2;
    uint32_t samples1;
    uint32_t samples2;
} SoundLockInfo;

/* Original DirectSound 1 layouts: PCMWAVEFORMAT16, DSBUFFERDESC20. */
#pragma pack(push, 4)
typedef struct AudioPCMFormat {
    uint16_t tag;
    uint16_t channels;
    uint32_t sample_rate;
    uint32_t bytes_per_second;
    uint16_t block_align;
    uint16_t bits_per_sample;
} AudioPCMFormat;
typedef struct AudioDSBufferDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t buffer_bytes;
    uint32_t reserved;
    AudioPCMFormat *format;
} AudioDSBufferDesc;
typedef struct AudioDSBufferCaps {
    uint32_t size;
    uint32_t flags;
    uint32_t buffer_bytes;
    uint32_t unlock_transfer_rate;
    uint32_t play_cpu_overhead;
} AudioDSBufferCaps;
typedef struct AudioDSCaps {
    uint32_t size;
    uint32_t flags;
    uint32_t remaining[22];
} AudioDSCaps;
#pragma pack(pop)
typedef char Audio_PCM16[(sizeof(AudioPCMFormat) == 16) ? 1 : -1];
typedef char Audio_Desc20[(sizeof(AudioDSBufferDesc) == 20) ? 1 : -1];
typedef char Audio_BufferCaps20[(sizeof(AudioDSBufferCaps) == 20) ? 1 : -1];
typedef char Audio_DeviceCaps96[(sizeof(AudioDSCaps) == 96) ? 1 : -1];
struct AudioDSBuffer;
typedef struct AudioDSObjectVtbl {
    void *QueryInterface;
    void *AddRef;
    uint32_t (__stdcall *Release)(void *self);
    int32_t (__stdcall *CreateSoundBuffer)(void *self, const AudioDSBufferDesc *desc,
        struct AudioDSBuffer **buffer, void *outer);
    int32_t (__stdcall *GetCaps)(void *self, AudioDSCaps *caps);
    void *DuplicateSoundBuffer;
    int32_t (__stdcall *SetCooperativeLevel)(void *self, HWND window, uint32_t level);
    void *Compact;
    void *GetSpeakerConfig;
    void *SetSpeakerConfig;
    void *Initialize;
} AudioDSObjectVtbl;
typedef struct AudioDSObject {
    const AudioDSObjectVtbl *lpVtbl;
} AudioDSObject;

typedef struct AudioDSBufferVtbl {
    void *QueryInterface;
    void *AddRef;
    uint32_t (__stdcall *Release)(void *self);
    int32_t (__stdcall *GetCaps)(void *self, AudioDSBufferCaps *caps);
    int32_t (__stdcall *GetCurrentPosition)(void *self, uint32_t *play_cursor, uint32_t *write_cursor);
    void *GetFormat;
    void *GetVolume;
    void *GetPan;
    void *GetFrequency;
    void *GetStatus;
    void *Initialize;
    int32_t (__stdcall *Lock)(void *self, uint32_t write_cursor, uint32_t write_bytes, void **ptr1, uint32_t *bytes1, void **ptr2, uint32_t *bytes2, uint32_t flags);
    int32_t (__stdcall *Play)(void *self, uint32_t res1, uint32_t res2, uint32_t flags);
    void *SetCurrentPosition;
    int32_t (__stdcall *SetFormat)(void *self, const AudioPCMFormat *format);
    void *SetVolume;
    void *SetPan;
    void *SetFrequency;
    int32_t (__stdcall *Stop)(void *self);
    int32_t (__stdcall *Unlock)(void *self, void *ptr1, uint32_t bytes1, void *ptr2, uint32_t bytes2);
    int32_t (__stdcall *Restore)(void *self);
} AudioDSBufferVtbl;

typedef struct AudioDSBuffer {
    const AudioDSBufferVtbl *lpVtbl;
} AudioDSBuffer;

typedef char Audio_DeviceCooperative18[(offsetof(AudioDSObjectVtbl, SetCooperativeLevel) == 0x18) ? 1 : -1];
typedef char Audio_DeviceCreate0C[(offsetof(AudioDSObjectVtbl, CreateSoundBuffer) == 0x0c) ? 1 : -1];
typedef char Audio_BufferFormat38[(offsetof(AudioDSBufferVtbl, SetFormat) == 0x38) ? 1 : -1];
typedef char Audio_BufferCaps0C[(offsetof(AudioDSBufferVtbl, GetCaps) == 0x0c) ? 1 : -1];
typedef char Audio_DescriptorFormat10[(offsetof(AudioDSBufferDesc, format) == 0x10) ? 1 : -1];

extern int32_t g_dsIsPlaying; /* VA 0x004BAD48 */
extern int32_t g_dsInitialized; /* VA 0x004BAD4C */
extern SoundSample ****g_soundSampleBanksPtr; /* VA 0x0050ED44 */
extern int32_t g_dsLeadBytes; /* VA 0x00520418 */
extern int32_t g_dsTargetCursor; /* VA 0x0052041C */
extern int32_t g_dsWriteCursor; /* VA 0x00520420 */
extern void *g_dsLockPtr1; /* VA 0x00520424 */
extern void *g_dsLockPtr2; /* VA 0x00520428 */
extern int32_t g_dsUsePrimaryOnly; /* VA 0x0052042C */
extern int32_t g_dsLastError; /* VA 0x00520430 */
extern int32_t g_dsNextWriteOffset; /* VA 0x00520434 */
extern int32_t g_dsPlayCursor; /* VA 0x00520438 */
extern uint32_t g_dsLockBytes1; /* VA 0x0052043C */
extern uint32_t g_dsLockBytes2; /* VA 0x00520440 */
extern int32_t g_dsBlockAlign; /* VA 0x00520444 */
extern int32_t g_dsBufferByteSize; /* VA 0x00520448 */
extern AudioDSObject *g_dsObject; /* VA 0x0063C614 */
extern int32_t g_dsSampleRate; /* VA 0x0063C620 */
extern int32_t g_dsBitsPerSample; /* VA 0x0063C624 */
extern int32_t g_dsChannelFlags; /* VA 0x0063C628 */
extern int32_t g_dsSamplesPerTick; /* VA 0x0063C62C */
extern int32_t g_dsBytesPerSampleFlag; /* VA 0x0063C630 */
extern int32_t g_dsOpaqueMode; /* VA 0x0063C634; initializer stores4 */
extern int32_t g_dsLatencyTicks; /* VA 0x0063C638 */
extern int32_t g_dsRequestedChannels; /* VA 0x0063C63C */
extern AudioDSBuffer *g_dsSecondaryBuffer; /* VA 0x0063C640 */
extern SoundLockInfo g_dsLockInfo; /* VA 0x0063C650 */
extern AudioDSBuffer *g_dsPrimaryBuffer; /* VA 0x0063C660 */

int32_t Audio_InitSoundSystem(const SoundInitConfig *cfg);
int32_t Audio_ShutdownSoundSystem(void);
int32_t Audio_SilenceOutputThunk(void);
int32_t Audio_SuspendSound(void);
int32_t Audio_ResumeSound(void);
int32_t Audio_MixPoolToOutput(const SoundLockInfo *lock_info, SoundVoicePool *pool);
int32_t Audio_ProcessVoiceList(SoundVoice *head);
int32_t Audio_SilenceDirectSoundBuffer(void);
SoundLockInfo *Audio_LockDirectSoundBuffer(void);
int32_t Audio_UnlockDirectSoundBuffer(void);
int32_t Audio_ShutdownDirectSound(void);
int32_t Audio_InitDirectSound(void);
void Audio_MixVoiceIntoBuffer(SoundVoice *voice, int16_t *out_buf, int32_t sample_count, const volatile AudioMixerBinding *binding);
int32_t Audio_ConvertScratchToOutput(void *dst, uint32_t sample_count, uint32_t src_offset);

extern char g_soundExtensionGusPat[12]; /* VA 0x004BA9B4 */
extern char g_soundExtensionXi[4];     /* VA 0x004BA9C0 */
extern char g_soundExtensionRw8[8];    /* VA 0x004BA9C4 */
extern char g_soundExtensionPat[8];    /* VA 0x004BA9CC */
extern char g_soundExtensionWav[8];    /* VA 0x004BA9D4 */
extern char g_soundSearchAll[8];       /* VA 0x004BA9DC */

int32_t Audio_LoadPatSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);
int32_t Audio_LoadXiSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);
int32_t Audio_LoadRawSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);
int32_t Audio_LoadWavSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index);
int32_t Audio_LoadSampleGroup(const char *dir_path, int32_t bank_index, int32_t group_index);
int32_t Audio_LoadSampleBank(const char *base_dir, int32_t bank_index);

#endif /* IGNITION_AUDIO_H */
