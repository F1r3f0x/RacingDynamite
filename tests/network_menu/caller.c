/* Only the session vtable is scripted. Execute a copy of the two native
 * pushes, CALL and cleanup; relocate the call back into the linked game. */
#include "menu.h"
#include <stdlib.h>

extern volatile uint32_t g_menuLobbyPacket[256];

typedef int32_t (__cdecl *Span)(void);
static NetworkSessionVtable methods;
static NetworkSession session = { &methods };
static int scenario, players, polls, caps, details, sends, receives;
static int failure, wrong;

static void check(int expression, int code)
{
    if (!expression && !failure)
        failure = code;
}

static int32_t __stdcall enumerate(NetworkSession *self, void *guid, NetworkEnumPlayersCallback callback,
                                   void *context, uint32_t flags)
{
    int i;
    NetworkPlayerNameDesc name;
    char text[16];
    check(self == &session && !guid && context && flags == 16, 1);
    check(callback == Network_EnumPlayersCallback && !g_networkEnumCount, 2);
    ++polls;
    if (scenario == 1)
        return 1;
    memset(&name, 0, sizeof(name));
    name.size = sizeof(name);
    name.short_name = text;
    for (i = 0; i < players; ++i) {
        sprintf(text, "P%d", i);
        check(callback(101 + i, 0, &name, 0, context) == 1, 3);
    }
    return 0;
}

static void fill(NetworkSession *self, NetworkCaps *out, uint32_t flags, int n)
{
    NetworkCaps initial;
    memset(&initial, 0, sizeof(initial));
    initial.size = sizeof(initial);
    check(self == &session && !flags && !memcmp(&initial, out, sizeof(initial)), 4);
    out->flags = (n & 1) ? 2 : 0;
    out->max_buffer_size = 1000 + n;
    out->hundred_baud = 2000 + n;
    out->latency = 3000 + n;
    out->timeout = 4000 + n;
}

static int32_t __stdcall get_caps(NetworkSession *self, NetworkCaps *out, uint32_t flags)
{
    ++caps;
    fill(self, out, flags, 9);
    return scenario == 2;
}

static int32_t __stdcall get_player(NetworkSession *self, uint32_t who,
                                    NetworkCaps *out, uint32_t flags)
{
    check(who == 101u + details, 5);
    fill(self, out, flags, details++);
    return scenario == 3 && details == 1;
}

static int32_t __stdcall receive(NetworkSession *self, uint32_t *from, uint32_t *to,
                                uint32_t flags, void *data, uint32_t *size)
{
    uint32_t *w = data;
    int i, lobby = data == (void *)g_menuLobbyPacket;
    check(self == &session && *to == 0x1234 && *size == 1024, 6);
    check(lobby || data == (void *)g_menuNetworkPacketBuffer, 7);
    check(flags == (lobby || g_menuLobbyState[0] == 3 ? 1u : 2u), 8);
    if (flags == 2)
        check(*from == 101, 9);
    *from = 101;
    ++receives;
    if (scenario == 4)
        return (int32_t)0x88770096u;
    memset(w, 0, 244);
    if (lobby) {
        w[0] = g_menuLobbyState[0] == 3 ? 7 : 1;
        w[1] = 5;
        w[2] = 7;
        strcpy((char *)(w + 3), "Guest");
    } else {
        w[0] = scenario == 5 ? 8 : 6;
        w[1] = 17;
        w[2] = 19;
        w[3] = 23;
        w[4] = 29;
        w[5] = 3;
        w[6] = 41;
        for (i = 0; i < 3; ++i) {
            w[7+i] = 100 + i;
            w[15+i] = 200 + i;
            w[23+i] = 300 + i;
            sprintf((char *)(w+31)+15*i, "Wire%d", i);
        }
    }
    *size = 244;
    return 0;
}

static int32_t __stdcall send_packet(NetworkSession *self, uint32_t from, uint32_t to,
                                    uint32_t flags, void *data, uint32_t size)
{
    uint32_t *w = data;
    int i;
    check(self == &session && from == 0x1234 && flags == 8, 10);
    if (size == 4) {
        check(data == (void *)g_menuNetworkPacketBuffer && to == 101u + sends, 11);
        if (w[0] != 8)
            wrong = 1;
    } else if (size == 8) {
        check(data == (void *)g_menuLobbyPacket && to == 101u + sends, 12);
        check(w[0] == 1 && w[1] == sends + 1u, 13);
    } else if (size == 244) {
        check(to == 101u + sends - players, 14);
        if (w[0] != 6)
            wrong = 2;
        check(w[1] == 16 && w[2] == 17 && w[3] == 18 && w[4] == 19, 15);
        check(w[5] == 3 && w[6] == (uint32_t)players, 16);
        for (i = 0; i < 8; ++i) {
            char name[16];
            sprintf(name, "Home%d", i);
            check(w[7+i] == 30u+i && w[15+i] == 40u+i && w[23+i] == 50u+i, 17);
            check(!strcmp(name, (char *)(w+31)+15*i), 18);
        }
    } else {
        check(size == 27 && to == 101 && w[0] == 7 && w[1] == 40 && w[2] == 2, 19);
        check(!strcmp("Home0", (char *)(w+3)), 20);
    }
    ++sends;
    return scenario == 6;
}

static Span caller(int lobby)
{
    const uint8_t *start;
    uint8_t *copy;
    const void *dest;
    char offset[24];
    if (!GetEnvironmentVariableA("RACING_MENU_CALL_OFFSET", offset, sizeof(offset)))
        ExitProcess(191);
    start = (lobby ? (const uint8_t *)Menu_DrawPageFrame : (const uint8_t *)Menu_Tick) + atoi(offset);
    dest = lobby ? (const void *)Menu_NetworkLobbyTick : (const void *)Menu_SyncMultiplayerTransition;
    if (start[0] != 0x68 || *(uint32_t *)(start+1) != (uint32_t)&g_menuPersistentSettings ||
        start[5] != 0x68 || *(uint32_t *)(start+6) != (uint32_t)g_menuLobbyState ||
        start[10] != 0xe8 || start+15+*(int32_t *)(start+11) != dest ||
        start[15] != 0x83 || start[16] != 0xc4 || start[17] != 8)
        ExitProcess(192);
    copy = VirtualAlloc(NULL, 19, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!copy)
        ExitProcess(193);
    memcpy(copy, start, 18);
    *(uint32_t *)(copy+11) = (uint32_t)dest - (uint32_t)(copy+15);
    copy[18] = 0xc3;
    FlushInstructionCache(GetCurrentProcess(), copy, 19);
    return (Span)copy;
}

static void prepare(int mode, int n)
{
    int i;
    volatile MenuPersistentSettings *s = &g_menuPersistentSettings;
    scenario = n;
    players = n == 7 ? 1 : n == 8 ? 7 : 3;
    polls = caps = details = sends = receives = failure = wrong = 0;
    g_networkSession = &session;
    memset((void *)&g_networkLocalState, 0, sizeof(g_networkLocalState));
    memset((void *)g_networkPlayerIds, 0, sizeof(g_networkPlayerIds));
    memset(g_networkPlayerRecords, 0, sizeof(g_networkPlayerRecords));
    memset((void *)s, 0, sizeof(*s));
    g_networkPlayerCount = 0;
    g_networkLocalPlayer = 0x1234;
    g_menuLobbyState[0] = mode;
    g_menuLobbyState[2] = 0;
    g_menuLobbyState[3] = n == 9 ? players : 0;
    g_menuNetworkLobbyTickCounter = n == 10 ? 4 : 5;
    g_menuNetworkHostPeerSlot = 0;
    g_menuSelectedCarPreviewIndex = 1;
    s->track_index = 16;
    s->difficulty_tier = 17;
    s->obstacles_enabled = 18;
    s->game_difficulty = 19;
    s->num_racers = 3;
    for (i = 0; i < 8; ++i) {
        (&s->player1_driver_type)[i] = 30 + i;
        s->player_car_ids[i] = 40 + i;
        s->driver_order[i] = 50 + i;
        sprintf((char *)s->player1_custom_name + 15*i, "Home%d", i);
    }
}

static void exercise(Span run, int lobby, int mode, int n)
{
    int i, result;
    int early = lobby && n == 10;
    int poll = mode == 4 || (lobby && !early);
    volatile MenuPersistentSettings *s = &g_menuPersistentSettings;
    prepare(mode, n);
    if (lobby && mode == 4)
        g_menuNetworkHostPeerSlot = -1;
    if (!poll && !lobby) {
        g_networkPlayerCount = players;
        for (i = 0; i < players; ++i) {
            g_networkPlayerIds[i] = 101 + i;
            g_networkPlayerActive[i] = 1;
        }
    }
    result = run();
    if (poll && n != 1 && n != 2) {
        check(g_networkPlayerCount == players && g_networkLocalCaps[0] == 1, 21);
        check(g_networkLocalCaps[4] == 4009, 22);
        for (i = 0; i < players; ++i) {
            NetworkPlayerRecord *p = g_networkPlayerRecords + i;
            char name[16];
            sprintf(name, "P%d", i);
            check(g_networkPlayerIds[i] == 101u+i && !strcmp(p->name, name), 23);
            if (g_networkPlayerActive[i] != 1)
                wrong = 3;
            if (n != 3) {
                check(p->caps_flags == (i & 1) && p->max_buffer_size == 1000u+i, 24);
                check(p->hundred_baud == 2000u+i && p->latency == 3000u+i && p->timeout == 4000u+i, 25);
            }
        }
    }
    check(polls == poll && caps == (poll && n != 1), 26);
    check(details == (!poll || n == 1 || n == 2 ? 0 : n == 3 ? 1 : players), 27);
    if (early) {
        check(result == 0 && !sends && !receives && g_menuNetworkLobbyTickCounter == 5, 28);
    } else if (lobby && mode == 3) {
        check(result == (n != 9) && receives == 1 && sends == players*2, 29);
        check(g_menuLobbyState[3] == (uint32_t)players && s->player1_driver_type == 2, 30);
        if (n != 4) {
            check(s->player_car_ids[1] == 5 && s->player2_driver_type == 7, 31);
            check(!strcmp((char *)s->driver_names[0], "Guest"), 32);
        }
    } else if (lobby) {
        check(!result && receives == players && sends == (n == 4 ? 0 : players), 33);
        check(g_menuSelectedCarPreviewIndex == (n == 4 ? 0 : 5), 34);
        check(g_menuLobbyState[2] == (n == 4 ? 0u : 1u), 35);
    } else if (mode == 3) {
        check(receives == 1 && sends == players && g_menuLobbyState[2] == 2, 36);
    } else if (n == 1 || n == 2) {
        check(!receives && !sends && !g_networkPlayerCount, 37);
    } else {
        check(!sends && receives == 1, 38);
        check(g_menuLobbyState[2] == (n == 5 ? 2u : 0u), 39);
        if (n != 4 && n != 5) {
            check(s->player2_driver_type == 100 && s->player_car_ids[1] == 200, 40);
            check(s->player_car_ids[0] == 40 && s->driver_order[0] == 301, 41);
            check(!strcmp((char *)s->driver_names[0], "Wire0"), 42);
            check(g_menuLobbyState[3] == 41 && s->game_difficulty == 29, 43);
            check(s->track_index == 17 && s->difficulty_tier == 19 && s->obstacles_enabled == 23, 44);
        }
    }
    if (wrong || failure) {
        printf("menu mismatch %d %d %d %d\n", mode, n, wrong, failure);
        fflush(stdout);
        ExitProcess(wrong ? 181 : 194);
    }
}

int main(void)
{
    int mode, n, scenarios = 0;
    int lobby = getenv("RACING_MENU_LOBBY") != NULL;
    Span run = caller(lobby);
    methods.enum_players = enumerate;
    methods.get_caps = get_caps;
    methods.get_player_caps = get_player;
    methods.receive = receive;
    methods.send = send_packet;
    for (mode = 3; mode <= 4; ++mode) {
        for (n = 0; n <= 10; ++n) {
            if (lobby && (n == 1 || n == 2))
                continue;
            exercise(run, lobby, mode, n);
            ++scenarios;
        }
    }
    printf("menu scenarios %d\n", scenarios);
    return 0;
}
