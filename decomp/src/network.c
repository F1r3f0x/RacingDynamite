/* Select the pinned SDK's distinct Win32 handle types for this complete owner.
 * This is a qualified reconstruction condition, not an original-build claim. */
#define STRICT
/* Windows multiplayer session lifecycle; original source filename unknown. */
#include "network.h"
#include "menu.h"
#include <windows.h>
#include <dplay.h>

extern HINSTANCE volatile g_nativeWindowInstance;
extern const GUID * volatile g_nativeApplicationGuidPtr;

NetworkSession *g_networkSession = 0; /* VA 0x004BAB04 */
volatile uint32_t g_networkState4bab00 = 0;     /* VA 0x004BAB00 */
extern volatile NetworkLocalState g_networkLocalState; /* VA 0x0050F810 */

extern volatile int32_t g_networkPlayerCount;              /* VA 0x0050F7A8 */
extern volatile uint32_t g_networkPlayerIds[23];         /* VA 0x0050F7B0 */
extern volatile int32_t g_networkPlayerLimitReached;       /* VA 0x0050F80C */
extern volatile uint32_t g_networkEnumPlayerIds[23];     /* VA 0x0050F8D8 */
extern volatile int32_t g_networkEnumActive[23];         /* VA 0x0050F988 */
extern NetworkPlayerRecord g_networkEnumRecords[23];           /* VA 0x0050F9F0 */
extern NetworkPlayerRecord g_networkPlayerRecords[23];         /* VA 0x005102F0 */
extern volatile int32_t g_networkEnumCount;                /* VA 0x00510BEC */

volatile uint32_t g_networkState4baaf8 = 0;      /* VA 0x004BAAF8 */
volatile uint32_t g_networkState4baafc = 0;      /* VA 0x004BAAFC */
volatile int32_t g_networkDialogBusy = 0;             /* VA 0x004BAB08 */
extern HINSTANCE volatile g_networkDialogInstance;        /* VA 0x0050F9E8 */
extern NetworkSessionDesc g_networkSessionDescription;        /* VA 0x0050F938 */

static const GUID g_networkDirectPlay2aInterface = {
    0x9d460580, 0xa822, 0x11cf,
    {0x96, 0x0c, 0x00, 0x80, 0xc7, 0x53, 0x4e, 0x82}
}; /* VA 0x0047B590 */

/* Nonbacking descriptions of the authenticated dialog locals. */
typedef struct NativeNetworkJoinLocals {
    uint32_t player;
    NetworkPlayerNameDesc name;
    char player_name[200];
} NativeNetworkJoinLocals;
typedef struct NativeNetworkHostLocals {
    uint32_t player;
    NetworkPlayerNameDesc name;
    GUID provider;
    char session_name[200];
    char player_name[200];
} NativeNetworkHostLocals;
typedef char Network_JoinLocals220[(sizeof(NativeNetworkJoinLocals)==220 && offsetof(NativeNetworkJoinLocals,name)==4 && offsetof(NativeNetworkJoinLocals,player_name)==20)?1:-1];
typedef char Network_HostLocals436[(sizeof(NativeNetworkHostLocals)==436 && offsetof(NativeNetworkHostLocals,name)==4 && offsetof(NativeNetworkHostLocals,provider)==20 && offsetof(NativeNetworkHostLocals,session_name)==36 && offsetof(NativeNetworkHostLocals,player_name)==236)?1:-1];

/* Nonbacking native polling locals: context is intentionally unwritten. */
typedef struct NativeNetworkPollLocals {
    int32_t remaining;
    NetworkCaps caps;
    uint32_t context;
} NativeNetworkPollLocals;
typedef char Network_PollLocals48[(sizeof(NativeNetworkPollLocals)==48 && offsetof(NativeNetworkPollLocals,caps)==4 && offsetof(NativeNetworkPollLocals,context)==44)?1:-1];

/* Link order follows native RVAs; dialog callbacks/enumeration precede Host for VC4.2.
 * Source order remains a reconstruction choice; forward declarations retain native ABIs. */
int32_t Network_CloseSession(void);
int32_t Network_DialogCloseSession(void);
void Network_DialogEnableControl(HWND dialog, int32_t control_id, BOOL enabled);
BOOL CALLBACK Network_DialogProviderCallback(LPGUID provider, LPSTR name,
    DWORD major, DWORD minor, LPVOID context);
int32_t Network_DialogInitialize(HWND dialog);
int32_t Network_DialogCreateSession(GUID *provider, NetworkSession * volatile *out_session);
int32_t __stdcall Network_DialogSessionCallback(const NetworkSessionDesc *description,
    uint32_t *timeout, uint32_t flags, void *context);
int32_t Network_DialogJoin(HWND dialog);
int32_t Network_DialogHost(HWND dialog);
int32_t Network_DialogEnumerateSessions(HWND dialog);
void Network_DialogFreeListItems(HWND dialog);
BOOL CALLBACK Network_DialogProcedure(HWND dialog, UINT message, WPARAM word, LPARAM parameter);
int32_t sub_00459D40(void);
int32_t __stdcall Network_EnumPlayersCallback(
    uint32_t player_id,
    uint32_t player_type,
    const NetworkPlayerNameDesc *name_desc,
    uint32_t flags,
    void *context);
int32_t Network_PollPlayers(void);
int32_t Network_GetConstantTwo(void);

/* @original sub_00459D40 (IGN_WIN.EXE @ 0x00459D40, original source unknown)
 * @fidelity EXACT
 */
/* Preserve scalar/REP/record store ordering after complete-unit C trials;
 * see windows_network_dialog_control_matching.md. */
__declspec(naked)
int32_t sub_00459D40(void)
{
    enum {
        SETUP_COUNT = sizeof(g_networkPlayerIds) / sizeof(g_networkPlayerIds[0]),
        SETUP_ACTIVE = offsetof(NetworkLocalState, player_active),
        SETUP_RECORD_SIZE = sizeof(NetworkPlayerRecord),
        SETUP_RECORD_END = SETUP_COUNT * sizeof(NetworkPlayerRecord),
        SETUP_RECORD_NAME = offsetof(NetworkPlayerRecord, name),
        SETUP_CAPS = offsetof(NetworkPlayerRecord, caps_flags),
        SETUP_BUFFER = offsetof(NetworkPlayerRecord, max_buffer_size),
        SETUP_BAUD = offsetof(NetworkPlayerRecord, hundred_baud),
        SETUP_LATENCY = offsetof(NetworkPlayerRecord, latency),
        SETUP_TIMEOUT = offsetof(NetworkPlayerRecord, timeout)
    };
    __asm {
        push edi
        xor edx, edx
        mov g_multiplayerMode, edx
        mov g_networkState4baaf8, edx
        mov edi, offset g_networkLocalState+SETUP_ACTIVE
        mov g_networkState4baafc, edx
        xor eax, eax
        mov ecx, SETUP_COUNT
        mov g_networkPlayerCount, edx
        mov g_networkEnumCount, edx
        mov g_networkState4bab00, 1
        rep stosd
        mov edi, offset g_networkPlayerIds
        mov ecx, SETUP_COUNT
        rep stosd
        mov edi, offset g_networkEnumActive
        mov ecx, SETUP_COUNT
        rep stosd
        mov edi, offset g_networkEnumPlayerIds
        mov ecx, SETUP_COUNT
        rep stosd
setup_records:
        mov byte ptr g_networkEnumRecords[edx+SETUP_RECORD_NAME], al
        mov byte ptr g_networkPlayerRecords[edx+SETUP_RECORD_NAME], al
        mov dword ptr g_networkEnumRecords[edx+SETUP_CAPS], eax
        mov dword ptr g_networkPlayerRecords[edx+SETUP_CAPS], eax
        mov dword ptr g_networkEnumRecords[edx+SETUP_BUFFER], eax
        mov dword ptr g_networkPlayerRecords[edx+SETUP_BUFFER], eax
        mov dword ptr g_networkEnumRecords[edx+SETUP_BAUD], eax
        mov dword ptr g_networkPlayerRecords[edx+SETUP_BAUD], eax
        mov dword ptr g_networkEnumRecords[edx+SETUP_LATENCY], eax
        mov dword ptr g_networkPlayerRecords[edx+SETUP_LATENCY], eax
        mov dword ptr g_networkEnumRecords[edx+SETUP_TIMEOUT], eax
        mov dword ptr g_networkPlayerRecords[edx+SETUP_TIMEOUT], eax
        add edx, SETUP_RECORD_SIZE
        cmp edx, SETUP_RECORD_END
        jl setup_records
        mov eax, g_nativeWindowInstance
        push eax
        push offset Network_DialogProcedure
        push 0
        push 66h
        push eax
        call dword ptr [DialogBoxParamA]
        mov eax, 1
        pop edi
        ret
    }
}

/* @original Network_CloseSession (IGN_WIN.EXE @ 0x00459E10, original source unknown)
 * @fidelity EXACT
 */
/* The ordinary cell and strict SDK model retain native live callback reloads.
 * Full-owner proof: windows_network_shutdown_c_recovery.md. */
int32_t Network_CloseSession(void)
{
    if (g_networkSession != 0 && (g_multiplayerMode == 3 || g_multiplayerMode == 4)) {
        g_networkSession->vtable->destroy_player(g_networkSession, g_networkLocalState.local_player);
        g_networkSession->vtable->close(g_networkSession);
        g_networkSession->vtable->release(g_networkSession);
        g_networkSession = 0;
    }
    g_multiplayerMode = 0;
    g_networkState4bab00 = 0;
    return 1;
}

/* @original Network_PollPlayers (IGN_WIN.EXE @ 0x00459E80, original source unknown)
 * @fidelity EXACT
 */
/* Preserve native alias/load/fault order; full-unit C/processor trials are in
 * windows_network_poll_matching.md. */
__declspec(naked)
int32_t Network_PollPlayers(void)
{
    enum {
        POLL_LOCAL_BYTES = sizeof(NativeNetworkPollLocals),
        POLL_SAVE_BYTES = 4 * sizeof(uint32_t),
        POLL_PENDING = POLL_SAVE_BYTES + offsetof(NativeNetworkPollLocals, remaining),
        POLL_CAPS = POLL_SAVE_BYTES + offsetof(NativeNetworkPollLocals, caps),
        POLL_CONTEXT = POLL_SAVE_BYTES + offsetof(NativeNetworkPollLocals, context),
        POLL_CAPS_WORDS = sizeof(NetworkCaps) / sizeof(uint32_t),
        POLL_CAPS_FLAGS = POLL_CAPS + offsetof(NetworkCaps, flags),
        POLL_CAPS_BUFFER = POLL_CAPS + offsetof(NetworkCaps, max_buffer_size),
        POLL_CAPS_BAUD = POLL_CAPS + offsetof(NetworkCaps, hundred_baud),
        POLL_CAPS_LATENCY = POLL_CAPS + offsetof(NetworkCaps, latency),
        POLL_CAPS_TIMEOUT = POLL_CAPS + offsetof(NetworkCaps, timeout),
        POLL_SLOT_COUNT = sizeof(g_networkPlayerIds) / sizeof(g_networkPlayerIds[0]),
        POLL_RECORD_SIZE = sizeof(NetworkPlayerRecord),
        POLL_RECORD_WORDS = sizeof(NetworkPlayerRecord) / sizeof(uint32_t),
        POLL_RECORD_BYTES = sizeof(g_networkEnumRecords),
        POLL_RECORD_CAPS = offsetof(NetworkPlayerRecord, caps_flags),
        POLL_RECORD_BUFFER_TAIL = sizeof(NetworkPlayerRecord) - offsetof(NetworkPlayerRecord, max_buffer_size),
        POLL_RECORD_CAPS_TAIL = sizeof(NetworkPlayerRecord) - offsetof(NetworkPlayerRecord, caps_flags),
        POLL_RECORD_BAUD_TAIL = sizeof(NetworkPlayerRecord) - offsetof(NetworkPlayerRecord, hundred_baud),
        POLL_RECORD_LATENCY_TAIL = sizeof(NetworkPlayerRecord) - offsetof(NetworkPlayerRecord, latency),
        POLL_RECORD_TIMEOUT_TAIL = sizeof(NetworkPlayerRecord) - offsetof(NetworkPlayerRecord, timeout),
        POLL_CAPS_LAST_DELTA = sizeof(NetworkPlayerRecord) - (offsetof(NetworkPlayerRecord, timeout) - offsetof(NetworkPlayerRecord, caps_flags)),
        POLL_LOCAL_CAPS = offsetof(NetworkLocalState, local_caps),
        POLL_LOCAL_ACTIVE = offsetof(NetworkLocalState, player_active),
        POLL_ENUM_METHOD = offsetof(NetworkSessionVtable, enum_players),
        POLL_CAPS_METHOD = offsetof(NetworkSessionVtable, get_caps),
        POLL_PLAYER_CAPS_METHOD = offsetof(NetworkSessionVtable, get_player_caps)
    };
    __asm {
        sub esp, POLL_LOCAL_BYTES
        mov edx, offset g_networkEnumRecords
        push ebx
        push esi
        push edi
        xor ebx, ebx
        push ebp
        mov edi, offset g_networkEnumActive
        xor eax, eax
        mov ecx, POLL_SLOT_COUNT
        mov g_networkEnumCount, ebx
        rep stosd
        mov edi, offset g_networkEnumPlayerIds
        mov ecx, POLL_SLOT_COUNT
        rep stosd
poll_clear_records:
        mov [edx], bl
        add edx, POLL_RECORD_SIZE
        cmp edx, offset g_networkEnumRecords+POLL_RECORD_BYTES
        mov [edx-POLL_RECORD_CAPS_TAIL], ebx
        mov [edx-POLL_RECORD_BUFFER_TAIL], ebx
        mov [edx-POLL_RECORD_BAUD_TAIL], ebx
        mov [edx-POLL_RECORD_LATENCY_TAIL], ebx
        mov [edx-POLL_RECORD_TIMEOUT_TAIL], ebx
        jb poll_clear_records
        lea eax, [esp+POLL_CONTEXT]
        push 10h
        push eax
        mov ecx, g_networkSession
        mov g_networkPlayerLimitReached, 0
        push offset Network_EnumPlayersCallback
        mov eax, [ecx]
        push 0
        push ecx
        call dword ptr [eax+POLL_ENUM_METHOD]
        test eax, eax
        je poll_get_caps
        mov eax, 0bb8h
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_BYTES
        ret
poll_get_caps:
        lea edi, [esp+POLL_CAPS]
        xor eax, eax
        mov ecx, POLL_CAPS_WORDS
        push eax
        rep stosd
        lea eax, [esp+POLL_CAPS+4]
        mov ecx, g_networkSession
        mov dword ptr [esp+POLL_CAPS+4], TYPE NetworkCaps
        push eax
        push ecx
        mov eax, [ecx]
        call dword ptr [eax+POLL_CAPS_METHOD]
        test eax, eax
        je poll_publish_caps
        mov eax, 0bc2h
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_BYTES
        ret
poll_publish_caps:
        test byte ptr [esp+POLL_CAPS_FLAGS], 2
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS], 1
        jne poll_local_caps_ready
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS], 0
poll_local_caps_ready:
        mov eax, [esp+POLL_CAPS_BUFFER]
        mov ecx, [esp+POLL_CAPS_BAUD]
        mov edx, [esp+POLL_CAPS_LATENCY]
        xor ebx, ebx
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS+4], eax
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS+8], ecx
        mov eax, [esp+POLL_CAPS_TIMEOUT]
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS+12], edx
        mov dword ptr g_networkLocalState[POLL_LOCAL_CAPS+16], eax
        cmp g_networkPlayerCount, ebx
        jle poll_full_check
        xor edx, edx
        mov eax, g_networkPlayerCount
poll_prune:
        cmp dword ptr g_networkLocalState[edx+POLL_LOCAL_ACTIVE], 1
        jne poll_prune_next
        xor ecx, ecx
        cmp g_networkEnumCount, ebx
        jle poll_prune_decide
        mov edi, offset g_networkEnumPlayerIds
        mov esi, dword ptr g_networkPlayerIds[edx]
poll_prune_search:
        cmp [edi], esi
        je poll_prune_decide
        add edi, 4
        inc ecx
        cmp ecx, g_networkEnumCount
        jl poll_prune_search
poll_prune_decide:
        cmp ecx, g_networkEnumCount
        jne poll_prune_next
        mov dword ptr g_networkLocalState[edx+POLL_LOCAL_ACTIVE], ebx
poll_prune_next:
        add edx, 4
        dec eax
        jne poll_prune
poll_full_check:
        cmp g_networkPlayerCount, POLL_SLOT_COUNT
        jne poll_merge_check
        mov eax, 0cb2h
        pop ebp
        mov g_networkPlayerLimitReached, 1
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_BYTES
        ret
poll_merge_check:
        cmp g_networkEnumCount, 0
        jle poll_player_caps_check
        mov edx, offset g_networkEnumRecords
        mov eax, g_networkPlayerCount
        shl eax, 2
        mov ebp, g_networkPlayerCount
        shl ebp, 2
        lea ecx, [eax+eax*4]
        xor eax, eax
        lea ebx, g_networkPlayerRecords[ecx+ecx*4]
        mov ecx, g_networkEnumCount
        mov [esp+POLL_PENDING], ecx
poll_merge:
        cmp dword ptr g_networkEnumActive[eax], 1
        jne poll_merge_next
        xor edi, edi
        test ebp, ebp
        jle poll_merge_decide
        mov esi, offset g_networkPlayerIds
        mov ecx, dword ptr g_networkEnumPlayerIds[eax]
poll_merge_search:
        cmp [esi], ecx
        je poll_merge_decide
        add esi, 4
        inc edi
        cmp g_networkPlayerCount, edi
        jg poll_merge_search
poll_merge_decide:
        cmp g_networkPlayerCount, edi
        jne poll_merge_next
        mov ecx, dword ptr g_networkEnumPlayerIds[eax]
        mov edi, ebx
        mov esi, edx
        add ebx, POLL_RECORD_SIZE
        mov dword ptr g_networkPlayerIds[ebp], ecx
        add ebp, 4
        mov ecx, POLL_RECORD_WORDS
        mov dword ptr g_networkLocalState[ebp+POLL_LOCAL_ACTIVE-4], 1
        rep movsd
        inc g_networkPlayerCount
poll_merge_next:
        add edx, POLL_RECORD_SIZE
        add eax, 4
        dec dword ptr [esp+POLL_PENDING]
        jne poll_merge
poll_player_caps_check:
        xor ebx, ebx
        cmp g_networkPlayerCount, ebx
        jle poll_success
        mov ebp, offset g_networkPlayerRecords+POLL_RECORD_CAPS
        mov esi, offset g_networkPlayerIds
poll_player_caps:
        lea edi, [esp+POLL_CAPS]
        xor eax, eax
        mov ecx, POLL_CAPS_WORDS
        push eax
        rep stosd
        lea eax, [esp+POLL_CAPS+4]
        mov edx, g_networkSession
        push eax
        mov ecx, [esi]
        mov dword ptr [esp+POLL_CAPS+8], TYPE NetworkCaps
        push ecx
        mov eax, [edx]
        push edx
        call dword ptr [eax+POLL_PLAYER_CAPS_METHOD]
        test eax, eax
        jne poll_player_caps_error
        test byte ptr [esp+POLL_CAPS_FLAGS], 2
        mov dword ptr [ebp], 1
        jne poll_record_caps_ready
        mov dword ptr [ebp], 0
poll_record_caps_ready:
        mov eax, [esp+POLL_CAPS_BUFFER]
        mov ecx, [esp+POLL_CAPS_BAUD]
        mov [ebp+4], eax
        mov edx, [esp+POLL_CAPS_LATENCY]
        mov [ebp+8], ecx
        mov eax, [esp+POLL_CAPS_TIMEOUT]
        mov [ebp+12], edx
        add ebp, POLL_RECORD_SIZE
        add esi, 4
        inc ebx
        mov [ebp-POLL_CAPS_LAST_DELTA], eax
        cmp g_networkPlayerCount, ebx
        jg poll_player_caps
poll_success:
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_BYTES
        ret
poll_player_caps_error:
        mov eax, 0bcch
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, POLL_LOCAL_BYTES
        ret
    }
}

/* @original Network_GetConstantTwo (IGN_WIN.EXE @ 0x0045A130, original source unknown)
 * @fidelity EXACT
 */
int32_t Network_GetConstantTwo(void)
{
    return 2;
}









/* @original Network_DialogProcedure (IGN_WIN.EXE @ 0x0045A3C0, original source unknown)
 * @fidelity EXACT
 */
BOOL CALLBACK Network_DialogProcedure(HWND dialog, UINT message, WPARAM word, LPARAM parameter)
{
    switch (message) {
    case WM_DESTROY:
        if (g_networkDialogBusy == 0) {
            Network_DialogFreeListItems(dialog);
            EndDialog(dialog, 0);
        }
        break;
    case WM_INITDIALOG:
        g_networkDialogInstance = (HINSTANCE)(uintptr_t)parameter;
        Network_DialogInitialize(dialog);
        break;
    case WM_COMMAND:
        if (g_networkDialogBusy != 0) break;
        switch ((uint16_t)word) {
        case 0x3ea:
            if (g_multiplayerMode != 0) Network_DialogCloseSession();
            g_multiplayerMode = 2;
            EndDialog(dialog, 1);
            break;
        case 0x3ef:
            if (g_multiplayerMode == 1) {
                g_multiplayerMode = 4;
                Network_DialogJoin(dialog);
                EndDialog(dialog, 1);
            }
            break;
        case 0x3f0: {
            LRESULT count;
            Network_DialogCloseSession();
            g_multiplayerMode = 1;
            Network_DialogEnableControl(dialog, 0x3ea, 0);
            Network_DialogEnableControl(dialog, 0x3f0, 0);
            Network_DialogEnableControl(dialog, 0x3f1, 0);
            Network_DialogEnableControl(dialog, 0x3ef, 0);
            g_networkDialogBusy = 1;
            Network_DialogEnumerateSessions(dialog);
            g_networkDialogBusy = 0;
            count = SendDlgItemMessageA(dialog, 0x3ec, 0x146u, 0, 0);
            Network_DialogEnableControl(dialog, 0x3ea, 1);
            Network_DialogEnableControl(dialog, 0x3f0, 1);
            Network_DialogEnableControl(dialog, 0x3f1, 1);
            if (count != -1 && count != 0)
                Network_DialogEnableControl(dialog, 0x3ef, 1);
            else
                Network_DialogEnableControl(dialog, 0x3ef, 0);
            SendDlgItemMessageA(dialog, 0x3ec, 0x14eu, 0, 0);
            break;
        }
        case 0x3f1:
            if (g_multiplayerMode != 0) Network_DialogCloseSession();
            g_multiplayerMode = 3;
            Network_DialogHost(dialog);
            EndDialog(dialog, 1);
            break;
        }
    }
    return 0;
}

/* @original Network_DialogCloseSession (IGN_WIN.EXE @ 0x0045A610, original source unknown)
 * @fidelity EXACT
 */
/* The ordinary cell and strict SDK model retain native live callback reloads.
 * Full-owner proof: windows_network_shutdown_c_recovery.md. */
int32_t Network_DialogCloseSession(void)
{
    if (g_networkSession != 0 && (g_multiplayerMode == 3 || g_multiplayerMode == 4 || g_multiplayerMode == 1)) {
        g_networkSession->vtable->destroy_player(g_networkSession, g_networkLocalState.local_player);
        g_networkSession->vtable->close(g_networkSession);
        g_networkSession->vtable->release(g_networkSession);
        g_networkSession = 0;
    }
    g_multiplayerMode = 0;
    return 1;
}

/* @original Network_DialogInitialize (IGN_WIN.EXE @ 0x0045A680, original source unknown)
 * @fidelity EXACT
 */
int32_t Network_DialogInitialize(HWND dialog)
{
    HWND context[2];
    context[0] = dialog;
    DirectPlayEnumerate(Network_DialogProviderCallback, context);
    SendDlgItemMessageA(dialog, 0x3eb, 0x14eu, 0, 0);
    Network_DialogEnableControl(dialog, 0x3ef, 0);
    Network_DialogEnableControl(dialog, 0x3f1, 1);
    Network_DialogEnableControl(dialog, 0x3ea, 1);
    return 0;
}

/* @original Network_DialogEnableControl (IGN_WIN.EXE @ 0x0045A6F0, original source unknown)
 * @fidelity EXACT
 */
void Network_DialogEnableControl(HWND dialog, int32_t control_id, BOOL enabled)
{
    EnableWindow(GetDlgItem(dialog, control_id), enabled);
}

/* @original Network_DialogFreeListItems (IGN_WIN.EXE @ 0x0045A710, original source unknown)
 * @fidelity EXACT
 */
/* Preserve the two loop lifetimes; VC4.2 caches GlobalHandle itself.
 * See windows_network_dialog_lists_matching.md for complete-owner evidence. */
void Network_DialogFreeListItems(HWND dialog)
{
    {
        DWORD index = 0;
        for (;;) {
            LRESULT result;
            LPVOID item;
            result = SendDlgItemMessageA(dialog, 0x3ea, 0x150, index, 0);
            if (result == -1 || result == 0) break;
            item = (LPVOID)result;
            ++index;
            GlobalUnlock(GlobalHandle(item));
            GlobalFree(GlobalHandle(item));
        }
    }
    {
        LPVOID item;
        DWORD index = 0;
        for (;;) {
            item = (LPVOID)SendDlgItemMessageA(dialog, 0x3eb, 0x150, index, 0);
            if (item == (LPVOID)-1 || item == 0) break;
            GlobalUnlock(GlobalHandle(item));
            GlobalFree(GlobalHandle(item));
            ++index;
        }
    }
}

/* @original Network_DialogProviderCallback (IGN_WIN.EXE @ 0x0045A7A0, original source unknown)
 * @fidelity EXACT
 */
/* Keep the original zero-fill, interleaved GUID copy and leaked-handle paths.
 * See windows_network_callback_c_recovery.md for complete-owner C evidence. */
BOOL CALLBACK Network_DialogProviderCallback(LPGUID provider, LPSTR name,
    DWORD major, DWORD minor, LPVOID context)
{
    HWND dialog;
    LRESULT index;
    HGLOBAL allocation;
    uint32_t *item;
    uint32_t i;
    (void)major;
    (void)minor;
    dialog = *(HWND *)context;
    if (provider->Data1 == 0x685bc400u) {
        index = SendDlgItemMessageA(dialog, 0x3eb, 0x143u, 0, (LPARAM)name);
        if (index != -1) {
            allocation = GlobalAlloc(0x42u, 0x20u);
            item = (uint32_t *)GlobalLock(allocation);
            if (item != 0) {
                for (i = 0; i < 8; i++) item[i] = 0;
                memcpy(item, provider, sizeof(*provider));
                SendDlgItemMessageA(dialog, 0x3eb, 0x151u, (WPARAM)index, (LPARAM)item);
            }
        }
    }
    return 1;
}

/* @original Network_DialogCreateSession (IGN_WIN.EXE @ 0x0045A830, original source unknown)
 * @fidelity EXACT
 */
int32_t Network_DialogCreateSession(GUID *provider, NetworkSession * volatile *out_session)
{
    LPDIRECTPLAY base = NULL;
    void *session = NULL;
    HRESULT status;
    status = DirectPlayCreate(provider, &base, NULL);
    if (status >= 0) {
        status = base->lpVtbl->QueryInterface(base, &g_networkDirectPlay2aInterface, &session);
        if (status >= 0) *out_session = (NetworkSession *)session;
    }
    if (base != NULL) base->lpVtbl->Release(base);
    return status;
}

/* @original Network_DialogJoin (IGN_WIN.EXE @ 0x0045A8A0, original source unknown)
 * @fidelity EXACT
 */
/* Retain the full descriptor clear followed by the explicit long-name zero.
 * See windows_network_callback_c_recovery.md for complete-owner C evidence. */
int32_t Network_DialogJoin(HWND dialog)
{
    LRESULT index;
    const unsigned char *item;
    char player_name[200];
    NetworkPlayerNameDesc name;
    uint32_t player;
    index = SendDlgItemMessageA(dialog, 0x3ec, 0x147u, 0, 0);
    if (index != -1) {
        item = (const unsigned char *)(uintptr_t)SendDlgItemMessageA(dialog, 0x3ec, 0x150u, (WPARAM)index, 0);
        memset(&g_networkSessionDescription, 0, sizeof(g_networkSessionDescription));
        g_networkSessionDescription.size = 80;
        memcpy(g_networkSessionDescription.instance_guid, item, sizeof(GUID));
        if (g_networkSession->vtable->open(g_networkSession, &g_networkSessionDescription, 1u) >= 0) {
            GetDlgItemTextA(dialog, 0x3ed, player_name, 200);
            strcpy((char *)&g_networkLocalState, player_name);
            memset(&name, 0, sizeof(name));
            name.size = sizeof(name);
            name.short_name = player_name;
            name.long_name = NULL;
                if (g_networkSession->vtable->create_player(g_networkSession, &player, &name, NULL, NULL, 0, 0) >= 0)
                g_networkLocalPlayer = player;
        }
    }
    return 0;
}

/* @original Network_DialogSessionCallback (IGN_WIN.EXE @ 0x0045AC40, original source unknown)
 * @fidelity EXACT
 */
/* The pinned compiler retains the original message-API cache and interleaved
 * GUID publication. See windows_network_callback_c_recovery.md. */
int32_t __stdcall Network_DialogSessionCallback(const NetworkSessionDesc *description,
    uint32_t *timeout, uint32_t flags, void *context)
{
    HWND dialog = (HWND)context;
    LRESULT index;
    HGLOBAL allocation;
    uint32_t *item;
    (void)timeout;
    if ((flags & 1u) != 0) return 0;
    index = SendDlgItemMessageA(dialog, 0x3ec, 0x143u, 0, (LPARAM)description->session_name);
    if (index != -1) {
        allocation = GlobalAlloc(0x42u, 16u);
        item = (uint32_t *)GlobalLock(allocation);
        if (item != NULL) {
            memcpy(item, description->instance_guid, sizeof(description->instance_guid));
            SendDlgItemMessageA(dialog, 0x3ec, 0x151u, (WPARAM)index, (LPARAM)item);
        }
    }
    return 1;
}

/* @original Network_DialogEnumerateSessions (IGN_WIN.EXE @ 0x0045AB50, original source unknown)
 * @fidelity EXACT
 */
/* Native frame and ignored creation status; see complete-unit C trials in
 * windows_network_dialog_lists_matching.md. */
int32_t Network_DialogEnumerateSessions(HWND dialog)
{
    LRESULT index;
    const unsigned char *item;
    GUID provider;
    NetworkSessionDesc description;
    const GUID *application;
    index = SendDlgItemMessageA(dialog, 0x3eb, 0x147u, 0, 0);
    if (index != -1) {
        item = (const unsigned char *)(uintptr_t)SendDlgItemMessageA(dialog, 0x3eb, 0x150u, (WPARAM)index, 0);
        if (item != (const unsigned char *)(uintptr_t)-1 && item != NULL) {
            memcpy(&provider, item, sizeof(provider));
            Network_DialogCreateSession(&provider, &g_networkSession);
            memset(&description, 0, sizeof(description));
            description.size = 80;
            application = g_nativeApplicationGuidPtr;
            memcpy(description.application_guid, application, sizeof(GUID));
            SendDlgItemMessageA(dialog, 0x3ec, 0x14bu, 0, 0);
            g_networkSession->vtable->enum_sessions(g_networkSession, &description, 0,
                Network_DialogSessionCallback, dialog, 1u);
        }
    }
    return 0;
}

/* @original Network_DialogHost (IGN_WIN.EXE @ 0x0045A9D0, original source unknown)
 * @fidelity EXACT
 */
/* Retain full descriptor clears, explicit long-name zero and direct session calls.
 * See windows_network_transport_c_recovery.md for complete-owner C and placement evidence. */
int32_t Network_DialogHost(HWND dialog)
{
    LRESULT index;
    const unsigned char *item;
    GUID provider;
    char session_name[200];
    char player_name[200];
    NetworkPlayerNameDesc name;
    const GUID *application;
    uint32_t player;
    index = SendDlgItemMessageA(dialog, 0x3eb, 0x147u, 0, 0);
    if (index != -1) {
        item = (const unsigned char *)(uintptr_t)SendDlgItemMessageA(dialog, 0x3eb, 0x150u, (WPARAM)index, 0);
        if (item != (const unsigned char *)(uintptr_t)-1 && item != NULL) {
            memcpy(&provider, item, sizeof(provider));
            Network_DialogCreateSession(&provider, &g_networkSession);
            GetDlgItemTextA(dialog, 0x3ee, session_name, 200);
            memset(&g_networkSessionDescription, 0, sizeof(g_networkSessionDescription));
            g_networkSessionDescription.size = 80;
            g_networkSessionDescription.flags = 0x44u;
            application = g_nativeApplicationGuidPtr;
            memcpy(g_networkSessionDescription.application_guid, application, sizeof(GUID));
            g_networkSessionDescription.max_players = 23;
            g_networkSessionDescription.session_name = session_name;
            if (g_networkSession->vtable->open(g_networkSession, &g_networkSessionDescription, 2u) >= 0) {
                GetDlgItemTextA(dialog, 0x3ed, player_name, 200);
                memset(&name, 0, sizeof(name));
                name.size = sizeof(name);
                name.short_name = player_name;
                name.long_name = NULL;
                    if (g_networkSession->vtable->create_player(g_networkSession, &player, &name, NULL, NULL, 0, 0) >= 0)
                    g_networkLocalPlayer = player;
            }
        }
    }
    return 0;
}





/* @original Network_EnumPlayersCallback (IGN_WIN.EXE @ 0x0045ACD0, original source unknown)
 * @fidelity EXACT
 */
int32_t __stdcall Network_EnumPlayersCallback(
    uint32_t player_id,
    uint32_t player_type,
    const NetworkPlayerNameDesc *name_desc,
    uint32_t flags,
    void *context)
{
    int32_t index;
    (void)player_type;
    (void)flags;
    (void)context;
    if (g_networkEnumCount == 23) {
        return 1;
    }
    g_networkEnumPlayerIds[g_networkEnumCount] = player_id;
    strcpy(g_networkEnumRecords[g_networkEnumCount].name, name_desc->short_name);
    index = g_networkEnumCount;
    g_networkEnumCount++;
    g_networkEnumActive[index] = 1;
    return 1;
}
