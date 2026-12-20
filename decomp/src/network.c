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
volatile uint32_t g_networkSessionActive = 0;     /* VA 0x004BAB00 */
extern volatile NetworkLocalState g_networkLocalState; /* VA 0x0050F810 */

extern volatile int32_t g_networkPlayerCount;              /* VA 0x0050F7A8 */
extern volatile uint32_t g_networkPlayerIds[23];         /* VA 0x0050F7B0 */
extern volatile int32_t g_networkPlayerLimitReached;       /* VA 0x0050F80C */
extern volatile uint32_t g_networkEnumPlayerIds[23];     /* VA 0x0050F8D8 */
extern volatile int32_t g_networkEnumActive[23];         /* VA 0x0050F988 */
extern NetworkPlayerRecord g_networkEnumRecords[23];           /* VA 0x0050F9F0 */
extern NetworkPlayerRecord g_networkPlayerRecords[23];         /* VA 0x005102F0 */
extern volatile int32_t g_networkEnumCount;                /* VA 0x00510BEC */

volatile uint32_t g_networkFlagPrimary = 0;      /* VA 0x004BAAF8 */
volatile uint32_t g_networkFlagSecondary = 0;      /* VA 0x004BAAFC */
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
int32_t Network_ResetSetupDialogState(void);
int32_t __stdcall Network_EnumPlayersCallback(
    uint32_t player_id,
    uint32_t player_type,
    const NetworkPlayerNameDesc *name_desc,
    uint32_t flags,
    void *context);
int32_t Network_PollPlayers(void);
int32_t Network_GetConstantTwo(void);

/* @original Network_ResetSetupDialogState (IGN_WIN.EXE @ 0x00459D40)
 * Reset the selected network state before opening the setup dialog.
 * Behavioral review: tracking/behavior/0x59d40.json.
 */
int32_t Network_ResetSetupDialogState(void)
{
    int32_t i;
    HINSTANCE instance;
    *(volatile int32_t *)&g_multiplayerMode = 0;
    g_networkFlagPrimary = 0;
    g_networkFlagSecondary = 0;
    g_networkPlayerCount = 0;
    g_networkEnumCount = 0;
    g_networkSessionActive = 1;
    /* The pinned C string intrinsic inherits DF, as the four original clears did. */
    memset((void *)g_networkLocalState.player_active, 0, 23 * sizeof(uint32_t));
    memset((void *)g_networkPlayerIds, 0, 23 * sizeof(uint32_t));
    memset((void *)g_networkEnumActive, 0, 23 * sizeof(uint32_t));
    memset((void *)g_networkEnumPlayerIds, 0, 23 * sizeof(uint32_t));
    /* Keep each record pair interleaved and leave the remaining name bytes. */
    for (i = 0; i < 23; ++i) {
        volatile NetworkPlayerRecord *enumerated = &g_networkEnumRecords[i];
        volatile NetworkPlayerRecord *player = &g_networkPlayerRecords[i];
        enumerated->name[0] = 0;
        player->name[0] = 0;
        enumerated->caps_flags = 0;
        player->caps_flags = 0;
        enumerated->max_buffer_size = 0;
        player->max_buffer_size = 0;
        enumerated->hundred_baud = 0;
        player->hundred_baud = 0;
        enumerated->latency = 0;
        player->latency = 0;
        enumerated->timeout = 0;
        player->timeout = 0;
    }
    /* The dialog result is ignored and the one instance capture is passed twice. */
    instance = g_nativeWindowInstance;
    DialogBoxParamA(instance, MAKEINTRESOURCEA(0x66), NULL,
                    Network_DialogProcedure, (LPARAM)instance);
    return 1;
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
    g_networkSessionActive = 0;
    return 1;
}

/* @original Network_PollPlayers (IGN_WIN.EXE @ 0x00459E80)
 * Keep the old slots, even inactive ones. The single capacity test precedes
 * the whole merge; it is deliberately not a bound on later appends. */
int32_t Network_PollPlayers(void)
{
    NativeNetworkPollLocals work;
    NetworkSession *session;
    volatile NetworkPlayerRecord *record;
    volatile uint32_t *next_id;
    volatile int32_t *next_active;
    NetworkPlayerRecord *next_record;
    int32_t i, j, remaining;
    uint32_t id;

    g_networkEnumCount = 0;
    memset((void *)g_networkEnumActive, 0, sizeof(g_networkEnumActive));
    memset((void *)g_networkEnumPlayerIds, 0, sizeof(g_networkEnumPlayerIds));
    for (i = 0; i < 23; ++i) {
        record = &g_networkEnumRecords[i];
        record->name[0] = 0;
        record->caps_flags = 0;
        record->max_buffer_size = 0;
        record->hundred_baud = 0;
        record->latency = 0;
        record->timeout = 0;
    }

    session = *(NetworkSession * volatile *)&g_networkSession;
    g_networkPlayerLimitReached = 0;
    /* The callback never reads the uninitialized context. */
    if (session->vtable->enum_players(session, NULL, Network_EnumPlayersCallback,
                                      &work.context, 0x10) != 0)
        return 3000;

    memset(&work.caps, 0, sizeof(work.caps));
    session = *(NetworkSession * volatile *)&g_networkSession;
    work.caps.size = sizeof(work.caps);
    if (session->vtable->get_caps(session, &work.caps, 0) != 0)
        return 3010;
    g_networkLocalCaps[0] = 1;
    if (!(work.caps.flags & 2))
        g_networkLocalCaps[0] = 0;
    g_networkLocalCaps[1] = work.caps.max_buffer_size;
    g_networkLocalCaps[2] = work.caps.hundred_baud;
    g_networkLocalCaps[3] = work.caps.latency;
    g_networkLocalCaps[4] = work.caps.timeout;

    if (g_networkPlayerCount > 0) {
        remaining = g_networkPlayerCount;
        i = 0;
        do {
            if (g_networkPlayerActive[i] == 1) {
                j = 0;
                if (g_networkEnumCount > 0) {
                    id = g_networkPlayerIds[i];
                    do {
                        if (g_networkEnumPlayerIds[j] == id)
                            break;
                        ++j;
                    } while (j < g_networkEnumCount);
                }
                if (j == g_networkEnumCount)
                    g_networkPlayerActive[i] = 0;
            }
            ++i;
        } while (--remaining);
    }
    if (g_networkPlayerCount == 23) {
        g_networkPlayerLimitReached = 1;
        return 3250;
    }

    if (g_networkEnumCount > 0) {
        next_record = g_networkPlayerRecords + g_networkPlayerCount;
        next_id = g_networkPlayerIds + g_networkPlayerCount;
        next_active = g_networkPlayerActive + (next_id - g_networkPlayerIds);
        work.remaining = g_networkEnumCount;
        i = 0;
        do {
            if (g_networkEnumActive[i] == 1) {
                j = 0;
                if (next_id > g_networkPlayerIds) {
                    id = g_networkEnumPlayerIds[i];
                    do {
                        if (g_networkPlayerIds[j] == id)
                            break;
                        ++j;
                    } while (g_networkPlayerCount > j);
                }
                if (g_networkPlayerCount == j) {
                    *next_id++ = g_networkEnumPlayerIds[i];
                    *next_active++ = 1;
                    memcpy(next_record++, &g_networkEnumRecords[i], sizeof(NetworkPlayerRecord));
                    ++g_networkPlayerCount;
                }
            }
            ++i;
        } while (--work.remaining);
    }

    for (i = 0; i < g_networkPlayerCount; ++i) {
        memset(&work.caps, 0, sizeof(work.caps));
        session = *(NetworkSession * volatile *)&g_networkSession;
        id = g_networkPlayerIds[i];
        work.caps.size = sizeof(work.caps);
        if (session->vtable->get_player_caps(session, id, &work.caps, 0) != 0)
            return 3020;
        record = &g_networkPlayerRecords[i];
        record->caps_flags = 1;
        if (!(work.caps.flags & 2))
            record->caps_flags = 0;
        record->max_buffer_size = work.caps.max_buffer_size;
        record->hundred_baud = work.caps.hundred_baud;
        record->latency = work.caps.latency;
        record->timeout = work.caps.timeout;
    }
    return 1;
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
