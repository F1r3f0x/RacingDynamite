#ifndef IGNITION_NETWORK_H
#define IGNITION_NETWORK_H

#include <stdint.h>
#include <stddef.h>

typedef struct NetworkPlayerNameDesc {
    uint32_t size;
    uint32_t flags;
    const char *short_name;
    const char *long_name;
} NetworkPlayerNameDesc;
typedef char Network_ShortNameOffset[(offsetof(NetworkPlayerNameDesc, short_name) == 8) ? 1 : -1];

typedef struct NetworkCaps {
    uint32_t size;
    uint32_t flags;
    uint32_t max_buffer_size;
    uint32_t max_queue_size;
    uint32_t max_players;
    uint32_t hundred_baud;
    uint32_t latency;
    uint32_t max_local_players;
    uint32_t header_length;
    uint32_t timeout;
} NetworkCaps;
typedef char Network_CapsSize[(sizeof(NetworkCaps) == 40) ? 1 : -1];

typedef struct NetworkPlayerRecord {
    char name[80];
    uint32_t caps_flags;
    uint32_t max_buffer_size;
    uint32_t hundred_baud;
    uint32_t latency;
    uint32_t timeout;
} NetworkPlayerRecord;
typedef char Network_PlayerRecordSize[(sizeof(NetworkPlayerRecord) == 100) ? 1 : -1];
typedef char Network_PlayerRecordCapsOffset[(offsetof(NetworkPlayerRecord, caps_flags) == 0x50) ? 1 : -1];

typedef int32_t (__stdcall *NetworkEnumPlayersCallback)(
    uint32_t player_id,
    uint32_t player_type,
    const NetworkPlayerNameDesc *name_desc,
    uint32_t flags,
    void *context);

typedef struct NetworkSessionDesc {
    uint32_t size;
    uint32_t flags;
    uint32_t instance_guid[4];
    uint32_t application_guid[4];
    uint32_t max_players;
    uint32_t current_players;
    const char *session_name;
    const char *password;
    uint32_t reserved[2];
    uint32_t user[4];
} NetworkSessionDesc;
typedef char Network_SessionDescSize[(sizeof(NetworkSessionDesc) == 80) ? 1 : -1];
typedef char Network_SessionNameOffset[(offsetof(NetworkSessionDesc, session_name) == 48) ? 1 : -1];
typedef int32_t (__stdcall *NetworkEnumSessionsCallback)(
    const NetworkSessionDesc *description, uint32_t *timeout, uint32_t flags, void *context);

typedef struct NetworkSession NetworkSession;
typedef struct NetworkSessionVtable {
    void *slot00;
    void *slot04;
    uint32_t (__stdcall *release)(NetworkSession *self);
    void *slot0c;
    int32_t (__stdcall *close)(NetworkSession *self);
    void *slot14;
    int32_t (__stdcall *create_player)(NetworkSession *self, uint32_t *player,
        NetworkPlayerNameDesc *name, void *event, void *data, uint32_t data_size, uint32_t flags);
    void *slot1c;
    void *slot20;
    int32_t (__stdcall *destroy_player)(NetworkSession *self, uint32_t player);
    void *slot28;
    void *slot2c;
    int32_t (__stdcall *enum_players)(
        NetworkSession *self,
        void *session_guid,
        NetworkEnumPlayersCallback callback,
        void *context,
        uint32_t flags);
    int32_t (__stdcall *enum_sessions)(NetworkSession *self, NetworkSessionDesc *description,
        uint32_t timeout, NetworkEnumSessionsCallback callback, void *context, uint32_t flags);
    int32_t (__stdcall *get_caps)(NetworkSession *self, NetworkCaps *caps, uint32_t flags);
    void *slot3c;
    void *slot40;
    void *slot44;
    void *slot48;
    int32_t (__stdcall *get_player_caps)(
        NetworkSession *self,
        uint32_t player,
        NetworkCaps *caps,
        uint32_t flags);
    void *slot50;
    void *slot54;
    void *slot58;
    void *slot5c;
    int32_t (__stdcall *open)(NetworkSession *self, NetworkSessionDesc *description, uint32_t flags);
    int32_t (__stdcall *receive)(
        NetworkSession *self,
        uint32_t *from_player,
        uint32_t *to_player,
        uint32_t flags,
        void *data,
        uint32_t *size);
    int32_t (__stdcall *send)(
        NetworkSession *self,
        uint32_t from_player,
        uint32_t to_player,
        uint32_t flags,
        void *data,
        uint32_t size);
} NetworkSessionVtable;
typedef char Network_ReleaseOffset[(offsetof(NetworkSessionVtable, release) == 8) ? 1 : -1];
typedef char Network_CloseOffset[(offsetof(NetworkSessionVtable, close) == 16) ? 1 : -1];
typedef char Network_CreatePlayerOffset[(offsetof(NetworkSessionVtable, create_player) == 24) ? 1 : -1];
typedef char Network_DestroyPlayerOffset[(offsetof(NetworkSessionVtable, destroy_player) == 36) ? 1 : -1];
typedef char Network_EnumPlayersOffset[(offsetof(NetworkSessionVtable, enum_players) == 48) ? 1 : -1];
typedef char Network_EnumSessionsOffset[(offsetof(NetworkSessionVtable, enum_sessions) == 52) ? 1 : -1];
typedef char Network_GetCapsOffset[(offsetof(NetworkSessionVtable, get_caps) == 56) ? 1 : -1];
typedef char Network_GetPlayerCapsOffset[(offsetof(NetworkSessionVtable, get_player_caps) == 76) ? 1 : -1];
typedef char Network_OpenOffset[(offsetof(NetworkSessionVtable, open) == 96) ? 1 : -1];
typedef char Network_ReceiveOffset[(offsetof(NetworkSessionVtable, receive) == 100) ? 1 : -1];
typedef char Network_SendOffset[(offsetof(NetworkSessionVtable, send) == 104) ? 1 : -1];
struct NetworkSession {
    NetworkSessionVtable *vtable;
};

typedef struct NetworkLocalState {
    char join_name[80];
    uint32_t local_caps[5];
    uint32_t local_player;
    int32_t player_active[24];
} NetworkLocalState;
typedef char Network_LocalStateSize[(sizeof(NetworkLocalState) == 200) ? 1 : -1];
typedef char Network_LocalCapsOffset[(offsetof(NetworkLocalState, local_caps) == 80) ? 1 : -1];
typedef char Network_LocalPlayerOffset[(offsetof(NetworkLocalState, local_player) == 100) ? 1 : -1];
typedef char Network_LocalActiveOffset[(offsetof(NetworkLocalState, player_active) == 104) ? 1 : -1];

extern volatile NetworkLocalState g_networkLocalState; /* VA 0x0050F810..0x0050F8D7 */
#define g_networkLocalCaps (g_networkLocalState.local_caps)
#define g_networkLocalPlayer (g_networkLocalState.local_player)
#define g_networkPlayerActive (g_networkLocalState.player_active)

extern NetworkSession *g_networkSession;      /* VA 0x004BAB04 */
extern volatile uint32_t g_networkSessionActive;          /* VA 0x004BAB00 */
extern volatile int32_t g_networkPlayerCount;           /* VA 0x0050F7A8 */
extern volatile uint32_t g_networkPlayerIds[23];        /* VA 0x0050F7B0 */
extern volatile int32_t g_networkPlayerLimitReached;    /* VA 0x0050F80C */
extern volatile uint32_t g_networkEnumPlayerIds[23];    /* VA 0x0050F8D8 */
extern volatile int32_t g_networkEnumActive[23];        /* VA 0x0050F988 */
extern NetworkPlayerRecord g_networkEnumRecords[23];    /* VA 0x0050F9F0 */
extern NetworkPlayerRecord g_networkPlayerRecords[23];  /* VA 0x005102F0 */
extern volatile int32_t g_networkEnumCount;             /* VA 0x00510BEC */

int32_t Network_CloseSession(void);
int32_t Network_PollPlayers(void);
int32_t Network_GetConstantTwo(void);
int32_t Network_Send(int32_t player_slot, void *data, uint32_t size);
int32_t Network_Receive(int32_t *inout_slot, void *data, uint32_t *inout_size, int32_t receive_all);
int32_t Network_HandleSystemMessage(const uint32_t *data, uint32_t *size, int32_t status);
int32_t Network_ResolveSenderSlot(
    int32_t *out_slot,
    void *data,
    uint32_t *size,
    int32_t status,
    uint32_t sender_id);
int32_t __stdcall Network_EnumPlayersCallback(
    uint32_t player_id,
    uint32_t player_type,
    const NetworkPlayerNameDesc *name_desc,
    uint32_t flags,
    void *context);

#endif
