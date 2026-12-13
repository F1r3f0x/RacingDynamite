/* Included by audio.c for each DirectSound buffer slot. The register holding
 * the requested byte count stays live from the multiplication to Lock.
 * See docs/ghidra/windows_audio_directsound_and_lifecycle.md. */
static __inline SoundLockInfo *AUDIO_LOCK_FUNCTION(void)
{
    Audio_QueryLockCursors(&AUDIO_LOCK_BUFFER);
    __asm {
        mov eax, g_dsPlayCursor
        mov ecx, g_dsBufferByteSize
        add eax, g_dsLeadBytes
        mov g_dsWriteCursor, eax
        cmp eax, ecx
        jl write_ready
        sub g_dsWriteCursor, ecx
    write_ready:
        mov ecx, g_dsSamplesPerTick
        mov eax, g_dsWriteCursor
        imul ecx, g_dsBlockAlign
        add eax, ecx
        mov g_dsTargetCursor, eax
        cmp g_dsBufferByteSize, eax
        jg no_wrap
        /* Wrapped interval: reject a cursor on either occupied side. */
        mov eax, g_dsBufferByteSize
        sub g_dsTargetCursor, eax
        mov edx, g_dsTargetCursor
        cmp g_dsNextWriteOffset, edx
        jl wrapped_busy
        mov eax, g_dsNextWriteOffset
        cmp g_dsWriteCursor, eax
        jg lock_ready
    }
wrapped_busy:
    return NULL;
no_wrap:
    __asm {
        mov eax, g_dsTargetCursor
        cmp g_dsNextWriteOffset, eax
        jge lock_ready
        mov eax, g_dsNextWriteOffset
        cmp g_dsWriteCursor, eax
        jg lock_ready
    }
    return NULL;
lock_ready:
    __asm {
        push 0
        mov eax, g_dsNextWriteOffset
        push offset g_dsLockBytes2
        push offset g_dsLockPtr2
        push offset g_dsLockBytes1
        push offset g_dsLockPtr1
        push ecx
        push eax
        mov ecx, AUDIO_LOCK_BUFFER
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+AUDIO_DS_LOCK_METHOD]
        mov g_dsLastError, eax
        cmp eax, AUDIO_DS_BUFFER_LOST
        jne lock_check
    }
    AUDIO_LOCK_BUFFER->lpVtbl->Restore(AUDIO_LOCK_BUFFER);
    AUDIO_LOCK_BUFFER->lpVtbl->Play(AUDIO_LOCK_BUFFER, 0U, 0U, 1U);
    return NULL;
lock_check:
    if (*(volatile int32_t *)&g_dsLastError != 0) {
        return NULL;
    }
    g_dsLockInfo.ptr1 = g_dsLockPtr1;
    g_dsLockInfo.ptr2 = g_dsLockPtr2;
    g_dsLockInfo.samples1 = g_dsLockBytes1 / (uint32_t)g_dsBlockAlign;
    g_dsLockInfo.samples2 = g_dsLockBytes2 / (uint32_t)g_dsBlockAlign;
    return &g_dsLockInfo;
}
