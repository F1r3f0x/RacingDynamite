#include "audio.h"
#include <stddef.h>

void *malloc(size_t size);
void free(void *ptr);
int atoi(const char *str);
char *_itoa(int value, char *str, int radix);
char *strstr(const char *haystack, const char *needle);

/* Canonical writable MCI texts; old literal backing is retired in place. */
extern char g_cdStatusMediaPresent[29];
extern char g_cdStatusLength[22];
extern char g_cdStatusPosition[24];
extern char g_cdStatusCurrentTrack[29];
extern char g_cdStatusTrackCount[32];
extern char g_cdAudioReturnString[256]; /* VA 0x0050EF70 */

extern int32_t g_cdTrackCount; /* VA 0x0050F070 */
extern int32_t g_cdTrackStartFrames[150]; /* VA 0x0050F074 */
extern int32_t g_cdTrackLengths[150]; /* VA 0x0050F2CC */
typedef char Audio_CdTrackTableSpan[(sizeof(g_cdTrackStartFrames) == 600 &&
    sizeof(g_cdTrackLengths) == 600) ? 1 : -1];

/*
 * @original Audio_IsCDPlaying (IGN_WIN.EXE @ 0x00457B10, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_IsCDPlaying(void) {
    if (mciSendStringA("status cdaudio mode", (LPSTR)g_cdAudioReturnString, 256, NULL) != 0) {
        return 0;
    }
    return strstr(g_cdAudioReturnString, "playing") != NULL;
}

/*
 * @original Audio_ParseMSFFrames (IGN_WIN.EXE @ 0x004580E0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ParseMSFFrames(const char *str) {
    uint32_t packed;
    int32_t minutes;
    int32_t seconds;
    int32_t frames;

    while (*str < '0' && *str > '9') {
        str++;
    }
    packed = (uint32_t)(atoi(str) << 16);
    while (*str++ != ':') {
    }
    packed += (uint32_t)(atoi(str) << 8);
    while (*str++ != ':') {
    }
    packed += (uint32_t)atoi(str);
    minutes = (int32_t)((packed >> 16) & 0xFFU);
    seconds = (int32_t)((packed >> 8) & 0xFFU);
    frames = (int32_t)(packed & 0xFFU);
    return ((minutes * 60 + seconds) * 75) + frames;
}

/*
 * @original Audio_ParseMSFPacked (IGN_WIN.EXE @ 0x00458160, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ParseMSFPacked(const char *str) {
    int32_t packed;

    while (*str < '0' && *str > '9') {
        str++;
    }
    packed = atoi(str) << 16;
    while (*str++ != ':') {
    }
    packed += atoi(str) << 8;
    while (*str++ != ':') {
    }
    return packed + atoi(str);
}

/*
 * @original Audio_FormatMSF (IGN_WIN.EXE @ 0x004581B0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FormatMSF(int32_t frames, char *out_str) {
    int32_t minutes;
    int32_t seconds;
    int32_t rem_frames;

    minutes = frames / 4500;
    out_str[0] = (char)((minutes / 10) + '0');
    out_str[1] = (char)((minutes % 10) + '0');
    seconds = (frames / 75) % 60;
    out_str[3] = (char)((seconds / 10) + '0');
    out_str[4] = (char)((seconds % 10) + '0');
    rem_frames = frames % 75;
    out_str[6] = (char)((rem_frames / 10) + '0');
    out_str[7] = (char)((rem_frames % 10) + '0');
    return 1;
}

/*
 * @original Audio_SeekCDFrame (IGN_WIN.EXE @ 0x00457D60, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SeekCDFrame(int32_t frame) {
    Audio_FormatMSF(frame, &g_cdSeekCommand[16]);
    return mciSendStringA(g_cdSeekCommand, (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_SeekCDTrack (IGN_WIN.EXE @ 0x00457D30, audio.c)
 * @fidelity EXACT
 */
__declspec(naked)
int32_t Audio_SeekCDTrack(int32_t track) {
    /* Native CMP/branch producer: tested C forms reverse two instruction bytes.
     * See windows_cd_audio_matching.md; keep the complete frame-seek callee. */
    __asm {
        mov eax, dword ptr [esp + 4]
        cmp eax, 1
        jl invalid_track
        cmp dword ptr [g_cdTrackCount], eax
        jl invalid_track
        mov eax, dword ptr [g_cdTrackStartFrames + eax * 4]
        push eax
        call Audio_SeekCDFrame
        add esp, 4
        mov eax, 1
        ret
invalid_track:
        xor eax, eax
        ret
    }
}

/*
 * @original Audio_PlayWholeCD (IGN_WIN.EXE @ 0x00457EB0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_PlayWholeCD(void) {
    Audio_PlayCDFrames(g_cdTrackStartFrames[0], g_cdTrackLengths[0]);
    return 1;
}

/*
 * @original Audio_PlayCDTrack (IGN_WIN.EXE @ 0x00457ED0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_PlayCDTrack(int32_t track) {
    uint32_t offset;
    int32_t length_frames;
    int32_t start_frame;

    if (track > g_cdTrackCount || track < 1) {
        return 0;
    }
    offset = (uint32_t)track * 4U;
    length_frames = *(const int32_t *)((uintptr_t)g_cdTrackLengths + offset);
    start_frame = *(const int32_t *)((uintptr_t)g_cdTrackStartFrames + offset);
    Audio_PlayCDFrames(start_frame, length_frames);
    return 1;
}

/*
 * @original Audio_PlayCDTrackRange (IGN_WIN.EXE @ 0x00457F10, audio.c)
 * @fidelity EXACT
 */
/* The native range check only bounds the first track against the track count. */
int32_t Audio_PlayCDTrackRange(int32_t first_track, int32_t last_track) {
    uint32_t end_offset;
    uint32_t length_frames;

    if (g_cdTrackCount >= first_track && first_track >= 1 && last_track >= first_track) {
        end_offset = (uint32_t)last_track * sizeof(g_cdTrackStartFrames[0]);
        first_track = g_cdTrackStartFrames[first_track];
        length_frames = *(const volatile int32_t *)((uintptr_t)g_cdTrackStartFrames + end_offset);
        length_frames += *(const volatile int32_t *)((uintptr_t)g_cdTrackLengths + end_offset);
        length_frames -= (uint32_t)first_track;
        Audio_PlayCDFrames(first_track, (int32_t)length_frames);
        return 1;
    }
    return 0;
}

/*
 * @original Audio_PlayCDFrames (IGN_WIN.EXE @ 0x00457F60, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_PlayCDFrames(int32_t start_frame, int32_t length_frames) {
    g_cdPlayEndFrame = start_frame + length_frames - 1;
    Audio_FormatMSF(start_frame, &g_cdPlayCommand[18]);
    Audio_FormatMSF(g_cdPlayEndFrame, &g_cdPlayCommand[30]);
    return mciSendStringA(g_cdPlayCommand, (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_StopCD (IGN_WIN.EXE @ 0x00457FC0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_StopCD(void) {
    return mciSendStringA("stop cdaudio", (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_ResumeCD (IGN_WIN.EXE @ 0x00457FE0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ResumeCD(void) {
    char command[] = "play cdaudio to XX:XX:XX";

    Audio_FormatMSF(g_cdPlayEndFrame, &command[16]);
    return mciSendStringA(command, (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_NoopCD (IGN_WIN.EXE @ 0x00458030, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_NoopCD(void) {
    return 1;
}

/*
 * @original Audio_OpenCD (IGN_WIN.EXE @ 0x00458040, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_OpenCD(void) {
    if (mciSendStringA("open cdaudio", (LPSTR)g_cdAudioReturnString, 256, NULL) != 0) {
        return 0;
    }
    if (mciSendStringA("set cdaudio audio all on", (LPSTR)g_cdAudioReturnString, 256, NULL) != 0) {
        return 0;
    }
    return mciSendStringA("set cdaudio time format msf", (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_CloseCD (IGN_WIN.EXE @ 0x004580A0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_CloseCD(void) {
    return mciSendStringA("close cdaudio", (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_EjectCD (IGN_WIN.EXE @ 0x004580C0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_EjectCD(void) {
    return mciSendStringA("set cdaudio door open", (LPSTR)g_cdAudioReturnString, 256, NULL) == 0;
}

/*
 * @original Audio_SetCDAudioEnabled (IGN_WIN.EXE @ 0x00457CF0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SetCDAudioEnabled(int32_t mode) {
    if (mode < 0 || mode > 255) {
        return 0;
    }
    /* Reuse the consumed request for the common MCI result. A separate local
     * perturbs an established sound-request match in this complete unit. */
    if (mode == 0) {
        mode = mciSendStringA("set cdaudio audio all off", (LPSTR)g_cdAudioReturnString, 256, NULL);
    } else {
        mode = mciSendStringA("set cdaudio audio all on", (LPSTR)g_cdAudioReturnString, 256, NULL);
    }
    return mode == 0;
}


extern int32_t g_soundDisabled; /* VA 0x0050ED40 */
extern int16_t g_voiceGenerationIds[256]; /* VA 0x0050ED48 */
extern SoundSample ***g_soundSampleBanks[8]; /* VA 0x0050F528 */

/*
 * @original Audio_InitSoundRequest (IGN_WIN.EXE @ 0x00457980, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_InitSoundRequest(SoundRequest *req) {
    req->bank_index = 0;
    req->group_index = 0;
    req->sample_index = 0;
    req->loop_remaining = 0;
    req->frequency = 0;
    req->priority_bias = 0;
    req->volume = 0x10000;
    req->retention_mode = 0;
    return 1;
}

/*
 * @original Audio_ResolveVoiceHandle (IGN_WIN.EXE @ 0x00457AA0, audio.c)
 * @fidelity EXACT
 */
SoundVoice *Audio_ResolveVoiceHandle(int32_t handle) {
    int32_t slot;

    if (handle == 0 || g_soundDisabled == 1 || g_soundInitialized == -1) {
        return NULL;
    }
    slot = handle >> 16;
    if (g_voiceGenerationIds[slot] != (int16_t)handle) {
        return NULL;
    }
    return &g_soundVoices[slot];
}

/*
 * @original Audio_SetMasterVolume (IGN_WIN.EXE @ 0x00457AE0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SetMasterVolume(int32_t volume) {
    /* Keep the status separate from the requested volume through publication. */
    int32_t result;
    if (volume < 0 || volume > 0x10000 || g_soundDisabled == 1) result = 0;
    else {
        result = 1;
        g_soundMasterVolume = volume;
    }
    return result;
}

/*
 * @original Audio_ComputeReciprocal32 (IGN_WIN.EXE @ 0x00458240, audio.c)
 * The archived two-DIV body matched exactly. See docs/ports/audio-reciprocal.md
 * for the C port, including the pinned compiler's zero-divisor behavior.
 */
uint32_t Audio_ComputeReciprocal32(uint32_t divisor)
{
    const uint32_t max_word = 0xFFFFFFFFu;
    /* The pinned x86 build faults here for divisor zero, as the game did. */
    uint32_t quotient = max_word / divisor;
    uint32_t remainder = max_word - quotient * divisor;

    /* Dividing one past max_word adds a carry when the remainder is full.
     * For divisor one the unsigned quotient wraps to zero. */
    return quotient + (remainder == divisor - 1u);
}

/*
 * @original Audio_InitSampleBanks (IGN_WIN.EXE @ 0x00458260, audio.c)
 * @fidelity EXACT
 */
SoundSample ****Audio_InitSampleBanks(void) {
    int32_t i;

    for (i = 0; i < 8; i++) {
        g_soundSampleBanks[i] = NULL;
    }
    return g_soundSampleBanks;
}

/*
 * @original Audio_FreeAllSampleBanks (IGN_WIN.EXE @ 0x00458280, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeAllSampleBanks(void) {
    int32_t i;

    for (i = 0; i < 8; i++) {
        if (g_soundSampleBanks[i] != NULL) {
            Audio_FreeSampleBank(i);
        }
    }
    return 1;
}

/*
 * @original Audio_FreeSampleBank (IGN_WIN.EXE @ 0x00458CB0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeSampleBank(int32_t bank_index) {
    /* Retain native ESI-slot/EBP-bank/EBX-cursor/EDI-count allocation in this
     * complete unit; these are the existing four consumed locals. */
    SoundSample ****slot;
    int32_t remaining;
    SoundSample ***cursor;
    SoundSample ***bank;

    if (bank_index < 0 || bank_index > 7) {
        return 0;
    }
    slot = &g_soundSampleBanks[bank_index];
    bank = *slot;
    if (bank == NULL) {
        return 0;
    }
    cursor = bank;
    remaining = 128;
    do {
        if (*cursor != NULL) {
            Audio_FreeSampleGroup(*cursor);
        }
        ++cursor;
    } while (--remaining != 0);
    free(bank);
    *slot = NULL;
    return 1;
}

/*
 * @original Audio_FreeSampleBankGroup (IGN_WIN.EXE @ 0x00458D20, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeSampleBankGroup(int32_t bank_index, int32_t group_index) {
    SoundSample ***bank;
    SoundSample **group;

    if (bank_index < 0 || bank_index > 7 || group_index < 0 || group_index > 127) {
        return 0;
    }
    bank = g_soundSampleBanks[bank_index];
    if (bank == NULL) {
        return 0;
    }
    group = bank[group_index];
    if (group == NULL) {
        return 0;
    }
    if (!Audio_FreeSampleGroup(group)) {
        return 0;
    }
    bank[group_index] = NULL;
    return 1;
}

/*
 * @original Audio_FreeSampleEntry (IGN_WIN.EXE @ 0x00458D80, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeSampleEntry(int32_t bank_index, int32_t group_index, int32_t sample_index) {
    SoundSample ***bank;
    SoundSample **group;
    SoundSample *sample;

    if (bank_index < 0 || bank_index > 7 || group_index < 0 || group_index > 127 || sample_index < 0 || sample_index > 15) {
        return 0;
    }
    bank = g_soundSampleBanks[bank_index];
    if (bank == NULL) {
        return 0;
    }
    group = bank[group_index];
    if (group == NULL) {
        return 0;
    }
    sample = group[sample_index];
    if (sample == NULL) {
        return 0;
    }
    if (!Audio_FreeSample(sample)) {
        return 0;
    }
    group[sample_index] = NULL;
    return 1;
}

/*
 * @original Audio_GetSample (IGN_WIN.EXE @ 0x00459330, audio.c)
 * @fidelity EXACT
 */
SoundSample *Audio_GetSample(int32_t bank_index, int32_t group_index, int32_t sample_index) {
    SoundSample ***bank;
    SoundSample **group;

    bank = g_soundSampleBanks[bank_index];
    if (bank == NULL) {
        return NULL;
    }
    group = bank[group_index];
    if (group == NULL) {
        return NULL;
    }
    return group[sample_index];
}

/*
 * @original Audio_AllocSample (IGN_WIN.EXE @ 0x00459360, audio.c)
 * @fidelity EXACT
 */
SoundSample *Audio_AllocSample(int32_t data_bytes) {
    SoundSample *sample;

    sample = (SoundSample *)malloc((size_t)(data_bytes + 0x60));
    sample->data = (uint8_t *)sample + 0x60;
    sample->loop_start = 0;
    return sample;
}

/*
 * @original Audio_StoreSample (IGN_WIN.EXE @ 0x00459380, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_StoreSample(int32_t bank_index, int32_t group_index, int32_t sample_index, SoundSample *sample) {
    SoundSample ***bank;
    SoundSample **group;

    if (g_soundSampleBanks[bank_index] == NULL) {
        if (!Audio_InitOrResetSampleBank(bank_index)) {
            return 0;
        }
    }
    bank = g_soundSampleBanks[bank_index];
    if (bank[group_index] == NULL) {
        if (!Audio_InitOrResetSampleGroup(bank_index, group_index)) {
            return 0;
        }
    }
    group = bank[group_index];
    if (group[sample_index] != NULL) {
        Audio_FreeSample(group[sample_index]);
    }
    group[sample_index] = sample;
    return 1;
}

/*
 * @original Audio_InitOrResetSampleBank (IGN_WIN.EXE @ 0x004593F0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_InitOrResetSampleBank(int32_t bank_index) {
    SoundSample ***bank;
    int32_t i;

    bank = g_soundSampleBanks[bank_index];
    if (bank == NULL) {
        bank = (SoundSample ***)malloc(0x200U);
        if (bank == NULL) {
            return 0;
        }
        g_soundSampleBanks[bank_index] = bank;
    } else {
        for (i = 0; i < 128; i++) {
            if (bank[i] != NULL) {
                Audio_FreeSampleGroup(bank[i]);
            }
        }
    }
    bank = g_soundSampleBanks[bank_index];
    for (i = 0; i < 128; i++) {
        bank[i] = NULL;
    }
    return 1;
}

/*
 * @original Audio_InitOrResetSampleGroup (IGN_WIN.EXE @ 0x00459450, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_InitOrResetSampleGroup(int32_t bank_index, int32_t group_index) {
    SoundSample ***bank;
    SoundSample **group;
    int32_t i;

    if (g_soundSampleBanks[bank_index] == NULL) {
        Audio_InitOrResetSampleBank(bank_index);
    }
    bank = g_soundSampleBanks[bank_index];
    group = bank[group_index];
    if (group == NULL) {
        group = (SoundSample **)malloc(0x40U);
        if (group == NULL) {
            return 0;
        }
        bank[group_index] = group;
    } else {
        for (i = 0; i < 128; i++) {
            if (group[i] != NULL) {
                Audio_FreeSample(group[i]);
            }
        }
    }
    for (i = 0; i < 16; i++) {
        group[i] = NULL;
    }
    return 1;
}

/*
 * @original Audio_FreeSampleGroup (IGN_WIN.EXE @ 0x004594D0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeSampleGroup(SoundSample **group)
{
    int32_t remaining;
    SoundSample **cursor;

    cursor = group;
    remaining = 16;
    do {
        if (*cursor != NULL) {
            Audio_FreeSample(*cursor);
        }
        ++cursor;
    } while (--remaining != 0);
    free(group);
    return 1;
}

/*
 * @original Audio_FreeSample (IGN_WIN.EXE @ 0x00459510, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeSample(SoundSample *sample) {
    free(sample);
    return 1;
}

/*
 * @original Audio_ConvertSampleSign (IGN_WIN.EXE @ 0x00459530, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ConvertSampleSign(SoundSample *sample)
{
    switch (sample->bits_per_sample) {
    case 8: {
        uint8_t *bytes = sample->data;
        int32_t i;
        for (i = 0; i < sample->length; ++i) {
            bytes[i] ^= 0x80u;
        }
        break;
    }
    case 16: {
        int16_t *words = (int16_t *)sample->data;
        int32_t i;
        for (i = 0; i < sample->length; ++i) {
            *words++ ^= -32768;
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}

/*
 * @original Audio_BuildSampleEnvelope (IGN_WIN.EXE @ 0x00459580, audio.c)
 * @fidelity EXACT
 */
/* Complete C abs/layout trials retain different source/temp registers and
 * maximum-comparison encodings. Keep the original borrowed frame, signed
 * divisions and fault-visible publication/read order without new guards.
 * See docs/ghidra/windows_audio_envelope_matching.md. */
__declspec(naked)
int32_t Audio_BuildSampleEnvelope(SoundSample *sample)
{
    typedef struct AudioEnvelopeFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        int32_t temp[64];
        void *return_address;
        SoundSample *sample;
    } AudioEnvelopeFrame;
    enum {
        ENVELOPE_TEMP = offsetof(AudioEnvelopeFrame, temp),
        ENVELOPE_BYTES = sizeof(((AudioEnvelopeFrame *)0)->temp),
        ENVELOPE_END = offsetof(AudioEnvelopeFrame, return_address),
        ENVELOPE_SAMPLE = offsetof(AudioEnvelopeFrame, sample),
        ENVELOPE_ENTRY_SAMPLE = ENVELOPE_SAMPLE - ENVELOPE_END
    };
    typedef char Audio_EnvelopeFrame280[(sizeof(AudioEnvelopeFrame) == 0x118 && ENVELOPE_TEMP == 0x10 && ENVELOPE_BYTES == 0x100 && ENVELOPE_SAMPLE == 0x114) ? 1 : -1];
    __asm {
        mov edx, [esp+ENVELOPE_ENTRY_SAMPLE]
        sub esp, ENVELOPE_BYTES
        push ebx
        mov eax, [edx]SoundSample.length
        push esi
        dec eax
        cdq
        push edi
        and edx, 63
        push ebp
        add eax, edx
        sar eax, 6
        push eax
        mov esi, eax
        call Audio_ComputeReciprocal32
        mov edx, [esp+ENVELOPE_SAMPLE+4]
        add esp, 4
        cmp [edx]SoundSample.bits_per_sample, 8
        mov [edx]SoundSample.chunk_reciprocal, eax
        jne envelope_words
        mov edi, [edx]SoundSample.data
        lea ebx, [esp+ENVELOPE_TEMP]
envelope_byte_chunk:
        xor ebp, ebp
        test esi, esi
        jle envelope_byte_average
        mov ecx, esi
envelope_byte_sample:
        movsx eax, byte ptr [edi]
        movsx edx, byte ptr [edi+1]
        sub eax, edx
        inc edi
        cdq
        xor eax, edx
        sub ebp, edx
        add ebp, eax
        dec ecx
        jne envelope_byte_sample
envelope_byte_average:
        shl ebp, 8
        add ebx, 4
        mov eax, ebp
        cdq
        idiv esi
        mov [ebx-4], eax
        lea eax, [esp+ENVELOPE_END]
        cmp ebx, eax
        jb envelope_byte_chunk
        jmp envelope_maximum
envelope_words:
        mov edx, [esp+ENVELOPE_SAMPLE]
        lea ebx, [esp+ENVELOPE_TEMP]
        mov edi, [edx]SoundSample.data
envelope_word_chunk:
        xor ecx, ecx
        test esi, esi
        jle envelope_word_average
        mov ebp, esi
envelope_word_sample:
        movsx eax, word ptr [edi]
        movsx edx, word ptr [edi+2]
        sub eax, edx
        add edi, 2
        cdq
        xor eax, edx
        sub ecx, edx
        add ecx, eax
        dec ebp
        jne envelope_word_sample
envelope_word_average:
        mov eax, ecx
        add ebx, 4
        cdq
        idiv esi
        mov [ebx-4], eax
        lea eax, [esp+ENVELOPE_END]
        cmp ebx, eax
        jb envelope_word_chunk
envelope_maximum:
        xor edx, edx
        lea ecx, [esp+ENVELOPE_TEMP]
envelope_max_scan:
        mov eax, [ecx]
        cmp edx, eax
        jge envelope_max_next
        mov edx, eax
envelope_max_next:
        add ecx, 4
        lea eax, [esp+ENVELOPE_END]
        cmp ecx, eax
        jb envelope_max_scan
        xor ecx, ecx
        cmp edx, 255
        jle envelope_publish_shift
envelope_normalize:
        sar edx, 1
        inc ecx
        cmp edx, 255
        jg envelope_normalize
envelope_publish_shift:
        mov eax, 8
        mov edx, [esp+ENVELOPE_SAMPLE]
        sub eax, ecx
        mov [edx]SoundSample.envelope_shift, eax
        xor eax, eax
envelope_publish_byte:
        mov ebx, [esp+eax*4+ENVELOPE_TEMP]
        mov edx, [esp+ENVELOPE_SAMPLE]
        sar ebx, cl
        mov byte ptr [edx+eax]SoundSample.envelope, bl
        inc eax
        cmp eax, 64
        jl envelope_publish_byte
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, ENVELOPE_BYTES
        ret
    }
}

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
extern SoundVoicePool g_voicePool; /* VA 0x0063CAA0 */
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
extern volatile AudioMixerBinding g_mixerBinding; /* VA0x005203F8..0x00520403 */
volatile AudioMixScratch g_mixerVoiceScratch = {0}; /* VA0x004BB06C..0x004BB08B */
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

/*
 * @original Audio_PlaySoundRequest (IGN_WIN.EXE @ 0x004579B0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_PlaySoundRequest(const SoundRequest *req) {
    SoundSample *sample;
    SoundVoice *voice;
    uint32_t slot;
    int16_t gen;
    int16_t *generation;

    if (g_soundInitialized == -1) {
        return 0;
    }
    if (g_soundDisabled == 1) {
        return 0;
    }
    sample = Audio_GetSample(req->bank_index, req->group_index, req->sample_index);
    if (sample == NULL) {
        return 0;
    }
    if (g_freeVoiceCount == 0) {
        return 0;
    }
    g_freeVoiceCount--;
    voice = g_freeVoiceStack[g_freeVoiceCount];
    voice->sample = sample;
    voice->position_int = 0;
    voice->position_frac = 0;
    voice->volume = req->volume;
    if (req->frequency == 0) {
        voice->frequency = sample->sample_rate;
    } else {
        voice->frequency = req->frequency;
    }
    voice->loop_remaining = req->loop_remaining;
    voice->priority_bias = req->priority_bias;
    voice->retention_mode = req->retention_mode;
    if (voice->frequency > 0x27100) {
        voice->frequency = 0x27100;
    }
    voice->next_active = g_activeVoiceHead;
    g_activeVoiceHead = voice;
    slot = (uint32_t)((const uint8_t *)voice - (const uint8_t *)g_soundVoices) / 36U;
    generation = &g_voiceGenerationIds[slot];
    gen = (int16_t)(*generation + 1);
    *generation = gen;
    if (gen == 0) {
        gen = (int16_t)(gen + 1);
        *generation = gen;
    }
    return ((int32_t)slot << 16) + (int32_t)*generation;
}

/*
 * @original Audio_CheckCDMediaPresent (IGN_WIN.EXE @ 0x00457B50, audio.c)
 * @fidelity EXACT
 */
/* Native load/store/divide/fault schedule after complete-unit C trials;
 * see windows_cd_state_initialization_matching.md. */
__declspec(naked)
int32_t Audio_CheckCDMediaPresent(void) {
    __asm {
        push esi
        push 0
        push 256
        mov esi, dword ptr [mciSendStringA]
        push offset g_cdAudioReturnString
        push offset g_cdStatusMediaPresent
        call esi
        test eax, eax
        je cd_media_present
        xor eax, eax
        pop esi
        mov g_cdAudioMediaPresent, 0
        ret
cd_media_present:
        mov g_cdAudioMediaPresent, 1
        push 0
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdStatusLength
        call esi
        test eax, eax
        je cd_media_length
        xor eax, eax
        pop esi
        ret
cd_media_length:
        push offset g_cdAudioReturnString
        call atoi
        add esp, 4
        cmp g_cdLastLengthRaw, eax
        je cd_media_unchanged
        mov g_cdDiscChanged, 1
        mov g_cdLastLengthRaw, eax
        jmp cd_media_position
cd_media_unchanged:
        mov g_cdDiscChanged, 0
cd_media_position:
        push 0
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdStatusPosition
        call esi
        test eax, eax
        je cd_media_parse_position
        xor eax, eax
        pop esi
        ret
cd_media_parse_position:
        push offset g_cdAudioReturnString
        call Audio_ParseMSFFrames
        add esp, 4
        mov g_cdCurrentFrame, eax
        push offset g_cdAudioReturnString
        call Audio_ParseMSFPacked
        add esp, 4
        mov ecx, eax
        sar ecx, 16
        mov byte ptr g_cdTotalSeconds, ah
        push 0
        mov byte ptr g_cdTotalMinutes, cl
        push 256
        mov byte ptr g_cdTotalFramePart, al
        push offset g_cdAudioReturnString
        push offset g_cdStatusCurrentTrack
        call esi
        test eax, eax
        je cd_media_parse_track
        xor eax, eax
        pop esi
        ret
cd_media_parse_track:
        push offset g_cdAudioReturnString
        call atoi
        add esp, 4
        mov g_cdCurrentTrack, eax
        call Audio_IsCDPlaying
        push 10
        mov g_cdIsPlaying, eax
        push offset g_cdTrackPosCommandA+30
        mov eax, g_cdCurrentTrack
        push eax
        call _itoa
        add esp, 12
        push 0
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdTrackPosCommandA
        call esi
        test eax, eax
        je cd_media_elapsed
        xor eax, eax
        pop esi
        ret
cd_media_elapsed:
        mov esi, g_cdCurrentFrame
        push offset g_cdAudioReturnString
        call Audio_ParseMSFFrames
        add esp, 4
        sub esi, eax
        mov ecx, 4500
        mov eax, esi
        cdq
        idiv ecx
        mov ecx, 60
        mov g_cdTrackElapsedFrames, esi
        mov esi, 75
        mov byte ptr g_cdTrackElapsedMinutes, al
        mov eax, g_cdTrackElapsedFrames
        cdq
        idiv esi
        cdq
        idiv ecx
        mov eax, g_cdTrackElapsedFrames
        mov byte ptr g_cdTrackElapsedSeconds, dl
        cdq
        idiv esi
        mov eax, 1
        pop esi
        mov byte ptr g_cdTrackElapsedFramePart, dl
        ret
    }
}

/*
 * @original Audio_InitCDTracks (IGN_WIN.EXE @ 0x00457DA0, audio.c)
 * @fidelity EXACT
 */
/* Preserve live signed count, unchecked indexed writes and table overlap. */
__declspec(naked)
int32_t Audio_InitCDTracks(void) {
    enum { CD_TABLE_BYTES = sizeof(g_cdTrackStartFrames), CD_WORD = sizeof(g_cdTrackLengths[0]) };
    __asm {
        push esi
        push edi
        push 0
        mov esi, dword ptr [mciSendStringA]
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdStatusTrackCount
        call esi
        test eax, eax
        je cd_tracks_count
        xor eax, eax
        pop edi
        pop esi
        ret
cd_tracks_count:
        push offset g_cdAudioReturnString
        call atoi
        add esp, 4
        mov g_cdTrackCount, eax
        push 0
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdStatusLength
        call esi
        test eax, eax
        je cd_tracks_length
        xor eax, eax
        pop edi
        pop esi
        ret
cd_tracks_length:
        push offset g_cdAudioReturnString
        mov edi, 1
        call Audio_ParseMSFFrames
        add esp, 4
        mov g_cdTrackLengths, eax
        cmp g_cdTrackCount, edi
        jl cd_tracks_end
cd_tracks_query:
        push 10
        push offset g_cdTrackPosCommandB+30
        push edi
        call _itoa
        add esp, 12
        push 0
        push 256
        push offset g_cdAudioReturnString
        push offset g_cdTrackPosCommandB
        call esi
        test eax, eax
        jne cd_tracks_failed
        push offset g_cdAudioReturnString
        inc edi
        call Audio_ParseMSFFrames
        add esp, 4
        mov dword ptr g_cdTrackStartFrames[edi*4-CD_WORD], eax
        cmp g_cdTrackCount, edi
        jge cd_tracks_query
cd_tracks_end:
        mov eax, g_cdTrackStartFrames
        mov ecx, 1
        add eax, g_cdTrackLengths
        mov dword ptr g_cdTrackStartFrames[edi*4], eax
        cmp g_cdTrackCount, ecx
        jl cd_tracks_publish
        mov eax, offset g_cdTrackLengths+CD_WORD
cd_tracks_difference:
        mov edx, [eax-CD_TABLE_BYTES+CD_WORD]
        add eax, CD_WORD
        inc ecx
        sub edx, [eax-CD_TABLE_BYTES-CD_WORD]
        mov [eax-CD_WORD], edx
        cmp ecx, g_cdTrackCount
        jle cd_tracks_difference
cd_tracks_publish:
        mov eax, g_cdTrackStartFrames+CD_WORD
        pop edi
        pop esi
        mov g_cdTrackStartFrames, eax
        mov eax, 1
        ret
cd_tracks_failed:
        xor eax, eax
        pop edi
        pop esi
        ret
    }
}

/*
 * @original Audio_AdvanceVoiceCursor (IGN_WIN.EXE @ 0x00465D90, audio.c)
 */
uint32_t Audio_AdvanceVoiceCursor(uint32_t frequency, uint32_t *pos_int,
                                  uint32_t *pos_frac, uint32_t divisor)
{
    volatile uint32_t *integer = pos_int;
    volatile uint32_t *fraction = pos_frac;
    uint32_t scaled_frequency = frequency << 8;
    /* The Windows build traps on a zero divisor before either cursor access. */
    uint32_t integer_step = scaled_frequency / divisor;
    uint32_t remainder = scaled_frequency - integer_step * divisor;
    uint32_t fraction_step = (uint32_t)(((unsigned __int64)remainder << 32) / divisor) & ~0xFu;
    uint32_t old_fraction = *fraction;
    uint32_t new_fraction = old_fraction + fraction_step;

    /* The integer word is read only after the fractional store, even when they overlap. */
    *fraction = new_fraction;
    *integer += integer_step + (new_fraction < old_fraction);
    return fraction_step;
}

/*
 * @original Audio_MulHighU32 (IGN_WIN.EXE @ 0x00465DC0, audio.c)
 * The archived inline-MUL body had an exact byte match. Current C is verified
 * by its unsigned high-word result and ordinary cdecl caller behavior.
 */
uint32_t Audio_MulHighU32(uint32_t a, uint32_t b) {
    unsigned __int64 product = (unsigned __int64)a * b;
    return (uint32_t)(product >> 32);
}

/*
 * @original Audio_BuildMixerVolumeTable (IGN_WIN.EXE @ 0x00466030, audio.c)
 * @fidelity EXACT
 */
void Audio_BuildMixerVolumeTable(volatile int32_t step) {
    /* Declaration order retains the pinned compiler's original register schedule. */
    int32_t index;
    int32_t row;
    uint32_t accumulator;
    volatile int16_t *table;
    uint32_t level;
    int32_t col;
    table = g_mixerVolumeTable;
    level = 0;
    index = 0;
    for (row = 128; row != 0; --row) {
        accumulator = 0;
        for (col = 0; col < 128; ++col) {
            table[index++] = (int16_t)((int32_t)accumulator >> 16);
            accumulator += level;
        }
        accumulator = -(level << 7);
        for (col = 0; col < 128; ++col) {
            table[index++] = (int16_t)((int32_t)accumulator >> 16);
            accumulator += level;
        }
        level += step;
    }
}

/*
 * @original Audio_InitMixerBuffers (IGN_WIN.EXE @ 0x00465DF0, audio.c)
 * @fidelity EXACT
 */
/* Complete initializer exception;35 full-unit C diagnostics retain differing
 * scheduling/stores. Preserve native reads,IDIV fault state and publications.
 * See windows_audio_mixer_initializer_schedule.md. No added frame or guards. */
__declspec(naked)
int32_t Audio_InitMixerBuffers(void) {
    /* Actual allocation/alignment/scale operands also retain complete-unit
     * compiler context for the unchanged C table producer. No runtime storage. */
    enum {
        MIXER_VOLUME_ALLOCATION=0x10200,
        MIXER_VOLUME_ALIGNMENT=512,
        MIXER_VOLUME_STEP_SCALE=0x20000
    };
    __asm {
        cmp word ptr [g_mixerConfigMaxVoices], 2
        jl mixer_init_invalid
        cmp word ptr [g_mixerConfigMaxVoices], 256
        jg mixer_init_invalid
        movsx eax, word ptr [g_mixerConfigMaxVoices]
        mov g_mixerMaxVoices, eax
        movsx eax, word ptr [g_mixerConfigChannels]
        mov g_mixerChannels, eax
        mov eax, g_mixerConfigBitsPerSample
        mov g_mixerBitsPerSample, eax
        mov al, byte ptr [g_mixerConfigFlags]
        mov ecx, g_mixerConfigSampleRate
        mov g_mixerFormatFlags, al
        mov eax, g_mixerConfigOutputBufferBytes
        mov [g_mixerBinding]AudioMixerBinding.sample_rate, ecx
        mov g_mixerOutputBufferBytes, eax
        mov eax, g_mixerConfigSamplesPerTick
        push MIXER_VOLUME_ALLOCATION
        mov g_mixerSamplesPerTick, eax
        mov eax, ecx
        shl eax, 8
        cdq
        idiv g_mixerConfigSamplesPerTick
        mov g_mixerStepDivisor, eax
        call malloc
        add esp, 4
        mov g_mixerVolumeTableRaw, eax
        test eax, eax
        jne short mixer_init_table_ready
        xor eax, eax
        ret
mixer_init_table_ready:
        mov g_mixerVolumeTableRaw, eax
        add eax, MIXER_VOLUME_ALIGNMENT-1
        and eax, -MIXER_VOLUME_ALIGNMENT
        mov [g_mixerBinding]AudioMixerBinding.volume_table, eax
        mov eax, MIXER_VOLUME_STEP_SCALE
        cdq
        idiv g_mixerMaxVoices
        push eax
        call Audio_BuildMixerVolumeTable
        add esp, 4
        mov ecx, g_mixerSamplesPerTick
        lea eax, [ecx+ecx*2]
        add eax, eax
        push eax
        call malloc
        add esp, 4
        mov g_mixerScratchRaw, eax
        test eax, eax
        jne short mixer_init_scratch_ready
        mov eax, g_mixerVolumeTableRaw
        push eax
        call free
        add esp, 4
        xor eax, eax
        ret
mixer_init_scratch_ready:
        mov edx, g_mixerSamplesPerTick
        mov g_mixerScratchRaw, eax
        mov g_mixerMonoOrLeftBuffer, eax
        lea ecx, [eax+edx*2]
        lea eax, [eax+edx*4]
        mov g_mixerRightBuffer, ecx
        mov g_mixerSurroundBuffer, eax
        xor eax, eax
        mov g_mixerLeftClearFlag, eax
        mov g_mixerRightClearFlag, eax
        mov g_mixerSurroundClearFlag, eax
        mov eax, 1
        ret
mixer_init_invalid:
        xor eax, eax
        ret
    }
}

/*
 * @original Audio_FreeMixerBuffers (IGN_WIN.EXE @ 0x00465FA0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_FreeMixerBuffers(void) {
    free(g_mixerScratchRaw);
    free(g_mixerVolumeTableRaw);
    return 1;
}





/*
 * @original Audio_ClearMixerScratchBuffers (IGN_WIN.EXE @ 0x004660A0, audio.c)
 * @fidelity EXACT
 */
/* Pinned VC4.2 reverses all three loop-tail CMP/Jcc encodings in the
 * complete C translation unit. Keep the original signed comparisons, live
 * pointer/count reloads and flag publication order. See
 * docs/ghidra/windows_audio_integer_loops_matching.md. */
__declspec(naked)
void Audio_ClearMixerScratchBuffers(void)
{
    __asm {
        xor eax, eax
        cmp g_mixerLeftClearFlag, eax
        jne clear_next_0
        cmp g_mixerSamplesPerTick, eax
        jle clear_flag_0
        xor ecx, ecx
clear_loop_0:
        mov edx, g_mixerMonoOrLeftBuffer
        add ecx, 2
        mov word ptr [edx+ecx-2], 0
        inc eax
        cmp eax, g_mixerSamplesPerTick
        jl clear_loop_0
clear_flag_0:
        mov g_mixerLeftClearFlag, 1
clear_next_0:
        xor eax, eax
        cmp g_mixerRightClearFlag, eax
        jne clear_next_1
        cmp g_mixerSamplesPerTick, eax
        jle clear_flag_1
        xor ecx, ecx
clear_loop_1:
        mov edx, g_mixerRightBuffer
        add ecx, 2
        mov word ptr [edx+ecx-2], 0
        inc eax
        cmp eax, g_mixerSamplesPerTick
        jl clear_loop_1
clear_flag_1:
        mov g_mixerRightClearFlag, 1
clear_next_1:
        xor ecx, ecx
        cmp g_mixerSurroundClearFlag, ecx
        jne clear_next_2
        xor eax, eax
        cmp g_mixerSamplesPerTick, ecx
        jle clear_flag_2
clear_loop_2:
        mov edx, g_mixerSurroundBuffer
        add ecx, 2
        mov word ptr [edx+ecx-2], 0
        inc eax
        cmp eax, g_mixerSamplesPerTick
        jl clear_loop_2
clear_flag_2:
        mov g_mixerSurroundClearFlag, 1
clear_next_2:
        ret
    }
}



/* Original2048-byte priority workspace: pointer words followed by score words.
 * The pointer sentinel at index256 is the live score0 cell, not extra storage. */
enum { AUDIO_PRIORITY_VOICE_CAPACITY = 256 };
typedef struct AudioVoicePriorityWorkspace {
    uint32_t slots[AUDIO_PRIORITY_VOICE_CAPACITY * 2];
} AudioVoicePriorityWorkspace;
typedef char Audio_PriorityWorkspace2048[(sizeof(AudioVoicePriorityWorkspace) == 2048) ? 1 : -1];

/*
 * @original Audio_SortVoicesByPriority (IGN_WIN.EXE @ 0x00467240, audio.c)
 * @fidelity EXACT
 */
/* Pinned complete C trials do not retain the borrowed frame or live scan
 * index. This frame is a view of the original allocation: its first local word
 * is untouched, not initialized padding or an enlarged pointer array.
 * See docs/ghidra/windows_audio_voice_scheduling_matching.md. */
__declspec(naked)
int32_t Audio_SortVoicesByPriority(SoundVoicePool *pool)
{
    typedef struct AudioVoicePriorityFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        uint32_t retained_word;
        int32_t count, min_head_score;
        AudioVoicePriorityWorkspace workspace;
        void *return_address;
        SoundVoicePool *pool;
    } AudioVoicePriorityFrame;
    enum {
        PRIORITY_SAVED = 4 * sizeof(uint32_t),
        PRIORITY_LOCALS = offsetof(AudioVoicePriorityFrame, return_address) - PRIORITY_SAVED,
        PRIORITY_COUNT = offsetof(AudioVoicePriorityFrame, count),
        PRIORITY_MIN = offsetof(AudioVoicePriorityFrame, min_head_score),
        PRIORITY_POINTERS = offsetof(AudioVoicePriorityFrame, workspace),
        PRIORITY_SCORES = PRIORITY_POINTERS + AUDIO_PRIORITY_VOICE_CAPACITY * sizeof(uint32_t),
        PRIORITY_POOL = offsetof(AudioVoicePriorityFrame, pool),
        PRIORITY_ENTRY_POOL = PRIORITY_POOL - offsetof(AudioVoicePriorityFrame, return_address),
        PRIORITY_FREQUENCY = offsetof(SoundVoice, frequency),
        PRIORITY_SHIFT = offsetof(SoundSample, envelope_shift)
    };
    typedef char Audio_PriorityFrame2084[(sizeof(AudioVoicePriorityFrame) == 0x824 && PRIORITY_LOCALS == 0x80c && PRIORITY_COUNT == 0x14 && PRIORITY_MIN == 0x18 && PRIORITY_POINTERS == 0x1c && PRIORITY_SCORES == 0x41c && PRIORITY_POOL == 0x820) ? 1 : -1];
    __asm {
        mov eax, [esp+PRIORITY_ENTRY_POOL]
        sub esp, PRIORITY_LOCALS
        mov dword ptr [esp+PRIORITY_COUNT-PRIORITY_SAVED], 0
        push ebx
        push esi
        push edi
        mov esi, [eax]SoundVoicePool.active_head
        push ebp
        test esi, esi
        jne priority_collect_start
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PRIORITY_LOCALS
        ret
priority_collect_start:
        xor edi, edi
priority_collect:
        mov ebx, [esi]SoundVoice.sample
        mov ecx, [esi]SoundVoice.position_int
        add edi, 4
        mov eax, [ebx]SoundSample.chunk_reciprocal
        push eax
        push ecx
        call Audio_MulHighU32
        mov [esp+edi+PRIORITY_POINTERS+8-4], esi
        inc dword ptr [esp+PRIORITY_COUNT+8]
        add esp, 8
        xor edx, edx
        mov dl, byte ptr [eax+ebx]SoundSample.envelope
        mov cl, byte ptr [ebx+PRIORITY_SHIFT]
        imul edx, dword ptr [esi+PRIORITY_FREQUENCY]
        sar edx, cl
        mov eax, [esi]SoundVoice.volume
        sar eax, 10
        imul edx, eax
        sar edx, 8
        mov eax, [esi]SoundVoice.priority_bias
        add eax, 128
        mov esi, [esi]SoundVoice.next_active
        imul edx, eax
        mov [esp+edi+PRIORITY_SCORES-4], edx
        test esi, esi
        jne priority_collect
        mov eax, [esp+PRIORITY_COUNT]
        cmp g_mixerMaxVoices, eax
        mov dword ptr [esp+eax*4+PRIORITY_POINTERS], 0
        jl priority_select_start
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PRIORITY_LOCALS
        ret
priority_select_start:
        mov ecx, [esp+PRIORITY_SCORES]
        mov edx, [esp+PRIORITY_SCORES]
priority_select:
        mov dword ptr [esp+PRIORITY_MIN], 7fffffffh
        xor edi, edi
        cmp g_mixerMaxVoices, edi
        jle priority_tail_start
priority_head:
        mov eax, [esp+edi*4+PRIORITY_SCORES]
        cmp [esp+PRIORITY_MIN], eax
        jle priority_head_next
        mov ecx, edi
        mov [esp+PRIORITY_MIN], eax
priority_head_next:
        inc edi
        cmp g_mixerMaxVoices, edi
        jg priority_head
priority_tail_start:
        xor esi, esi
        cmp edi, [esp+PRIORITY_COUNT]
        jge priority_compare
priority_tail:
        mov eax, [esp+edi*4+PRIORITY_SCORES]
        cmp esi, eax
        jge priority_tail_next
        mov esi, eax
        mov edx, edi
priority_tail_next:
        inc edi
        cmp edi, [esp+PRIORITY_COUNT]
        jl priority_tail
priority_compare:
        cmp esi, [esp+PRIORITY_MIN]
        jle priority_done
        test ecx, ecx
        jne priority_before_head
        mov edi, [esp+edx*4+PRIORITY_POINTERS]
        mov eax, [esp+PRIORITY_POOL]
        mov [eax]SoundVoicePool.active_head, edi
        jmp priority_link_tail
priority_before_head:
        mov eax, [esp+edx*4+PRIORITY_POINTERS]
        mov edi, [esp+ecx*4+PRIORITY_POINTERS-4]
        mov [edi]SoundVoice.next_active, eax
priority_link_tail:
        mov eax, edx
        sub eax, ecx
        cmp eax, 1
        jne priority_nonadjacent
        lea ebx, [esp+edx*4+PRIORITY_POINTERS]
        lea edi, [esp+ecx*4+PRIORITY_POINTERS]
        mov eax, [edi]
        jmp priority_publish_links
priority_nonadjacent:
        lea edi, [esp+ecx*4+PRIORITY_POINTERS]
        mov ebx, [esp+edx*4+PRIORITY_POINTERS-4]
        mov eax, [edi]
        mov [ebx]SoundVoice.next_active, eax
        lea ebx, [esp+edx*4+PRIORITY_POINTERS]
        mov eax, [esp+ecx*4+PRIORITY_POINTERS+4]
priority_publish_links:
        mov ebp, [ebx]
        mov [ebp]SoundVoice.next_active, eax
        mov ebp, [edi]
        mov eax, [esp+edx*4+PRIORITY_POINTERS+4]
        mov [ebp]SoundVoice.next_active, eax
        mov eax, [esp+PRIORITY_MIN]
        mov [esp+edx*4+PRIORITY_SCORES], eax
        mov [esp+ecx*4+PRIORITY_SCORES], esi
        mov esi, [ebx]
        mov [edi], esi
        mov [ebx], ebp
        jmp priority_select
priority_done:
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PRIORITY_LOCALS
        ret
    }
}

int32_t g_dsIsPlaying = 0; /* VA 0x004BAD48 */
int32_t g_dsInitialized = 0; /* VA 0x004BAD4C */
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
extern int32_t g_dsOpaqueMode; /* VA 0x0063C634 */
extern int32_t g_dsLatencyTicks; /* VA 0x0063C638 */
extern int32_t g_dsRequestedChannels; /* VA 0x0063C63C */
extern AudioDSBuffer *g_dsSecondaryBuffer; /* VA 0x0063C640 */
extern SoundLockInfo g_dsLockInfo; /* VA 0x0063C650 */
extern AudioDSBuffer *g_dsPrimaryBuffer; /* VA 0x0063C660 */

/*
 * @original Audio_InitSoundSystem (IGN_WIN.EXE @ 0x004577A0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_InitSoundSystem(const SoundInitConfig *cfg) {
    int32_t i;

    if (g_soundInitialized != -1) {
        return 0;
    }
    g_soundDisabled = 0;
    g_soundSampleBanksPtr = Audio_InitSampleBanks();
    if (g_soundSampleBanksPtr == NULL) {
        return 0;
    }
    g_dsLatencyTicks = cfg->latency_ticks;
    g_dsRequestedChannels = cfg->channels;
    if (Audio_InitDirectSound() == 0) {
        g_soundDisabled = 1;
        return 1;
    }
    g_soundInitialized = 1;
    g_mixerConfigChannels = (int16_t)cfg->channels;
    g_mixerConfigMaxVoices = cfg->max_voices;
    g_mixerConfigSampleRate = g_dsSampleRate;
    g_mixerConfigBitsPerSample = g_dsBitsPerSample;
    g_mixerConfigFlags = g_dsChannelFlags;
    g_mixerConfigSamplesPerTick = g_dsSamplesPerTick;
    g_mixerConfigOutputBufferBytes = g_dsBytesPerSampleFlag;
    if (Audio_InitMixerBuffers() == 0) {
        Audio_FreeAllSampleBanks();
        Audio_ShutdownDirectSound();
        return 0;
    }
    Audio_InitVoicePool(&g_voicePool);
    for (i = 0; i < 256; i++) {
        g_voiceGenerationIds[i] = 0;
    }
    return 1;
}

/*
 * @original Audio_MixCallback (IGN_WIN.EXE @ 0x00457890, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_MixCallback(void) {
    SoundLockInfo *lock_info;

    if (g_soundInitialized == -1) {
        return 0;
    }
    if (g_soundDisabled == 0) {
        lock_info = Audio_LockDirectSoundBuffer();
        while (lock_info != NULL) {
            Audio_MixPoolToOutput(lock_info, &g_voicePool);
            Audio_UnlockDirectSoundBuffer();
            lock_info = Audio_LockDirectSoundBuffer();
        }
    }
    return 1;
}

/*
 * @original Audio_ShutdownSoundSystem (IGN_WIN.EXE @ 0x004578D0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ShutdownSoundSystem(void) {
    if (g_soundInitialized == -1) {
        return 0;
    }
    if (g_soundDisabled == 0) {
        Audio_ShutdownDirectSound();
        Audio_FreeMixerBuffers();
    }
    Audio_FreeAllSampleBanks();
    g_soundInitialized = -1;
    return 1;
}

/*
 * @original Audio_SilenceOutputThunk (IGN_WIN.EXE @ 0x00457910, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SilenceOutputThunk(void) {
    return Audio_SilenceDirectSoundBuffer();
}

/*
 * @original Audio_SuspendSound (IGN_WIN.EXE @ 0x00457920, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SuspendSound(void) {
    if (g_soundDisabled == 0 && g_soundInitialized == 1) {
        Audio_ShutdownDirectSound();
        g_soundInitialized = 0;
    }
    return 1;
}

/*
 * @original Audio_ResumeSound (IGN_WIN.EXE @ 0x00457950, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ResumeSound(void) {
    if (g_soundDisabled == 0 && g_soundInitialized == 0) {
        Audio_InitDirectSound();
        g_soundInitialized = 1;
    }
    return 1;
}

/*
 * @original Audio_MixPoolToOutput (IGN_WIN.EXE @ 0x00465F20, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_MixPoolToOutput(const SoundLockInfo *lock_info, SoundVoicePool *pool) {
    g_mixerMasterVolume = pool->master_volume;
    Audio_ReclaimFinishedVoices(pool);
    Audio_SortVoicesByPriority(pool);
    Audio_ClearMixerScratchBuffers();
    Audio_ProcessVoiceList(pool->active_head);
    if (Audio_ConvertScratchToOutput(lock_info->ptr1, lock_info->samples1, 0) == 0) {
        return 0;
    }
    if (lock_info->ptr2 != NULL && lock_info->samples2 != 0) {
        if (Audio_ConvertScratchToOutput(lock_info->ptr2, lock_info->samples2, lock_info->samples1) == 0) {
            return 0;
        }
    }
    return 1;
}

/*
 * @original Audio_ProcessVoiceList (IGN_WIN.EXE @ 0x00467180, audio.c)
 * @fidelity EXACT
 */
/* Complete-unit C trials relocate the early return, changing branch extents.
 * Preserve both original exits and the live register/child access order.
 * See docs/ghidra/windows_audio_voice_scheduling_matching.md. */
__declspec(naked)
int32_t Audio_ProcessVoiceList(SoundVoice *head)
{
    typedef struct AudioVoiceListFrame {
        uint32_t saved_edi, saved_esi, saved_ebx;
        void *return_address;
        SoundVoice *head;
    } AudioVoiceListFrame;
    enum { VOICE_HEAD_BEFORE_EDI = offsetof(AudioVoiceListFrame, head) - sizeof(uint32_t) };
    typedef char Audio_VoiceListFrame20[(sizeof(AudioVoiceListFrame) == 20 && VOICE_HEAD_BEFORE_EDI == 12) ? 1 : -1];
    __asm {
        push ebx
        push esi
        mov esi, [esp+VOICE_HEAD_BEFORE_EDI]
        push edi
        xor edi, edi
        cmp g_mixerMaxVoices, edi
        jle voice_virtual_start
        xor ebx, ebx
voice_live:
        test esi, esi
        je voice_live_empty
        cmp [esi]SoundVoice.frequency, ebx
        je voice_live_next
        mov eax, [esi]SoundVoice.sample
        mov ecx, [esi]SoundVoice.position_int
        cmp [eax]SoundSample.length, ecx
        jle voice_live_next
        push offset g_mixerBinding
        mov eax, g_mixerSamplesPerTick
        push eax
        mov ecx, g_mixerMonoOrLeftBuffer
        push ecx
        push esi
        call Audio_MixVoiceIntoBuffer
        add esp, 16
        mov g_mixerLeftClearFlag, ebx
voice_live_next:
        mov esi, [esi]SoundVoice.next_active
        inc edi
        cmp edi, g_mixerMaxVoices
        jl voice_live
        jmp voice_virtual_start
voice_live_empty:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        ret
voice_virtual_start:
        test esi, esi
        je voice_done
voice_virtual:
        lea edi, [esi]SoundVoice.position_int
        mov eax, g_mixerStepDivisor
        push eax
        lea ecx, [esi]SoundVoice.position_frac
        push ecx
        mov edx, [esi]SoundVoice.frequency
        push edi
        push edx
        call Audio_AdvanceVoiceCursor
        add esp, 16
        mov edx, [esi]SoundVoice.sample
        cmp [esi]SoundVoice.loop_remaining, 0
        je voice_check_end
voice_wrap:
        mov ecx, [edx]SoundSample.loop_length
        mov eax, [edi]
        mov ebx, [edx]SoundSample.loop_start
        add ebx, ecx
        cmp ebx, eax
        jg voice_check_end
        sub eax, ecx
        mov [edi], eax
        mov eax, [esi]SoundVoice.loop_remaining
        dec eax
        mov [esi]SoundVoice.loop_remaining, eax
        jne voice_wrap
voice_check_end:
        mov eax, [edi]
        cmp [edx]SoundSample.length, eax
        jg voice_virtual_next
        mov [esi]SoundVoice.frequency, 0
voice_virtual_next:
        mov esi, [esi]SoundVoice.next_active
        test esi, esi
        jne voice_virtual
voice_done:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* The mode selects a slot once. Each COM call reloads its receiver. */
static __inline int32_t Audio_SilenceBufferSlot(AudioDSBuffer **slot)
{
    int32_t i;

    (*slot)->lpVtbl->Stop(*slot);
    g_dsIsPlaying = 0;
    if ((*slot)->lpVtbl->Lock(*slot, 0U, (uint32_t)g_dsBufferByteSize,
                              &g_dsLockPtr1, &g_dsLockBytes1,
                              &g_dsLockPtr2, &g_dsLockBytes2, 0U) != 0) {
        return 0;
    }
    for (i = 0; i < g_dsBufferByteSize; i++) {
        ((uint8_t *)g_dsLockPtr1)[i] = 0;
    }
    (*slot)->lpVtbl->Unlock(*slot, g_dsLockPtr1, g_dsLockBytes1, g_dsLockPtr2, g_dsLockBytes2);
    return 0;
}

/*
 * @original Audio_SilenceDirectSoundBuffer (IGN_WIN.EXE @ 0x004673D0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_SilenceDirectSoundBuffer(void) {
    if (g_dsInitialized != 1) {
        return 0;
    }
    if (g_dsUsePrimaryOnly == 1) {
        return Audio_SilenceBufferSlot(&g_dsPrimaryBuffer);
    }
    return Audio_SilenceBufferSlot(&g_dsSecondaryBuffer);
}

/*
 * @original Audio_InitVoicePool (IGN_WIN.EXE @ 0x00465FD0, audio.c)
 * @fidelity EXACT
 * Keep the cursor before the counter and this complete definition after silence
 * for the qualified VC4.2 owner context. The sample and next links stay untouched.
 * See docs/ghidra/windows_audio_pool_c_recovery.md.
 */
int32_t Audio_InitVoicePool(SoundVoicePool *pool) {
    SoundVoice *v;
    int32_t i;

    /* Advance the typed cursor; sample and next_active remain untouched. */
    v = pool->voices;
    pool->active_head = NULL;
    for (i = 0; i < 256; i++) {
        pool->free_stack[i] = v;
        v->position_int = 0;
        v->position_frac = 0;
        v->volume = 0;
        v->frequency = 0;
        v->loop_remaining = 0;
        v->priority_bias = 0;
        v->retention_mode = 0;
        ++v;
    }
    pool->free_count = 256;
    pool->master_volume = 0x10000;
    return 1;
}

/* @original Audio_ReclaimFinishedVoices (IGN_WIN.EXE @ 0x00467120, original source unknown)
 * @fidelity EXACT
 * Reload the removed voice's next link after publishing the free-stack entry
 * and count, retaining aliases and unchecked indices. This complete C definition
 * follows silence to preserve VC4.2 allocation in the complete audio owner.
 * See docs/ghidra/windows_audio_reclaim_c_recovery.md.
 */
int32_t Audio_ReclaimFinishedVoices(SoundVoicePool *pool) {
    SoundVoice *cur;
    SoundVoice *prev;

    prev = NULL;
    cur = pool->active_head;
    while (cur != NULL) {
        if (cur->frequency == 0 && cur->retention_mode != 1) {
            SoundVoice *next = cur->next_active;
            if (prev == NULL) {
                pool->active_head = next;
            } else {
                prev->next_active = next;
            }
            pool->free_stack[pool->free_count] = cur;
            pool->free_count++;
        } else {
            prev = cur;
        }
        cur = cur->next_active;
    }
    return 1;
}

static __inline void Audio_QueryLockCursors(AudioDSBuffer **slot)
{
    if (g_dsIsPlaying == 0) {
        (*slot)->lpVtbl->Play(*slot, 0U, 0U, 1U);
        g_dsIsPlaying = 1;
    }
    (*slot)->lpVtbl->GetCurrentPosition(*slot, (uint32_t *)&g_dsPlayCursor, (uint32_t *)&g_dsWriteCursor);
}

/* Both inlined paths read their own buffer slot after the cursor query. */
enum { AUDIO_DS_LOCK_METHOD = offsetof(AudioDSBufferVtbl, Lock) };

#define AUDIO_DS_BUFFER_LOST 0x88780096U

#define AUDIO_LOCK_FUNCTION Audio_LockPrimarySlot
#define AUDIO_LOCK_BUFFER g_dsPrimaryBuffer
#include "audio_lock_slot.h"
#undef AUDIO_LOCK_BUFFER
#undef AUDIO_LOCK_FUNCTION

#define AUDIO_LOCK_FUNCTION Audio_LockSecondarySlot
#define AUDIO_LOCK_BUFFER g_dsSecondaryBuffer
#include "audio_lock_slot.h"
#undef AUDIO_LOCK_BUFFER
#undef AUDIO_LOCK_FUNCTION

/*
 * @original Audio_LockDirectSoundBuffer (IGN_WIN.EXE @ 0x00467510, audio.c)
 * @fidelity EXACT
 */
SoundLockInfo *Audio_LockDirectSoundBuffer(void) {
    if (g_dsInitialized != 1) {
        return NULL;
    }
    if (g_dsUsePrimaryOnly == 1) {
        return Audio_LockPrimarySlot();
    }
    return Audio_LockSecondarySlot();
}

static __inline int32_t Audio_UnlockBufferSlot(AudioDSBuffer **slot)
{
    (*slot)->lpVtbl->Unlock(*slot, g_dsLockPtr1, g_dsLockBytes1, g_dsLockPtr2, g_dsLockBytes2);
    (*(volatile int32_t *)&g_dsNextWriteOffset) += g_dsSamplesPerTick * g_dsBlockAlign;
    /* The guard reads offset before size. Each iteration reloads the size
     * for subtraction and reuses it for the signed comparison. See
     * docs/ghidra/windows_audio_directsound_and_lifecycle.md. */
    __asm {
        mov ecx, g_dsNextWriteOffset
        cmp g_dsBufferByteSize, ecx
        jg cursor_ready
    wrap_cursor:
        mov eax, g_dsBufferByteSize
        sub g_dsNextWriteOffset, eax
        cmp eax, g_dsNextWriteOffset
        jle wrap_cursor
    cursor_ready:
    }
    return 0;
}

/*
 * @original Audio_UnlockDirectSoundBuffer (IGN_WIN.EXE @ 0x004677F0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_UnlockDirectSoundBuffer(void) {
    if (g_dsInitialized != 1) {
        return 0;
    }
    if (g_dsUsePrimaryOnly == 1) {
        return Audio_UnlockBufferSlot(&g_dsPrimaryBuffer);
    }
    return Audio_UnlockBufferSlot(&g_dsSecondaryBuffer);
}

/*
 * @original Audio_ShutdownDirectSound (IGN_WIN.EXE @ 0x004678B0, audio.c)
 * @fidelity EXACT
 */
int32_t Audio_ShutdownDirectSound(void) {
    if (g_dsInitialized != 1) {
        return 0;
    }
    g_dsInitialized = 0;
    if (g_dsObject != NULL) {
        if (g_dsSecondaryBuffer != NULL) {
            g_dsSecondaryBuffer->lpVtbl->Release(g_dsSecondaryBuffer);
            g_dsSecondaryBuffer = NULL;
        }
        if (g_dsPrimaryBuffer != NULL) {
            g_dsPrimaryBuffer->lpVtbl->Release(g_dsPrimaryBuffer);
            g_dsPrimaryBuffer = NULL;
        }
        g_dsObject->lpVtbl->Release(g_dsObject);
        g_dsObject = NULL;
    }
    return 0;
}

#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>

char g_soundExtensionGusPat[12] = "GF1PATCH110"; /* VA 0x004BA9B4 */
char g_soundExtensionXi[4] = ".XI";             /* VA 0x004BA9C0 */
char g_soundExtensionRw8[8] = ".RW8";           /* VA 0x004BA9C4 */
char g_soundExtensionPat[8] = ".PAT";           /* VA 0x004BA9CC */
char g_soundExtensionWav[8] = ".WAV";           /* VA 0x004BA9D4 */
char g_soundSearchAll[8] = "\\*.*";            /* VA 0x004BA9DC */

/*
 * @original Audio_LoadPatSample (IGN_WIN.EXE @ 0x004582B0, audio.c)
 * @fidelity EXACT
 */
/* Complete symbolic exception after41 complete-owner C trials. Preserve the
 * original file reads, signed divisions, field publication and cleanup order.
 * See windows_audio_pat_loader_schedule.md. */
__declspec(naked)
int32_t Audio_LoadPatSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index) {
    extern char g_fileReadMode[3];
    typedef struct AudioPatCallerFrame {
        uint32_t saved_edi, saved_esi, saved_ebx;
        char magic[12];
        uint8_t header[335];
        void *return_address;
        const char *filename;
        int32_t bank_index, group_index, sample_index;
    } AudioPatCallerFrame;
    enum {
        PAT_MAGIC=offsetof(AudioPatCallerFrame,magic),
        PAT_HEADER=offsetof(AudioPatCallerFrame,header),
        PAT_LOCAL_BYTES=offsetof(AudioPatCallerFrame,return_address)-PAT_MAGIC,
        PAT_HEADER_BYTES=sizeof(((AudioPatCallerFrame *)0)->header),
        PAT_FILENAME=offsetof(AudioPatCallerFrame,filename),
        PAT_BANK=offsetof(AudioPatCallerFrame,bank_index),
        PAT_GROUP=offsetof(AudioPatCallerFrame,group_index),
        PAT_SAMPLE=offsetof(AudioPatCallerFrame,sample_index),
        PAT_WAVE_SIZE=PAT_HEADER+247,
        PAT_LOOP_START=PAT_HEADER+251,
        PAT_LOOP_END=PAT_HEADER+255,
        PAT_RATE=PAT_HEADER+259,
        PAT_MODE=PAT_HEADER+294
    };
    typedef char Audio_PatFrame380[(sizeof(AudioPatCallerFrame)==380 && PAT_MAGIC==12 && PAT_HEADER==24 && PAT_LOCAL_BYTES==348 && PAT_FILENAME==364 && PAT_BANK==368 && PAT_GROUP==372 && PAT_SAMPLE==376) ? 1 : -1];
    __asm {
        mov eax, dword ptr [g_soundExtensionGusPat]
        sub esp, PAT_LOCAL_BYTES
        mov ecx, offset g_soundExtensionGusPat
        push ebx
        lea edx, [esp+PAT_MAGIC-8]
        push esi
        push edi
        mov ebx, [ecx+4]
        mov ecx, [ecx+8]
        push offset g_fileReadMode
        mov [edx], eax
        mov eax, [esp+PAT_FILENAME+4]
        push eax
        mov [edx+4], ebx
        mov [edx+8], ecx
        call fopen
        add esp, 8
        mov edi, eax
        test edi, edi
        jne pat_read_header
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_read_header:
        lea eax, [esp+PAT_HEADER]
        push edi
        push 1
        push PAT_HEADER_BYTES
        push eax
        call fread
        add esp, 16
        test eax, eax
        jne pat_compare_magic
        push edi
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_compare_magic:
        lea eax, [esp+PAT_MAGIC]
        lea ecx, [esp+PAT_HEADER]
pat_compare_pair:
        mov dl, [eax]
        cmp dl, [ecx]
        jne pat_magic_mismatch
        or dl, dl
        je pat_magic_equal
        mov dl, [eax+1]
        cmp dl, [ecx+1]
        jne pat_magic_mismatch
        add eax, 2
        add ecx, 2
        or dl, dl
        jne pat_compare_pair
pat_magic_equal:
        xor eax, eax
        jmp pat_magic_result
pat_magic_mismatch:
        sbb eax, eax
        sbb eax, -1
pat_magic_result:
        test eax, eax
        je pat_allocate
        push edi
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_allocate:
        mov ebx, [esp+PAT_WAVE_SIZE]
        push ebx
        call Audio_AllocSample
        add esp, 4
        mov esi, eax
        test esi, esi
        push edi
        jne pat_read_wave
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_read_wave:
        push ebx
        mov eax, [esi]SoundSample.data
        push 1
        push eax
        call fread
        add esp, 16
        cmp ebx, eax
        je pat_close_file
        push esi
        call Audio_FreeSample
        add esp, 4
        push edi
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_close_file:
        push edi
        call fclose
        add esp, 4
        test eax, eax
        je pat_publish_metadata
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_publish_metadata:
        mov [esi]SoundSample.length, ebx
        mov eax, [esp+PAT_LOOP_START]
        mov [esi]SoundSample.loop_start, eax
        mov ecx, [esp+PAT_LOOP_END]
        sub ecx, eax
        xor eax, eax
        mov [esi]SoundSample.loop_length, ecx
        mov al, byte ptr [esp+PAT_MODE]
        and eax, 1
        lea ecx, [eax*8+8]
        xor eax, eax
        mov [esi]SoundSample.bits_per_sample, ecx
        mov ax, word ptr [esp+PAT_RATE]
        mov [esi]SoundSample.sample_rate, eax
        cmp [esi]SoundSample.bits_per_sample, 16
        jne pat_sign_flag
        mov eax, [esi]SoundSample.length
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.length, eax
        mov eax, [esi]SoundSample.loop_start
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.loop_start, eax
        mov eax, [esi]SoundSample.loop_length
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.loop_length, eax
pat_sign_flag:
        test byte ptr [esp+PAT_MODE], 2
        je pat_build_envelope
        push esi
        call Audio_ConvertSampleSign
        add esp, 4
pat_build_envelope:
        push esi
        call Audio_BuildSampleEnvelope
        add esp, 4
        cmp [esi]SoundSample.loop_length, 0
        jne pat_store_sample
        mov eax, [esi]SoundSample.length
        sub eax, [esi]SoundSample.loop_start
        mov [esi]SoundSample.loop_length, eax
pat_store_sample:
        mov eax, [esp+PAT_SAMPLE]
        push esi
        mov ecx, [esp+PAT_GROUP+4]
        push eax
        mov edx, [esp+PAT_BANK+8]
        push ecx
        push edx
        call Audio_StoreSample
        add esp, 16
        test eax, eax
        jne pat_success
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
pat_success:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        add esp, PAT_LOCAL_BYTES
        ret
    }
}

/*
 * @original Audio_LoadXiSample (IGN_WIN.EXE @ 0x004584D0, audio.c)
 * @fidelity EXACT
 */
/* Native caller-frame, narrow accumulators and error exits after rejected
 * complete-owner C forms; see windows_audio_xi_loader_schedule.md. */
__declspec(naked)
int32_t Audio_LoadXiSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index)
{
    extern char g_fileReadMode[3];
    typedef struct AudioXiCallerFrame {
        uint32_t saved_edi, saved_esi, saved_ebx;
        uint8_t header[40];
        void *return_address;
        const char *filename;
        int32_t bank_index, group_index, sample_index;
    } AudioXiCallerFrame;
    enum {
        XI_HEADER=offsetof(AudioXiCallerFrame,header),
        XI_LOCAL_BYTES=sizeof(((AudioXiCallerFrame *)0)->header),
        XI_FILENAME=offsetof(AudioXiCallerFrame,filename),
        XI_BANK=offsetof(AudioXiCallerFrame,bank_index),
        XI_GROUP=offsetof(AudioXiCallerFrame,group_index),
        XI_SAMPLE=offsetof(AudioXiCallerFrame,sample_index),
        XI_LOOP_START=XI_HEADER+4, XI_LOOP_LENGTH=XI_HEADER+8,
        XI_TYPE=XI_HEADER+14, XI_FILE_HEADER=0x12a
    };
    typedef char Audio_XiFrame72[(sizeof(AudioXiCallerFrame)==72 &&
        offsetof(AudioXiCallerFrame,saved_edi)==0 &&
        offsetof(AudioXiCallerFrame,saved_esi)==4 &&
        offsetof(AudioXiCallerFrame,saved_ebx)==8 && XI_HEADER==12 &&
        XI_LOCAL_BYTES==40 && offsetof(AudioXiCallerFrame,return_address)==52 &&
        XI_FILENAME==56 && XI_BANK==60 && XI_GROUP==64 && XI_SAMPLE==68) ? 1 : -1];
    __asm {
        mov eax, [esp+4]
        sub esp, XI_LOCAL_BYTES
        push ebx
        push esi
        push edi
        push offset g_fileReadMode
        push eax
        call fopen
        add esp, 8
        mov edi, eax
        test edi, edi
        jne xi_seek_header
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_seek_header:
        push SEEK_SET
        push XI_FILE_HEADER
        push edi
        call fseek
        add esp, 12
        test eax, eax
        push edi
        je xi_read_header
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_read_header:
        lea eax, [esp+XI_HEADER+4]
        push 1
        push XI_LOCAL_BYTES
        push eax
        call fread
        add esp, 16
        test eax, eax
        jne xi_allocate_sample
        push edi
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_allocate_sample:
        mov ebx, [esp+XI_HEADER]
        push ebx
        call Audio_AllocSample
        add esp, 4
        mov esi, eax
        test esi, esi
        push edi
        jne xi_read_wave
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_read_wave:
        push ebx
        mov eax, [esi]SoundSample.data
        push 1
        push eax
        call fread
        add esp, 16
        cmp ebx, eax
        je xi_close_file
        push esi
        call Audio_FreeSample
        add esp, 4
        push edi
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_close_file:
        push edi
        call fclose
        add esp, 4
        test eax, eax
        je xi_publish_metadata
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_publish_metadata:
        mov [esi]SoundSample.length, ebx
        mov eax, [esp+XI_LOOP_START]
        mov [esi]SoundSample.loop_start, eax
        mov ecx, [esp+XI_LOOP_LENGTH]
        mov [esi]SoundSample.loop_length, ecx
        mov al, byte ptr [esp+XI_TYPE]
        and al, 10h
        shr al, 1
        movsx eax, al
        add eax, 8
        mov [esi]SoundSample.bits_per_sample, eax
        mov [esi]SoundSample.sample_rate, 22050
        cmp [esi]SoundSample.bits_per_sample, 16
        jne xi_decode
        mov eax, [esi]SoundSample.length
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.length, eax
        mov eax, [esi]SoundSample.loop_start
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.loop_start, eax
        mov eax, [esi]SoundSample.loop_length
        cdq
        sub eax, edx
        sar eax, 1
        mov [esi]SoundSample.loop_length, eax
xi_decode:
        mov eax, [esi]SoundSample.bits_per_sample
        cmp eax, 8
        jne xi_decode16
        xor edx, edx
        mov ecx, [esi]SoundSample.data
        xor eax, eax
        cmp [esi]SoundSample.length, edx
        jle xi_build_envelope
xi_delta8:
        lea edi, [eax+ecx]
        inc eax
        add dl, byte ptr [edi]
        mov byte ptr [edi], dl
        cmp [esi]SoundSample.length, eax
        jg xi_delta8
        jmp xi_build_envelope
xi_decode16:
        cmp eax, 16
        jne xi_build_envelope
        xor edx, edx
        mov ecx, [esi]SoundSample.data
        xor eax, eax
        cmp [esi]SoundSample.length, edx
        jle xi_build_envelope
xi_delta16:
        add dx, word ptr [ecx]
        add ecx, 2
        mov word ptr [ecx-2], dx
        inc eax
        cmp [esi]SoundSample.length, eax
        jg xi_delta16
xi_build_envelope:
        push esi
        call Audio_BuildSampleEnvelope
        add esp, 4
        cmp [esi]SoundSample.loop_length, 0
        jne xi_store
        mov eax, [esi]SoundSample.length
        sub eax, [esi]SoundSample.loop_start
        mov [esi]SoundSample.loop_length, eax
xi_store:
        mov eax, [esp+XI_SAMPLE]
        push esi
        mov ecx, [esp+XI_GROUP+4]
        push eax
        mov edx, [esp+XI_BANK+8]
        push ecx
        push edx
        call Audio_StoreSample
        add esp, 16
        test eax, eax
        jne xi_success
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
xi_success:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        add esp, XI_LOCAL_BYTES
        ret
    }
}
/*
 * @original Audio_LoadRawSample (IGN_WIN.EXE @ 0x004586A0, audio.c)
 * @fidelity EXACT
 */
/* Native CMP direction, error exits and caller stack schedule after rejected
 * complete-owner C forms; see windows_audio_raw_matching.md. */
__declspec(naked)
int32_t Audio_LoadRawSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index)
{
    extern char g_fileReadMode[3];
    typedef struct AudioRawCallerFrame {
        uint32_t saved_edi, saved_esi, saved_ebx;
        void *return_address;
        const char *filename;
        int32_t bank_index, group_index, sample_index;
    } AudioRawCallerFrame;
    enum {
        RAW_FILENAME = offsetof(AudioRawCallerFrame, filename),
        RAW_SAMPLE_INDEX = offsetof(AudioRawCallerFrame, sample_index)
    };
    typedef char Audio_RawCallerFrame32[(sizeof(AudioRawCallerFrame)==32 &&
        offsetof(AudioRawCallerFrame,saved_edi)==0 &&
        offsetof(AudioRawCallerFrame,saved_esi)==4 &&
        offsetof(AudioRawCallerFrame,saved_ebx)==8 &&
        offsetof(AudioRawCallerFrame,return_address)==12 && RAW_FILENAME==16 &&
        offsetof(AudioRawCallerFrame,bank_index)==20 &&
        offsetof(AudioRawCallerFrame,group_index)==24 && RAW_SAMPLE_INDEX==28) ? 1 : -1];
    __asm {
        push ebx
        push esi
        mov ebx, [esp+RAW_FILENAME-4]
        push edi
        push 8000h
        push ebx
        call _open
        add esp, 8
        mov esi, eax
        cmp esi, -1
        jne raw_measure
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_measure:
        push esi
        call _filelength
        add esp, 4
        mov edi, eax
        push esi
        call _close
        add esp, 4
        test esi, esi
        jne raw_allocate
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_allocate:
        push edi
        call Audio_AllocSample
        add esp, 4
        mov esi, eax
        test esi, esi
        jne raw_open_stream
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_open_stream:
        push offset g_fileReadMode
        push ebx
        call fopen
        add esp, 8
        mov ebx, eax
        test ebx, ebx
        jne raw_read
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_read:
        push ebx
        mov eax, [esi]SoundSample.data
        push edi
        push 1
        push eax
        call fread
        add esp, 16
        cmp edi, eax
        je raw_close_stream
        push esi
        call Audio_FreeSample
        add esp, 4
        push ebx
        call fclose
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_close_stream:
        push ebx
        call fclose
        add esp, 4
        test eax, eax
        je raw_initialize
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_initialize:
        push esi
        mov [esi]SoundSample.length, edi
        mov [esi]SoundSample.loop_start, 0
        mov [esi]SoundSample.loop_length, edi
        mov [esi]SoundSample.bits_per_sample, 8
        mov [esi]SoundSample.sample_rate, 22050
        call Audio_BuildSampleEnvelope
        add esp, 4
        cmp [esi]SoundSample.loop_length, 0
        jne raw_store
        mov eax, [esi]SoundSample.length
        sub eax, [esi]SoundSample.loop_start
        mov [esi]SoundSample.loop_length, eax
raw_store:
        mov eax, [esp+RAW_SAMPLE_INDEX]
        push esi
        mov ecx, [esp+RAW_SAMPLE_INDEX]
        push eax
        mov edx, [esp+RAW_SAMPLE_INDEX]
        push ecx
        push edx
        call Audio_StoreSample
        add esp, 16
        test eax, eax
        jne raw_success
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
raw_success:
        mov eax, 1
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Audio_LoadWavSample (IGN_WIN.EXE @ 0x004587D0, audio.c)
 * @fidelity EXACT
 */
/* Native chunk records, signed arithmetic and distinct error exits after
 * rejected complete-owner C forms; see windows_audio_wav_loader_schedule.md. */
__declspec(naked)
int32_t Audio_LoadWavSample(const char *filename, int32_t bank_index, int32_t group_index, int32_t sample_index)
{
    extern char g_fileReadMode[3];
    typedef struct AudioWavChunk { int32_t id, size; } AudioWavChunk;
    typedef struct AudioWavFormatBody {
        uint16_t format_tag, channels;
        uint32_t rate, average_bytes;
        uint16_t block_align;
        int16_t bits;
    } AudioWavFormatBody;
    typedef struct AudioWavFormat { AudioWavChunk header; AudioWavFormatBody body; } AudioWavFormat;
    typedef struct AudioWavFact { AudioWavChunk header; uint32_t body; } AudioWavFact;
    typedef struct AudioWavSampler { AudioWavChunk header; uint32_t body[21]; } AudioWavSampler;
    typedef struct AudioWavCallerFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        AudioWavChunk chunk;
        uint32_t riff[3];
        AudioWavFormat fmt;
        AudioWavFact fact;
        AudioWavSampler smpl;
        void *return_address;
        const char *filename;
        int32_t bank_index, group_index, sample_index;
    } AudioWavCallerFrame;
    enum {
        WAV_CHUNK=offsetof(AudioWavCallerFrame,chunk),
        WAV_RIFF=offsetof(AudioWavCallerFrame,riff),
        WAV_FMT=offsetof(AudioWavCallerFrame,fmt),
        WAV_FMT_BODY=WAV_FMT+offsetof(AudioWavFormat,body),
        WAV_FACT=offsetof(AudioWavCallerFrame,fact),
        WAV_FACT_BODY=WAV_FACT+offsetof(AudioWavFact,body),
        WAV_SMPL=offsetof(AudioWavCallerFrame,smpl),
        WAV_SMPL_BODY=WAV_SMPL+offsetof(AudioWavSampler,body),
        WAV_LOOP_COUNT=WAV_SMPL_BODY+7*sizeof(uint32_t),
        WAV_LOOP_START=WAV_SMPL_BODY+11*sizeof(uint32_t),
        WAV_LOOP_END=WAV_SMPL_BODY+12*sizeof(uint32_t),
        WAV_LOCAL_BYTES=offsetof(AudioWavCallerFrame,return_address)-WAV_CHUNK,
        WAV_FILENAME=offsetof(AudioWavCallerFrame,filename),
        WAV_BANK=offsetof(AudioWavCallerFrame,bank_index),
        WAV_GROUP=offsetof(AudioWavCallerFrame,group_index),
        WAV_SAMPLE=offsetof(AudioWavCallerFrame,sample_index),
        WAV_RIFF_ID=0x46464952, WAV_WAVE_ID=0x45564157,
        WAV_FMT_ID=0x20746d66, WAV_DATA_ID=0x61746164,
        WAV_SMPL_ID=0x6c706d73, WAV_FACT_ID=0x74636166
    };
    typedef char Audio_WavFrame184[(sizeof(AudioWavCallerFrame)==184 &&
        offsetof(AudioWavCallerFrame,saved_ebp)==0 &&
        offsetof(AudioWavCallerFrame,saved_edi)==4 &&
        offsetof(AudioWavCallerFrame,saved_esi)==8 &&
        offsetof(AudioWavCallerFrame,saved_ebx)==12 &&
        sizeof(AudioWavChunk)==8 && sizeof(AudioWavFormatBody)==16 &&
        offsetof(AudioWavFormatBody,format_tag)==0 &&
        offsetof(AudioWavFormatBody,channels)==2 &&
        offsetof(AudioWavFormatBody,rate)==4 &&
        offsetof(AudioWavFormatBody,average_bytes)==8 &&
        offsetof(AudioWavFormatBody,block_align)==12 &&
        offsetof(AudioWavFormatBody,bits)==14 &&
        sizeof(AudioWavFormat)==24 && sizeof(AudioWavFact)==12 &&
        sizeof(AudioWavSampler)==92 && WAV_CHUNK==16 && WAV_RIFF==24 &&
        WAV_FMT==36 && WAV_FMT_BODY==44 && WAV_FACT==60 && WAV_FACT_BODY==68 &&
        WAV_SMPL==72 && WAV_SMPL_BODY==80 && WAV_LOOP_COUNT==108 &&
        WAV_LOOP_START==124 && WAV_LOOP_END==128 && WAV_LOCAL_BYTES==148 &&
        offsetof(AudioWavCallerFrame,return_address)==164 &&
        WAV_FILENAME==168 && WAV_BANK==172 && WAV_GROUP==176 && WAV_SAMPLE==180) ? 1 : -1];
    __asm {
        sub esp, WAV_LOCAL_BYTES
        push ebx
        push esi
        push edi
        xor ebx, ebx
        push ebp
        xor esi, esi
        mov eax, [esp+WAV_FILENAME]
        push offset g_fileReadMode
        mov byte ptr [esp+WAV_FMT+4], bl
        push eax
        mov [esp+WAV_SMPL+8], ebx
        call fopen
        add esp, 8
        mov ebp, eax
        test ebp, ebp
        jne wav_read_riff
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_read_riff:
        lea eax, [esp+WAV_RIFF]
        push ebp
        push 12
        push 1
        push eax
        call fread
        add esp, 16
        cmp eax, 12
        je wav_check_riff
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_check_riff:
        cmp dword ptr [esp+WAV_RIFF], WAV_RIFF_ID
        jne wav_bad_riff
        cmp dword ptr [esp+WAV_RIFF+8], WAV_WAVE_ID
        jne wav_bad_riff
        mov eax, [esp+WAV_RIFF+4]
        mov edi, [esp+WAV_SMPL]
        sub eax, 4
        test eax, eax
        jle wav_close_file
wav_read_chunk:
        lea eax, [esp+WAV_CHUNK]
        push ebp
        push 1
        add ebx, 8
        push 8
        push eax
        call fread
        add esp, 16
        cmp eax, 1
        jne wav_bad_chunk_header
        mov eax, [esp+WAV_CHUNK]
        cmp eax, WAV_DATA_ID
        jg wav_upper_chunk
        je wav_data_chunk
        cmp eax, WAV_FMT_ID
        je wav_format_chunk
        jmp wav_unknown_chunk
wav_upper_chunk:
        cmp eax, WAV_SMPL_ID
        je wav_sampler_chunk
        cmp eax, WAV_FACT_ID
        je wav_fact_chunk
wav_unknown_chunk:
        mov eax, [esp+WAV_CHUNK+4]
        push SEEK_CUR
        push eax
        push ebp
        call fseek
        add esp, 12
        test eax, eax
        jne wav_bad_unknown_seek
        jmp wav_advance_chunk
wav_format_chunk:
        mov eax, [esp+WAV_CHUNK]
        mov ecx, [esp+WAV_CHUNK+4]
        lea edx, [esp+WAV_FMT_BODY]
        push ebp
        mov [esp+WAV_FMT+4], eax
        push 1
        mov [esp+WAV_FMT+12], ecx
        push 16
        push edx
        call fread
        add esp, 16
        cmp eax, 1
        jne wav_bad_format_read
        cmp dword ptr [esp+WAV_CHUNK+4], 16
        jle wav_advance_chunk
        mov eax, [esp+WAV_CHUNK+4]
        push SEEK_CUR
        sub eax, 16
        push eax
        push ebp
        call fseek
        add esp, 12
        test eax, eax
        jne wav_bad_format_seek
        jmp wav_advance_chunk
wav_data_chunk:
        mov edi, [esp+WAV_CHUNK+4]
        push edi
        call Audio_AllocSample
        add esp, 4
        mov esi, eax
        test esi, esi
        je wav_allocation_failed
        push ebp
        mov eax, [esi]SoundSample.data
        push edi
        push 1
        push eax
        call fread
        add esp, 16
        cmp edi, eax
        jne wav_bad_data_read
        jmp wav_advance_chunk
wav_sampler_chunk:
        mov eax, [esp+WAV_CHUNK]
        mov ecx, [esp+WAV_CHUNK+4]
        mov [esp+WAV_SMPL], eax
        cmp ecx, 84
        mov eax, ecx
        mov [esp+WAV_SMPL+4], ecx
        jle wav_sampler_read_size
        mov eax, 84
wav_sampler_read_size:
        push ebp
        push 1
        push eax
        lea eax, [esp+WAV_SMPL_BODY+12]
        push eax
        call fread
        add esp, 16
        cmp eax, 1
        jne wav_bad_sampler_read
        cmp dword ptr [esp+WAV_CHUNK+4], 84
        jle wav_advance_chunk
        mov eax, [esp+WAV_CHUNK+4]
        push SEEK_CUR
        sub eax, 84
        push eax
        push ebp
        call fseek
        add esp, 12
        test eax, eax
        jne wav_bad_sampler_seek
        jmp wav_advance_chunk
wav_fact_chunk:
        mov eax, [esp+WAV_CHUNK]
        mov ecx, [esp+WAV_CHUNK+4]
        lea edx, [esp+WAV_FACT_BODY]
        push ebp
        mov [esp+WAV_FACT+4], eax
        push 1
        mov [esp+WAV_FACT+12], ecx
        push 4
        push edx
        call fread
        add esp, 16
        cmp eax, 1
        jne wav_bad_fact_read
        cmp dword ptr [esp+WAV_CHUNK+4], 4
        jle wav_advance_chunk
        mov eax, [esp+WAV_CHUNK+4]
        push SEEK_CUR
        sub eax, 4
        push eax
        push ebp
        call fseek
        add esp, 12
        test eax, eax
        jne wav_bad_fact_seek
wav_advance_chunk:
        add ebx, [esp+WAV_CHUNK+4]
        mov eax, ebx
        cdq
        xor eax, edx
        sub eax, edx
        and eax, 1
        xor eax, edx
        sub eax, edx
        cmp eax, 1
        jne wav_test_riff_end
        push SEEK_CUR
        push 1
        push ebp
        call fseek
        add esp, 12
        test eax, eax
        jne wav_bad_padding_seek
        inc ebx
wav_test_riff_end:
        mov eax, [esp+WAV_RIFF+4]
        sub eax, 4
        cmp eax, ebx
        jg wav_read_chunk
        jmp wav_close_file
wav_bad_chunk_header:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_unknown_seek:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_format_read:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_format_seek:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_allocation_failed:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_data_read:
        push esi
        call Audio_FreeSample
        add esp, 4
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_sampler_read:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_sampler_seek:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_fact_read:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_fact_seek:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_padding_seek:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_close_file:
        push ebp
        call fclose
        add esp, 4
        test eax, eax
        je wav_test_sample
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_test_sample:
        test esi, esi
        jne wav_test_format_tag
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_test_format_tag:
        cmp dword ptr [esp+WAV_FMT], WAV_FMT_ID
        je wav_test_pcm
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_test_pcm:
        cmp word ptr [esp+WAV_FMT_BODY], 1
        je wav_test_mono
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_test_mono:
        cmp word ptr [esp+WAV_FMT_BODY+2], 1
        je wav_publish_metadata
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_publish_metadata:
        mov eax, [esp+WAV_FMT_BODY+4]
        mov [esi]SoundSample.sample_rate, eax
        lea eax, [edi*8]
        cdq
        movsx ecx, word ptr [esp+WAV_FMT_BODY+14]
        add ecx, 7
        and ecx, 0f8h
        idiv ecx
        mov [esi]SoundSample.bits_per_sample, ecx
        mov [esi]SoundSample.length, eax
        cmp dword ptr [esp+WAV_SMPL], WAV_SMPL_ID
        jne wav_no_sampler_loop
        cmp dword ptr [esp+WAV_LOOP_COUNT], 0
        je wav_no_sampler_loop
        lea edi, [esi]SoundSample.loop_start
        mov eax, [esp+WAV_LOOP_START]
        lea ebx, [esi]SoundSample.loop_length
        mov [edi], eax
        mov eax, [esp+WAV_LOOP_END]
        sub eax, [esp+WAV_LOOP_START]
        jmp wav_set_loop_length
wav_no_sampler_loop:
        lea edi, [esi]SoundSample.loop_start
        lea ebx, [esi]SoundSample.loop_length
        mov dword ptr [edi], 0
        mov eax, [esi]SoundSample.length
wav_set_loop_length:
        mov [ebx], eax
        cmp [esi]SoundSample.bits_per_sample, 8
        jne wav_build_envelope
        push esi
        call Audio_ConvertSampleSign
        add esp, 4
wav_build_envelope:
        push esi
        call Audio_BuildSampleEnvelope
        add esp, 4
        cmp dword ptr [ebx], 0
        jne wav_store
        mov eax, [esi]SoundSample.length
        sub eax, [edi]
        mov [ebx], eax
wav_store:
        mov eax, [esp+WAV_SAMPLE]
        push esi
        mov ecx, [esp+WAV_GROUP+4]
        push eax
        mov edx, [esp+WAV_BANK+8]
        push ecx
        push edx
        call Audio_StoreSample
        add esp, 16
        test eax, eax
        jne wav_success
        push esi
        call Audio_FreeSample
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_success:
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
wav_bad_riff:
        push ebp
        call fclose
        add esp, 4
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, WAV_LOCAL_BYTES
        ret
    }
}
/*
 * @original Audio_LoadSampleGroup (IGN_WIN.EXE @ 0x00458E00, audio.c)
 * @fidelity EXACT
 */
/* Native copied search suffix, string instructions and fixed comparisons after
 * rejected whole-owner C forms; see windows_audio_group_loader_schedule.md. */
__declspec(naked)
int32_t Audio_LoadSampleGroup(const char *dir_path, int32_t bank_index, int32_t group_index)
{
    typedef struct AudioGroupCallerFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        intptr_t search_handle;
        char search_suffix[5];
        uint8_t suffix_alignment[3];
        uint8_t extension_window[20]; /* Observed window, not a recovered capacity. */
        char pattern[256];
        struct _finddata_t find_data;
        void *return_address;
        const char *dir_path;
        int32_t bank_index, group_index;
    } AudioGroupCallerFrame;
    enum {
        AUDIO_GROUP_HANDLE=offsetof(AudioGroupCallerFrame,search_handle),
        AUDIO_GROUP_SUFFIX=offsetof(AudioGroupCallerFrame,search_suffix),
        AUDIO_GROUP_EXTENSION=offsetof(AudioGroupCallerFrame,extension_window),
        AUDIO_GROUP_PATTERN=offsetof(AudioGroupCallerFrame,pattern),
        AUDIO_GROUP_FIND=offsetof(AudioGroupCallerFrame,find_data),
        AUDIO_GROUP_NAME=AUDIO_GROUP_FIND+offsetof(struct _finddata_t,name),
        AUDIO_GROUP_LOCAL_BYTES=offsetof(AudioGroupCallerFrame,return_address)-AUDIO_GROUP_HANDLE,
        AUDIO_GROUP_DIR=offsetof(AudioGroupCallerFrame,dir_path),
        AUDIO_GROUP_BANK=offsetof(AudioGroupCallerFrame,bank_index),
        AUDIO_GROUP_INDEX=offsetof(AudioGroupCallerFrame,group_index),
        AUDIO_GROUP_WAV_COMPARE=5, AUDIO_GROUP_PAT_COMPARE=5,
        AUDIO_GROUP_RAW_COMPARE=5, AUDIO_GROUP_XI_COMPARE=4
    };
    typedef char Audio_GroupFrame600[(sizeof(AudioGroupCallerFrame)==600 &&
        offsetof(AudioGroupCallerFrame,saved_ebp)==0 &&
        offsetof(AudioGroupCallerFrame,saved_edi)==4 &&
        offsetof(AudioGroupCallerFrame,saved_esi)==8 &&
        offsetof(AudioGroupCallerFrame,saved_ebx)==12 &&
        AUDIO_GROUP_HANDLE==16 && AUDIO_GROUP_SUFFIX==20 && AUDIO_GROUP_EXTENSION==28 &&
        AUDIO_GROUP_PATTERN==48 && AUDIO_GROUP_FIND==304 && AUDIO_GROUP_NAME==324 &&
        sizeof(struct _finddata_t)==280 && offsetof(struct _finddata_t,attrib)==0 &&
        AUDIO_GROUP_LOCAL_BYTES==568 && offsetof(AudioGroupCallerFrame,return_address)==584 &&
        AUDIO_GROUP_DIR==588 && AUDIO_GROUP_BANK==592 && AUDIO_GROUP_INDEX==596) ? 1 : -1];
    __asm {
        sub esp, AUDIO_GROUP_LOCAL_BYTES
        mov eax, offset g_soundSearchAll
        lea ecx, [esp+AUDIO_GROUP_SUFFIX-16]
        push ebx
        push esi
        mov edx, [eax]
        push edi
        mov al, byte ptr [eax+4]
        push ebp
        xor ebx, ebx
        mov ebp, [esp+AUDIO_GROUP_BANK]
        mov [ecx], edx
        mov [ecx+4], al
        test ebp, ebp
        jl group_invalid
        cmp ebp, 7
        jg group_invalid
        cmp [esp+AUDIO_GROUP_INDEX], ebx
        jl group_invalid
        cmp dword ptr [esp+AUDIO_GROUP_INDEX], 127
        jg group_invalid
        mov eax, [esp+AUDIO_GROUP_INDEX]
        push eax
        push ebp
        call Audio_FreeSampleBankGroup
        mov edi, [esp+AUDIO_GROUP_DIR+8]
        add esp, 8
        mov ecx, 0ffffffffh
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        shr ecx, 2
        mov esi, edi
        lea edi, [esp+AUDIO_GROUP_PATTERN]
        rep movsd
        mov ecx, eax
        and ecx, 3
        rep movsb
        xor ecx, ecx
        cmp byte ptr [esp+AUDIO_GROUP_PATTERN], bl
        je group_search_length_done
 group_search_length:
        inc ecx
        cmp byte ptr [esp+ecx+AUDIO_GROUP_PATTERN], bl
        jne group_search_length
 group_search_length_done:
        cmp byte ptr [esp+ecx+AUDIO_GROUP_PATTERN-1], 5ch
        jne group_search_suffix
        dec ecx
 group_search_suffix:
        mov eax, [esp+AUDIO_GROUP_SUFFIX]
        mov [esp+ecx+AUDIO_GROUP_PATTERN], eax
        lea eax, [esp+AUDIO_GROUP_FIND]
        mov byte ptr [esp+ecx+AUDIO_GROUP_PATTERN+4], 0
        lea ecx, [esp+AUDIO_GROUP_PATTERN]
        push eax
        push ecx
        call _findfirst
        mov [esp+AUDIO_GROUP_HANDLE+8], eax
        add esp, 8
        inc eax
        cmp eax, 1
        sbb eax, eax
        jne group_search_done
 group_scan_entry:
        test byte ptr [esp+AUDIO_GROUP_FIND], 16h
        jne group_find_next
        cmp byte ptr [esp+AUDIO_GROUP_NAME], 30h
        jl group_find_next
        cmp byte ptr [esp+AUDIO_GROUP_NAME], 39h
        jg group_find_next
        xor ebx, ebx
        xor esi, esi
        cmp byte ptr [esp+AUDIO_GROUP_NAME], 30h
        jl group_index_done
        mov ecx, 30h
 group_parse_index:
        mov al, byte ptr [esp+esi+AUDIO_GROUP_NAME]
        cmp al, 39h
        jg group_index_done
        movsx edx, al
        lea eax, [ebx+ebx*4]
        inc esi
        lea ebx, [edx+eax*2-30h]
        cmp byte ptr [esp+esi+AUDIO_GROUP_NAME], cl
        jge group_parse_index
 group_index_done:
        mov edi, [esp+AUDIO_GROUP_DIR]
        mov ecx, 0ffffffffh
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        shr ecx, 2
        mov esi, edi
        lea edi, [esp+AUDIO_GROUP_PATTERN]
        rep movsd
        mov ecx, eax
        and ecx, 3
        rep movsb
        xor eax, eax
        cmp byte ptr [esp+AUDIO_GROUP_PATTERN], al
        je group_file_length_done
        xor ecx, ecx
 group_file_length:
        inc eax
        cmp byte ptr [esp+eax+AUDIO_GROUP_PATTERN], cl
        jne group_file_length
 group_file_length_done:
        cmp byte ptr [esp+eax+AUDIO_GROUP_PATTERN-1], 5ch
        je group_append_name
        mov byte ptr [esp+eax+AUDIO_GROUP_PATTERN], 5ch
        mov byte ptr [esp+eax+AUDIO_GROUP_PATTERN+1], 0
 group_append_name:
        lea edi, [esp+AUDIO_GROUP_NAME]
        mov ecx, 0ffffffffh
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov edx, ecx
        mov esi, edi
        mov ecx, 0ffffffffh
        lea edi, [esp+AUDIO_GROUP_PATTERN]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, edx
        shr ecx, 2
        rep movsd
        mov ecx, edx
        xor edx, edx
        and ecx, 3
        rep movsb
        cmp byte ptr [esp+AUDIO_GROUP_NAME], 2eh
        je group_copy_extension
        xor eax, eax
        mov ecx, 2eh
 group_find_dot:
        cmp byte ptr [esp+edx+AUDIO_GROUP_NAME], al
        je group_copy_extension
        inc edx
        cmp byte ptr [esp+edx+AUDIO_GROUP_NAME], cl
        jne group_find_dot
 group_copy_extension:
        lea edi, [esp+edx+AUDIO_GROUP_NAME]
        mov ecx, 0ffffffffh
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        shr ecx, 2
        mov esi, edi
        lea edi, [esp+AUDIO_GROUP_EXTENSION]
        rep movsd
        mov ecx, eax
        and ecx, 3
        rep movsb
        lea ecx, [esp+AUDIO_GROUP_EXTENSION]
        mov edi, offset g_soundExtensionWav
        push ecx
        call _strupr
        lea esi, [esp+AUDIO_GROUP_EXTENSION+4]
        add esp, 4
        mov ecx, AUDIO_GROUP_WAV_COMPARE
        repe cmpsb
        jne group_try_pat
        mov eax, [esp+AUDIO_GROUP_INDEX]
        push ebx
        lea ecx, [esp+AUDIO_GROUP_PATTERN+4]
        push eax
        push ebp
        push ecx
        call Audio_LoadWavSample
        add esp, 16
        cmp eax, 1
        je group_find_next
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
 group_try_pat:
        lea esi, [esp+AUDIO_GROUP_EXTENSION]
        mov edi, offset g_soundExtensionPat
        mov ecx, AUDIO_GROUP_PAT_COMPARE
        repe cmpsb
        jne group_try_raw
        mov eax, [esp+AUDIO_GROUP_INDEX]
        push ebx
        lea ecx, [esp+AUDIO_GROUP_PATTERN+4]
        push eax
        push ebp
        push ecx
        call Audio_LoadPatSample
        add esp, 16
        cmp eax, 1
        je group_find_next
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
 group_try_raw:
        lea esi, [esp+AUDIO_GROUP_EXTENSION]
        mov edi, offset g_soundExtensionRw8
        mov ecx, AUDIO_GROUP_RAW_COMPARE
        repe cmpsb
        jne group_try_xi
        mov eax, [esp+AUDIO_GROUP_INDEX]
        push ebx
        lea ecx, [esp+AUDIO_GROUP_PATTERN+4]
        push eax
        push ebp
        push ecx
        call Audio_LoadRawSample
        add esp, 16
        cmp eax, 1
        je group_find_next
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
 group_try_xi:
        lea esi, [esp+AUDIO_GROUP_EXTENSION]
        mov edi, offset g_soundExtensionXi
        mov ecx, AUDIO_GROUP_XI_COMPARE
        repe cmpsb
        jne group_find_next
        mov eax, [esp+AUDIO_GROUP_INDEX]
        push ebx
        lea ecx, [esp+AUDIO_GROUP_PATTERN+4]
        push eax
        push ebp
        push ecx
        call Audio_LoadXiSample
        add esp, 16
        cmp eax, 1
        jne group_xi_failed
 group_find_next:
        lea eax, [esp+AUDIO_GROUP_FIND]
        mov ecx, [esp+AUDIO_GROUP_HANDLE]
        push eax
        push ecx
        call _findnext
        add esp, 8
        test eax, eax
        je group_scan_entry
 group_search_done:
        mov eax, [esp+AUDIO_GROUP_HANDLE]
        push eax
        call _findclose
        add esp, 4
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
 group_xi_failed:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
 group_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, AUDIO_GROUP_LOCAL_BYTES
        ret
    }
}

/*
 * @original Audio_LoadSampleBank (IGN_WIN.EXE @ 0x00459140, audio.c)
 * @fidelity EXACT
 */
/* The empty path reads the preceding stack byte, and both string copies
 * follow the incoming direction flag. See windows_audio_banks_native.md. */
__declspec(naked)
int32_t Audio_LoadSampleBank(const char *base_dir, int32_t bank_index)
{
    typedef struct AudioBankCallerFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        uint32_t name_bytes;
        char search_suffix[5];
        unsigned char alignment[3];
        char path[256];
        struct _finddata_t entry;
        void *return_address;
        const char *base_dir;
        int32_t bank_index;
    } AudioBankCallerFrame;
    enum {
        BANK_BYTES = offsetof(AudioBankCallerFrame, name_bytes),
        BANK_SUFFIX = offsetof(AudioBankCallerFrame, search_suffix),
        BANK_PATH = offsetof(AudioBankCallerFrame, path),
        BANK_FIND = offsetof(AudioBankCallerFrame, entry),
        BANK_NAME = BANK_FIND + offsetof(struct _finddata_t, name),
        BANK_LOCALS = offsetof(AudioBankCallerFrame, return_address) - BANK_BYTES,
        BANK_DIR = offsetof(AudioBankCallerFrame, base_dir),
        BANK_INDEX = offsetof(AudioBankCallerFrame, bank_index)
    };
    typedef char Audio_BankFrameLayout[(BANK_BYTES == 16 && BANK_SUFFIX == 20 &&
        BANK_PATH == 28 && BANK_FIND == 284 && BANK_NAME == 304 &&
        sizeof(struct _finddata_t) == 280 && BANK_LOCALS == 548 &&
        BANK_DIR == 568 && BANK_INDEX == 572) ? 1 : -1];

#define BANK_COPY_BASE_PATH() \
    __asm mov ecx, 0ffffffffh \
    __asm sub eax, eax \
    __asm repne scasb \
    __asm not ecx \
    __asm sub edi, ecx \
    __asm mov eax, ecx \
    __asm shr ecx, 2 \
    __asm mov esi, edi \
    __asm lea edi, [esp+BANK_PATH] \
    __asm rep movsd \
    __asm mov ecx, eax \
    __asm and ecx, 3 \
    __asm rep movsb

    __asm {
        sub esp, BANK_LOCALS
        mov eax, offset g_soundSearchAll
        lea ecx, [esp+BANK_SUFFIX-16]
        push ebx
        push esi
        mov edx, [eax]
        push edi
        mov al, [eax+4]
        push ebp
        xor ebx, ebx
        mov [ecx], edx
        cmp [esp+BANK_INDEX], ebx
        mov [ecx+4], al
        jl bank_invalid
        cmp dword ptr [esp+BANK_INDEX], 7
        jg bank_invalid
        mov eax, [esp+BANK_INDEX]
        push eax
        call Audio_FreeSampleBank
        mov edi, [esp+BANK_DIR+4]
        add esp, 4
    }
    BANK_COPY_BASE_PATH()
    __asm {
        xor ecx, ecx
        cmp byte ptr [esp+BANK_PATH], bl
        je bank_search_length_done
 bank_search_length:
        inc ecx
        cmp byte ptr [esp+ecx+BANK_PATH], bl
        jne bank_search_length
 bank_search_length_done:
        cmp byte ptr [esp+ecx+BANK_PATH-1], 5ch
        jne bank_search_suffix
        dec ecx
 bank_search_suffix:
        mov eax, [esp+BANK_SUFFIX]
        mov [esp+ecx+BANK_PATH], eax
        lea eax, [esp+BANK_FIND]
        mov byte ptr [esp+ecx+BANK_PATH+4], 0
        lea ecx, [esp+BANK_PATH]
        push eax
        push ecx
        call _findfirst
        lea ecx, [eax+1]
        add esp, 8
        mov ebp, eax
        cmp ecx, 1
        sbb eax, eax
        jne bank_close
        mov ebx, '0'
    bank_entry:
        test byte ptr [esp+BANK_FIND], 10h
        je bank_next
        cmp byte ptr [esp+BANK_NAME], '.'
        je bank_next
        xor edx, edx
        xor esi, esi
        cmp byte ptr [esp+BANK_NAME], bl
        jl bank_group_path
    bank_digit:
        mov al, [esp+esi+BANK_NAME]
        cmp al, '9'
        jg bank_group_path
        movsx ecx, al
        lea eax, [edx+edx*4]
        inc esi
        lea edx, [ecx+eax*2-30h]
        cmp [esp+esi+BANK_NAME], bl
        jge bank_digit
    bank_group_path:
        mov edi, [esp+BANK_DIR]
    }
    BANK_COPY_BASE_PATH()
    __asm {
        xor ecx, ecx
        cmp byte ptr [esp+BANK_PATH], cl
        je bank_separator
        xor eax, eax
    bank_path_length:
        inc ecx
        cmp [esp+ecx+BANK_PATH], al
        jne bank_path_length
    bank_separator:
        cmp byte ptr [esp+ecx+BANK_PATH-1], 5ch
        je bank_append_name
        mov byte ptr [esp+ecx+BANK_PATH], 5ch
        mov byte ptr [esp+ecx+BANK_PATH+1], 0
    bank_append_name:
        lea edi, [esp+BANK_NAME]
        mov ecx, 0ffffffffh
        sub eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov [esp+BANK_BYTES], ecx
        mov esi, edi
        mov ecx, 0ffffffffh
        lea edi, [esp+BANK_PATH]
        sub eax, eax
        repne scasb
        dec edi
        mov ecx, [esp+BANK_BYTES]
        shr ecx, 2
        rep movsd
        mov ecx, [esp+BANK_BYTES]
        push edx
        and ecx, 3
        rep movsb
        mov eax, [esp+BANK_INDEX+4]
        lea ecx, [esp+BANK_PATH+4]
        push eax
        push ecx
        call Audio_LoadSampleGroup
        add esp, 12
    bank_next:
        lea eax, [esp+BANK_FIND]
        push eax
        push ebp
        call _findnext
        add esp, 8
        test eax, eax
        je bank_entry
    bank_close:
        push ebp
        call _findclose
        add esp, 4
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BANK_LOCALS
        ret
    bank_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BANK_LOCALS
        ret
    }
}
#undef BANK_COPY_BASE_PATH


typedef char AudioOutputWin32Layout[(sizeof(void *) == 4 && sizeof(uint32_t) == 4 &&
    sizeof(int16_t) == 2) ? 1 : -1];




/* Surface owns the original shared HWND cell; no duplicate audio storage. */
extern HWND volatile g_nativeSurfaceWindow; /* VA 0x00493738 */
int32_t __stdcall DirectSoundCreate(const GUID *device,
    AudioDSObject **object, void *outer);

typedef struct AudioDirectSoundInitFrame {
    AudioPCMFormat format;
    uint32_t secondary_tick;
    uint16_t secondary_align;
    AudioDSBufferDesc desc;
    int32_t channels[6];
    int32_t rates[6];
    int32_t bits[6];
    AudioDSBufferCaps buffer_caps;
    AudioDSCaps device_caps;
} AudioDirectSoundInitFrame;

typedef char Audio_InitFrameFormat[(offsetof(AudioDirectSoundInitFrame, format) == 0) ? 1 : -1];
typedef char Audio_InitFrameSecondaryTick[(offsetof(AudioDirectSoundInitFrame, secondary_tick) == 16) ? 1 : -1];
typedef char Audio_InitFrameSecondaryAlign[(offsetof(AudioDirectSoundInitFrame, secondary_align) == 20) ? 1 : -1];
typedef char Audio_InitFrameDesc[(offsetof(AudioDirectSoundInitFrame, desc) == 24) ? 1 : -1];
typedef char Audio_InitFrameChannels[(offsetof(AudioDirectSoundInitFrame, channels) == 44) ? 1 : -1];
typedef char Audio_InitFrameRates[(offsetof(AudioDirectSoundInitFrame, rates) == 68) ? 1 : -1];
typedef char Audio_InitFrameBits[(offsetof(AudioDirectSoundInitFrame, bits) == 92) ? 1 : -1];
typedef char Audio_InitFrameBufferCaps[(offsetof(AudioDirectSoundInitFrame, buffer_caps) == 116) ? 1 : -1];
typedef char Audio_InitFrameDeviceCaps[(offsetof(AudioDirectSoundInitFrame, device_caps) == 136) ? 1 : -1];
typedef char Audio_InitFrameSize[(sizeof(AudioDirectSoundInitFrame) == 232) ? 1 : -1];

/* @original Audio_InitDirectSound (IGN_WIN.EXE @ 0x00467920, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-013
 */
int32_t Audio_InitDirectSound(void)
{
    AudioDirectSoundInitFrame frame;
    int32_t rate, bits, channels;
    int32_t index;
    uint32_t tick = 0, byte_rate = 0, latency, maximum;
    uint16_t align;
    uint32_t *words;
    int32_t result = 0;

    frame.channels[0] = 1;
    frame.channels[1] = 2;
    frame.channels[2] = 1;
    frame.channels[3] = 1;
    frame.channels[4] = 2;
    frame.channels[5] = 2;
    frame.rates[0] = 22050;
    frame.rates[1] = 22050;
    frame.rates[2] = 44100;
    frame.rates[3] = 22050;
    frame.rates[4] = 22050;
    frame.rates[5] = 44100;
    frame.bits[0] = 16;
    frame.bits[1] = 16;
    frame.bits[2] = 16;
    frame.bits[3] = 8;
    frame.bits[4] = 8;
    frame.bits[5] = 8;

    if (g_dsInitialized == 1) {
        return 0;
    }
    g_dsOpaqueMode = 4;
    g_dsPrimaryBuffer = NULL;
    g_dsSecondaryBuffer = NULL;
    g_dsUsePrimaryOnly = 0;
    g_dsInitialized = 0;
    if (DirectSoundCreate(NULL, &g_dsObject, NULL) != 0) {
        return 0;
    }
/* The two cooperative paths retain distinct SetFormat call sites. */
#define AUDIO_NEGOTIATE_FORMAT(primary_mode) \
    do { \
        memset(&frame.desc, 0, sizeof(frame.desc)); \
        frame.desc.size = 20; \
        frame.desc.flags = 1; \
        frame.desc.buffer_bytes = 0; \
        frame.desc.format = NULL; \
        if (g_dsObject->lpVtbl->CreateSoundBuffer(g_dsObject, &frame.desc, &g_dsPrimaryBuffer, NULL) != 0) { \
            return 0; \
        } \
        for (index = 0; index < 6; index++) { \
            channels = frame.channels[index]; \
            bits = frame.bits[index]; \
            rate = frame.rates[index]; \
            memset(&frame.format, 0, sizeof(frame.format)); \
            frame.format.tag = 1; \
            frame.format.channels = (uint16_t)channels; \
            frame.format.sample_rate = rate; \
            align = (uint16_t)((bits * channels) / 8); \
            if (!primary_mode) { \
                frame.secondary_align = (uint16_t)align; \
            } \
            frame.format.block_align = (uint16_t)align; \
            frame.format.bits_per_sample = (uint16_t)bits; \
            g_dsBlockAlign = (int32_t)align; \
            byte_rate = align * rate; \
            tick = rate / 100u; \
            if (!primary_mode) { frame.secondary_tick = tick; } \
            frame.format.bytes_per_second = byte_rate; \
            result = g_dsPrimaryBuffer->lpVtbl->SetFormat(g_dsPrimaryBuffer, &frame.format); \
            g_dsSampleRate = primary_mode ? frame.rates[index] : rate; \
            if (primary_mode) { \
                g_dsChannelFlags = channels - 1; \
                g_dsBitsPerSample = bits; \
            } else { \
                g_dsBitsPerSample = bits; \
                g_dsChannelFlags = frame.channels[index] - 1; \
            } \
            g_dsBytesPerSampleFlag = (bits / 8) - 1; \
            if (result == 0) { \
                break; \
            } \
        } \
        if (result != 0) { \
            return 0; \
        } \
    } while (0)

#define AUDIO_START_PRIMARY_BUFFER(tick_value) \
    do { \
        maximum = (uint32_t)g_dsBufferByteSize - (tick_value) * (uint32_t)g_dsBlockAlign; \
        if ((int32_t)maximum < g_dsLeadBytes) { \
            g_dsLeadBytes = (int32_t)maximum; \
        } \
        g_dsNextWriteOffset = 0; \
        g_dsPrimaryBuffer->lpVtbl->Play(g_dsPrimaryBuffer, 0, 0, 1); \
    } while (0)

    if (g_dsObject->lpVtbl->SetCooperativeLevel(g_dsObject, g_nativeSurfaceWindow, 4) != 0) {
        if (g_dsObject->lpVtbl->SetCooperativeLevel(g_dsObject, g_nativeSurfaceWindow, 3) != 0) {
            return 0;
        }
        AUDIO_NEGOTIATE_FORMAT(0);
        /* Original reconstructs the 16-byte PCM block before secondary creation. */
        memset(&frame.format, 0, sizeof(frame.format));
        frame.format.tag = 1;
        frame.format.channels = (uint16_t)frame.channels[index];
        frame.format.sample_rate = rate;
        frame.format.bytes_per_second = byte_rate;
        frame.format.block_align = frame.secondary_align;
        frame.format.bits_per_sample = (uint16_t)bits;
        g_dsBufferByteSize = (int32_t)byte_rate;
        memset(&frame.desc, 0, sizeof(frame.desc));
        frame.desc.size = 20;
        frame.desc.flags = 0xe8;
        frame.desc.buffer_bytes = byte_rate;
        frame.desc.format = &frame.format;
        if (g_dsObject->lpVtbl->CreateSoundBuffer(g_dsObject, &frame.desc, &g_dsSecondaryBuffer, NULL) != 0) {
            return 0;
        }
        g_dsSamplesPerTick = (int32_t)frame.secondary_tick;
        frame.buffer_caps.size = 20;
        if (g_dsSecondaryBuffer->lpVtbl->GetCaps(g_dsSecondaryBuffer, &frame.buffer_caps) != 0) {
            return 0;
        }
        g_dsBufferByteSize = (int32_t)frame.buffer_caps.buffer_bytes;
        latency = ((uint32_t)g_dsLatencyTicks + 27u) * frame.secondary_tick * (uint32_t)g_dsBlockAlign;
        g_dsLeadBytes = (int32_t)latency;
        words = (uint32_t *)&frame.device_caps;
        for (index = 0; index < 24; index++) {
            words[index] = 0;
        }
        frame.device_caps.size = 96;
        if (g_dsObject->lpVtbl->GetCaps(g_dsObject, &frame.device_caps) == 0 && (frame.device_caps.flags & 0x20u) == 0) {
            latency = ((uint32_t)g_dsLatencyTicks + 2u) * frame.secondary_tick * (uint32_t)g_dsBlockAlign;
            g_dsLeadBytes = (int32_t)latency;
        }
        AUDIO_START_PRIMARY_BUFFER(frame.secondary_tick);
        g_dsSecondaryBuffer->lpVtbl->Play(g_dsSecondaryBuffer, 0, 0, 1);
    } else {
        g_dsUsePrimaryOnly = 1;
        AUDIO_NEGOTIATE_FORMAT(1);
        frame.buffer_caps.size = 20;
        if (g_dsPrimaryBuffer->lpVtbl->GetCaps(g_dsPrimaryBuffer, &frame.buffer_caps) != 0) {
            return 0;
        }
        g_dsSamplesPerTick = (int32_t)tick;
        g_dsBufferByteSize = (int32_t)frame.buffer_caps.buffer_bytes;
        latency = (uint32_t)g_dsLatencyTicks * tick * (uint32_t)g_dsBlockAlign;
        g_dsLeadBytes = (int32_t)latency;
        AUDIO_START_PRIMARY_BUFFER(tick);
    }
#undef AUDIO_START_PRIMARY_BUFFER
#undef AUDIO_NEGOTIATE_FORMAT
    g_dsIsPlaying = 1;
    g_dsInitialized = 1;
    return 1;
}

/* Original pool views used by 4579b0/465fd0/465f20. */
typedef char Audio_PoolActive0[(offsetof(SoundVoicePool, active_head) == 0) ? 1 : -1];
typedef char Audio_PoolVoices4[(offsetof(SoundVoicePool, voices) == 4) ? 1 : -1];
typedef char Audio_PoolFreeStack2404[(offsetof(SoundVoicePool, free_stack) == 0x2404) ? 1 : -1];
typedef char Audio_PoolFreeCount2804[(offsetof(SoundVoicePool, free_count) == 0x2804) ? 1 : -1];
typedef char Audio_PoolVolume2808[(offsetof(SoundVoicePool, master_volume) == 0x2808) ? 1 : -1];
typedef char Audio_GenerationTable512[(sizeof(g_voiceGenerationIds) == 512) ? 1 : -1];

/* These are the three fields read by the original scalar sign converter. */
typedef char Audio_SampleSignFields[
    (offsetof(SoundSample, data) == 0 && sizeof(((SoundSample *)0)->data) == 4 &&
     offsetof(SoundSample, length) == 4 && sizeof(((SoundSample *)0)->length) == 4 &&
     offsetof(SoundSample, bits_per_sample) == 80 &&
     sizeof(((SoundSample *)0)->bits_per_sample) == 4 && sizeof(uint16_t) == 2) ? 1 : -1];


/* Every fixed displacement consumed by the native pool initializer. */
typedef char Audio_PoolNativeFields[
    (sizeof(SoundVoice) == 36 && sizeof(SoundVoicePool) == 10252 &&
     offsetof(SoundVoicePool, active_head) == 0 &&
     offsetof(SoundVoicePool, voices) == 4 &&
     offsetof(SoundVoicePool, free_stack) == 9220 &&
     sizeof(((SoundVoicePool *)0)->free_stack) == 1024 &&
     offsetof(SoundVoicePool, free_count) == 10244 &&
     offsetof(SoundVoicePool, master_volume) == 10248 &&
     offsetof(SoundVoice, position_int) == 4 &&
     offsetof(SoundVoice, position_frac) == 8 &&
     offsetof(SoundVoice, volume) == 12 && offsetof(SoundVoice, frequency) == 16 &&
     offsetof(SoundVoice, loop_remaining) == 20 &&
     offsetof(SoundVoice, priority_bias) == 24 &&
     offsetof(SoundVoice, retention_mode) == 28) ? 1 : -1];

/* Original MCI command texts, writable just as the retired literal contributions. */
char g_cdStatusMediaPresent[29] = "status cdaudio media present"; /* VA004BA8BC */
char g_cdStatusLength[22] = "status cdaudio length"; /* VA004BA8A4 */
char g_cdStatusPosition[24] = "status cdaudio position"; /* VA004BA88C */
char g_cdStatusCurrentTrack[29] = "status cdaudio current track"; /* VA004BA86C */
char g_cdStatusTrackCount[32] = "status cdaudio number of tracks"; /* VA004BA914 */

/* Keep the complete converter after DirectSound teardown to preserve sibling
 * compiler context. The original source-file/function order remains unknown.
 */
#define AUDIO_PCM_READ(address) \
    (*(const volatile int16_t *)(uintptr_t)(address))

#define AUDIO_PCM_INPUTS_0 \


#define AUDIO_PCM_ADVANCE_0 \


#define AUDIO_PCM_LEFT_0 \
    value = 0;

#define AUDIO_PCM_RIGHT_0 \
    value = 0;

#define AUDIO_PCM_INPUTS_1 \
    uint32_t second_cursor = second_base;

#define AUDIO_PCM_ADVANCE_1 \
    second_cursor += 2u;

#define AUDIO_PCM_MONO_1 \
    value = AUDIO_PCM_READ(second_cursor);

#define AUDIO_PCM_LEFT_1 \
    value = 0;

#define AUDIO_PCM_RIGHT_1 \
    value = AUDIO_PCM_READ(second_cursor);

#define AUDIO_PCM_INPUTS_2 \
    uint32_t first_cursor = first_base;

#define AUDIO_PCM_ADVANCE_2 \
    first_cursor += 2u;

#define AUDIO_PCM_MONO_2 \
    value = AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_LEFT_2 \
    value = AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_RIGHT_2 \
    value = 0;

#define AUDIO_PCM_INPUTS_3 \
    uint32_t first_cursor = first_base; uint32_t second_cursor = second_base;

#define AUDIO_PCM_ADVANCE_3 \
    first_cursor += 2u; second_cursor += 2u;

#define AUDIO_PCM_MONO_3 \
    value = AUDIO_PCM_READ(second_cursor); \
    value += AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_LEFT_3 \
    value = AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_RIGHT_3 \
    value = AUDIO_PCM_READ(second_cursor);

#define AUDIO_PCM_INPUTS_4 \
    uint32_t common_cursor = common_base;

#define AUDIO_PCM_ADVANCE_4 \
    common_cursor += 2u;

#define AUDIO_PCM_MONO_4 \
    value = AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_LEFT_4 \
    value = AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_RIGHT_4 \
    value = AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_INPUTS_5 \
    uint32_t common_cursor = common_base; uint32_t second_cursor = second_base;

#define AUDIO_PCM_ADVANCE_5 \
    common_cursor += 2u; second_cursor += 2u;

#define AUDIO_PCM_MONO_5 \
    value = AUDIO_PCM_READ(second_cursor); \
    value += AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_LEFT_5 \
    value = AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_RIGHT_5 \
    value = AUDIO_PCM_READ(second_cursor); \
    value += AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_INPUTS_6 \
    uint32_t common_cursor = common_base; uint32_t first_cursor = first_base;

#define AUDIO_PCM_ADVANCE_6 \
    common_cursor += 2u; first_cursor += 2u;

#define AUDIO_PCM_MONO_6 \
    value = AUDIO_PCM_READ(common_cursor); \
    value += AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_LEFT_6 \
    value = AUDIO_PCM_READ(common_cursor); \
    value += AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_RIGHT_6 \
    value = AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_INPUTS_7 \
    uint32_t common_cursor = common_base; uint32_t first_cursor = first_base; uint32_t second_cursor = second_base;

#define AUDIO_PCM_ADVANCE_7 \
    common_cursor += 2u; first_cursor += 2u; second_cursor += 2u;

#define AUDIO_PCM_MONO_7 \
    value = AUDIO_PCM_READ(second_cursor); \
    value += AUDIO_PCM_READ(common_cursor); \
    value += AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_LEFT_7 \
    value = AUDIO_PCM_READ(common_cursor); \
    value += AUDIO_PCM_READ(first_cursor);

#define AUDIO_PCM_RIGHT_7 \
    value = AUDIO_PCM_READ(second_cursor); \
    value += AUDIO_PCM_READ(common_cursor);

#define AUDIO_PCM_RIGHT_SIGNED8_5 \
    value = AUDIO_PCM_READ(common_cursor); \
    value += AUDIO_PCM_READ(second_cursor);

#define AUDIO_PCM_WRITE_16(sign) \
    *(volatile uint16_t *)(uintptr_t)output = (uint16_t)((uint16_t)value ^ ((sign) ? 0u : 0x8000u)); \
    output += 2u;

#define AUDIO_PCM_WRITE_8(sign) \
    *(volatile uint8_t *)(uintptr_t)output = (uint8_t)((value >> 8) ^ ((sign) ? 0u : 0x80u)); \
    output += 1u;

#define AUDIO_PCM_STEREO_CASE(mask, bits, sign, sample_type, right_read) \
    case mask: { \
        AUDIO_PCM_INPUTS_##mask \
        uint32_t output = (uint32_t)(uintptr_t)dst; \
        uint32_t remaining = sample_count; \
        sample_type value; \
        if ((int32_t)remaining > 0) do { \
            AUDIO_PCM_LEFT_##mask \
            AUDIO_PCM_WRITE_##bits(sign) \
            right_read \
            AUDIO_PCM_WRITE_##bits(sign) \
            AUDIO_PCM_ADVANCE_##mask \
            --remaining; \
        } while (remaining != 0u); \
        break; \
    }

#define AUDIO_PCM_MONO_CASE(mask, bits, sign, sample_type) \
    case mask: { \
        AUDIO_PCM_INPUTS_##mask \
        uint32_t output = (uint32_t)(uintptr_t)dst; \
        uint32_t remaining = sample_count; \
        sample_type value; \
        if ((int32_t)remaining > 0) do { \
            AUDIO_PCM_MONO_##mask \
            AUDIO_PCM_WRITE_##bits(sign) \
            AUDIO_PCM_ADVANCE_##mask \
            --remaining; \
        } while (remaining != 0u); \
        break; \
    }

#define AUDIO_PCM_MONO_SILENCE(bits, sign) \
    case 0: { \
        volatile uint32_t *output_words = (volatile uint32_t *)dst; \
        uint32_t groups, tail; \
        const uint32_t fill = (sign) ? 0u : ((bits) == 16 ? 0x80008000u : 0x80808080u); \
        if ((int32_t)sample_count > 0) { \
            groups = sample_count >> ((bits) == 16 ? 1 : 2); \
            while (groups != 0u) { *output_words++ = fill; --groups; } \
            tail = sample_count & ((bits) == 16 ? 1u : 3u); \
            if ((bits) == 16) { \
                if (tail != 0u) *(volatile uint16_t *)output_words = (uint16_t)fill; \
            } else { \
                volatile uint8_t *output_bytes = (volatile uint8_t *)output_words; \
                while (tail != 0u) { *output_bytes++ = (uint8_t)fill; --tail; } \
            } \
        } \
        break; \
    }

#define AUDIO_PCM_STEREO_SWITCH(bits, sign, sample_type, right5) \
    switch (active) { \
        AUDIO_PCM_STEREO_CASE(0, bits, sign, sample_type, AUDIO_PCM_RIGHT_0) \
        AUDIO_PCM_STEREO_CASE(1, bits, sign, sample_type, AUDIO_PCM_RIGHT_1) \
        AUDIO_PCM_STEREO_CASE(2, bits, sign, sample_type, AUDIO_PCM_RIGHT_2) \
        AUDIO_PCM_STEREO_CASE(3, bits, sign, sample_type, AUDIO_PCM_RIGHT_3) \
        AUDIO_PCM_STEREO_CASE(4, bits, sign, sample_type, AUDIO_PCM_RIGHT_4) \
        AUDIO_PCM_STEREO_CASE(5, bits, sign, sample_type, right5) \
        AUDIO_PCM_STEREO_CASE(6, bits, sign, sample_type, AUDIO_PCM_RIGHT_6) \
        AUDIO_PCM_STEREO_CASE(7, bits, sign, sample_type, AUDIO_PCM_RIGHT_7) \
    default: return 0; \
    }

#define AUDIO_PCM_MONO_SWITCH(bits, sign, sample_type) \
    switch (active) { \
        AUDIO_PCM_MONO_SILENCE(bits, sign) \
        AUDIO_PCM_MONO_CASE(1, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(2, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(3, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(4, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(5, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(6, bits, sign, sample_type) \
        AUDIO_PCM_MONO_CASE(7, bits, sign, sample_type) \
    default: return 0; \
    }

#define AUDIO_PCM_BITS \
    (*(volatile int32_t *)&g_mixerBitsPerSample)

#define AUDIO_PCM_CHANNELS \
    (*(volatile uint8_t *)&g_mixerFormatFlags)

#define AUDIO_PCM_SIGNED \
    (*(volatile int32_t *)&g_mixerOutputBufferBytes)




/* @original Audio_ConvertScratchToOutput (IGN_WIN.EXE @ 0x00466150, original source unknown)
 * @fidelity ADAPTED
 * @deviation DEV-011
 * Live format reads, repeated passes and all eight native selector routes.
 * Whole-function bytes, private state and packed-silence DF tails remain different;
 * see windows_audio_live_output_c_recovery.md.
 */
int32_t Audio_ConvertScratchToOutput(void *dst, uint32_t sample_count, uint32_t src_offset)
{
    uint32_t offset = src_offset << 1;
    uint32_t common_base = (uint32_t)(uintptr_t)(*(int16_t * volatile *)&g_mixerMonoOrLeftBuffer) + offset;
    uint32_t first_base = (uint32_t)(uintptr_t)(*(int16_t * volatile *)&g_mixerRightBuffer) + offset;
    uint32_t second_base = (uint32_t)(uintptr_t)(*(int16_t * volatile *)&g_mixerSurroundBuffer) + offset;
    uint32_t active = (uint32_t)(*(volatile int32_t *)&g_mixerLeftClearFlag);
    active <<= 1;
    active |= (uint32_t)(*(volatile int32_t *)&g_mixerRightClearFlag);
    active <<= 1;
    active |= (uint32_t)(*(volatile int32_t *)&g_mixerSurroundClearFlag);
    active ^= 7u;

    if (AUDIO_PCM_BITS == 16 && AUDIO_PCM_CHANNELS == 1 && AUDIO_PCM_SIGNED == 0) {
        AUDIO_PCM_STEREO_SWITCH(16, 0, uint16_t, AUDIO_PCM_RIGHT_5)
    }
    if (AUDIO_PCM_BITS != 16) goto signed_mono_words;
    if (AUDIO_PCM_CHANNELS == 1 && AUDIO_PCM_SIGNED == 1) {
        AUDIO_PCM_STEREO_SWITCH(16, 1, uint16_t, AUDIO_PCM_RIGHT_5)
    }
    if (AUDIO_PCM_BITS != 16) goto stereo_bytes;
    if (AUDIO_PCM_CHANNELS == 0 && AUDIO_PCM_SIGNED == 0) {
        AUDIO_PCM_MONO_SWITCH(16, 0, uint16_t)
    }
 signed_mono_words:
    if (AUDIO_PCM_BITS == 16 && AUDIO_PCM_CHANNELS == 0 && AUDIO_PCM_SIGNED == 1) {
        AUDIO_PCM_MONO_SWITCH(16, 1, uint16_t)
        return 1;
    }
 stereo_bytes:
    if (AUDIO_PCM_BITS != 8) goto mono_bytes;
    if (AUDIO_PCM_CHANNELS == 1 && AUDIO_PCM_SIGNED == 0) {
        AUDIO_PCM_STEREO_SWITCH(8, 0, int32_t, AUDIO_PCM_RIGHT_5)
        return 1;
    }
    if (AUDIO_PCM_BITS != 8) goto signed_mono_bytes;
    if (AUDIO_PCM_CHANNELS == 1 && AUDIO_PCM_SIGNED == 1) {
        AUDIO_PCM_STEREO_SWITCH(8, 1, int32_t, AUDIO_PCM_RIGHT_SIGNED8_5)
        return 1;
    }
 mono_bytes:
    if (AUDIO_PCM_BITS != 8) return 1;
    if (AUDIO_PCM_CHANNELS == 0 && AUDIO_PCM_SIGNED == 0) {
        AUDIO_PCM_MONO_SWITCH(8, 0, int32_t)
        return 1;
    }
 signed_mono_bytes:
    if (AUDIO_PCM_BITS != 8) return 1;
    if (AUDIO_PCM_CHANNELS == 0 && AUDIO_PCM_SIGNED == 1) {
        AUDIO_PCM_MONO_SWITCH(8, 1, int32_t)
    }
    return 1;
}
