/* Execute the production dispatcher's adjacent send and receive calls.
 * The native transport, mapping and shared game state are not stubbed. */
#include "menu.h"
#include "race_network_state.h"
#include <stdlib.h>

extern uint8_t * volatile g_pVehicleCameraStates;
extern volatile double g_raceOrderingElapsedTime;
typedef void (__cdecl *Dispatch)(void);
enum Case {
    PK_BASIC, PK_NO_EVENT, PK_INACTIVE, PK_ERROR, PK_INVALID, PK_FIRST, PK_NEGATIVE,
    PK_NONONE, PK_SHORT, PK_DRAIN, PK_HIGH_EVENT, PK_LOOPBACK, PK_CASES
};
static NetworkSessionVtable operations;
static NetworkSession session = { &operations };
static MenuSyncRacerView racers[3];
static MenuSyncCameraView cameras[3];
static MenuRaceStatePacket sent[6];
static int test, mode, sends, requests[2], wrong, bad;

static void check(int ok, int code)
{
    if (!ok && !bad)
        bad = code;
}

static int32_t __stdcall transmit(NetworkSession *self, uint32_t source, uint32_t target,
                                 uint32_t flags, void *data, uint32_t size)
{
    MenuRaceStatePacket *p = data;
    int i = mode == 3 ? sends % 3 : 0;
    if (sends >= 6)
        ExitProcess(191);
    check(self == &session && source == 300 && flags == 8, 1);
    check(target == (mode == 3 ? 101u+sends/3 : 102u), 2);
    check(data == (void *)&g_menuOutgoingRacePacket && size == 198, 3);
    if (p->type != 5)
        wrong = 1;
    check(p->player_index == (mode == 3 ? i : 1) && p->command == 0x8001+i, 4);
    check(p->event == (test == PK_NO_EVENT || test == PK_HIGH_EVENT ? 0 : 7), 5);
    check(p->event_player == (test == PK_NO_EVENT ? 0x5555 : 0), 6);
    check(p->racer_0008 == 100u+i && p->racer_000c == 200u+i, 7);
    check(p->camera_0068 == 300u+i && p->camera_0074 == 400u+i, 8);
    check(p->racer_053c == 0x80+i && p->racer_0560 == 0x90+i &&
          p->camera_00a8 == 0xa0+i && p->camera_00d4 == 0xb0+i, 9);
    sent[sends++] = *p;
    return test == PK_ERROR ? (int32_t)0x80070057u : 0;
}

static int32_t __stdcall receive(NetworkSession *self, uint32_t *from, uint32_t *to,
                                uint32_t flags, void *data, uint32_t *size)
{
    int slot = *from - 101;
    int index;
    MenuRaceStatePacket p;
    if (slot < 0 || slot > 1)
        ExitProcess(192);
    index = requests[slot]++;
    check(self == &session && flags == 2 && *to == 300, 10);
    check(data == (void *)&g_menuIncomingRaceBuffer && *size == 1024, 11);
    check(sends == (mode == 3 ? 6 : 1), 12);
    check(!g_gameNetworkEventCode || index || slot == 1 && mode == 3, 13);
    if (slot != (mode == 3 ? 0 : 1) || test == PK_ERROR || index >= (test == PK_DRAIN ? 2 : 1))
        return (int32_t)0x88770096u;
    memset(&p, 0, sizeof(p));
    p.type = test == PK_INVALID ? 6 : 5;
    p.player_index = test == PK_NEGATIVE ? 0xffff : test == PK_FIRST ? 0 : 2;
    p.command = 0xfffe;
    p.event = 0x8000;
    p.event_player = 0;
    p.racer_0008 = 500 + index;
    p.racer_000c = 600 + index;
    p.camera_0068 = 700 + index;
    p.camera_0074 = 800 + index;
    p.racer_053c = 0xf2;
    p.racer_0560 = 0x80;
    p.camera_00a8 = 0xfe;
    p.camera_00d4 = 0x7f;
    if (test == PK_LOOPBACK)
        p = sent[mode == 3 ? 2 : 0];
    *size = test == PK_SHORT ? 8 : sizeof(p);
    memcpy(data, &p, *size);
    return 0;
}

static Dispatch entry(void)
{
    const uint8_t *original;
    uint8_t *copy;
    int i;
    char offset[24];
    if (!GetEnvironmentVariableA("RACING_PAIR_START", offset, sizeof(offset)))
        ExitProcess(193);
    original = (const uint8_t *)Game_StateDispatcher + atoi(offset);
    copy = VirtualAlloc(NULL, 67, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!copy)
        ExitProcess(194);
    memcpy(copy, original, 66);
    for (i = 19; i <= 59; i += 40) {
        const void *dest = i == 19 ? (const void *)Menu_SendRaceState :
                                    (const void *)Menu_ReceiveRaceState;
        if (original[i-1] != 0xe8 || original+i+4+*(int32_t *)(original+i) != dest)
            ExitProcess(195);
        *(uint32_t *)(copy+i) = (uint32_t)dest - (uint32_t)(copy+i+4);
    }
    copy[66] = 0xc3;
    FlushInstructionCache(GetCurrentProcess(), copy, 67);
    return (Dispatch)copy;
}

static void prepare(void)
{
    int i;
    uint32_t *time_words = (uint32_t *)&g_raceOrderingElapsedTime;
    sends = requests[0] = requests[1] = wrong = bad = 0;
    memset((void *)&g_menuIncomingRaceBuffer, 0, sizeof(g_menuIncomingRaceBuffer));
    memset((void *)&g_menuOutgoingRacePacket, 0x55, sizeof(g_menuOutgoingRacePacket));
    memset(racers, 0, sizeof(racers));
    memset(cameras, 0, sizeof(cameras));
    g_raceNetworkState[0] = mode;
    g_raceNetworkState[1] = 0x7abc1234;
    g_raceNetworkState[2] = 4;
    g_networkSession = &session;
    g_networkPlayerCount = 2;
    g_networkLocalPlayer = 300;
    g_menuNetworkSessionPlayerCount = 3;
    g_menuNetworkHostPeerSlot = 1;
    g_menuSelectedCarPreviewIndex = 1;
    g_gameNetworkEventCode = test == PK_NO_EVENT ? 0 : test == PK_HIGH_EVENT ? 0x10000 : 7;
    g_gameQuittingPlayerIndex = 1;
    g_pGameRacerStates = (uint8_t *)racers;
    g_pVehicleCameraStates = (uint8_t *)cameras;
    time_words[0] = 0x89abcdef;
    time_words[1] = 0x7ff01234;
    for (i = 0; i < 2; ++i) {
        g_networkPlayerIds[i] = 101+i;
        g_networkPlayerActive[i] = test == PK_NONONE ? 2 : test == PK_INACTIVE ? 0 : 1;
    }
    for (i = 0; i < 3; ++i) {
        racers[i].field_0008 = 100+i;
        racers[i].field_000c = 200+i;
        racers[i].field_4844 = 0x12348001u+i;
        racers[i].field_053c.word = 0x12340080u+i;
        racers[i].field_0560.word = 0x12340090u+i;
        racers[i].field_0550 = 33;
        racers[i].field_0614 = 61;
        racers[i].field_0618 = 62;
        racers[i].field_0624 = 63;
        racers[i].field_0628 = 64;
        cameras[i].field_0038 = 38;
        cameras[i].field_0054 = 54;
        cameras[i].field_0068 = 300+i;
        cameras[i].field_0074 = 400+i;
        cameras[i].field_00a8.word = 0x123400a0u+i;
        cameras[i].field_00d4.word = 0x123400b0u+i;
    }
}

static void inspect(void)
{
    int i, updated = 2, disabled = test == PK_INACTIVE || test == PK_NONONE;
    int invalid = disabled || test == PK_INVALID || test == PK_NEGATIVE || test == PK_ERROR;
    if (test == PK_FIRST)
        updated = mode == 3 ? 0 : 1;
    if (invalid || (test == PK_LOOPBACK && mode == 4))
        updated = -1;
    check(sends == (disabled ? 0 : mode == 3 ? 6 : 1), 14);
    check(g_raceNetworkState[0] == mode && g_raceNetworkState[1] == 0x7abc1234 &&
          g_raceNetworkState[2] == 4, 15);
    check(requests[0] + requests[1] == (disabled ? 0 : (mode == 3 ? 2 : 1) +
          (test == PK_ERROR ? 0 : test == PK_DRAIN ? 2 : 1)), 16);
    for (i = 0; i < 3; ++i) {
        MenuSyncRacerView *r = &racers[i];
        MenuSyncCameraView *c = &cameras[i];
        if (i != updated) {
            check(!r->field_4844 && !r->field_4848 && r->field_0008 == 100u+i, 17);
            continue;
        }
        if (r->field_4848 != 1)
            wrong = 2;
        if (mode == 3) {
            check(r->field_061c == 61 && r->field_0620 == 62, 18);
            check(r->field_0624 == 0x89abcdef && r->field_0628 == 0x7ff01234, 19);
            check(r->field_062c == (test == PK_DRAIN ? 0x89abcdefu : 63u), 20);
        } else {
            check(!r->field_061c && r->field_0624 == 63, 21);
        }
        if (test == PK_LOOPBACK) {
            check(r->field_4844 == 0xffff8003 && r->field_053c.word == 0xffffff82, 22);
            check(r->field_0008 == 102 && c->field_0068 == 302, 23);
            check(g_gameNetworkEventCode == 7 && g_gameQuittingPlayerIndex == 1, 24);
        } else if (test == PK_SHORT) {
            check(r->field_4844 == 0xfffffffe && !r->field_0008 && !r->field_053c.word, 25);
            check(r->field_0550 == 33 && !g_gameNetworkEventCode, 26);
        } else {
            int k = test == PK_DRAIN;
            check(r->field_4844 == 0xfffffffe && r->field_0008 == 500u+k, 27);
            check(c->field_0038 == 700u+k && c->field_0068 == 700u+k, 28);
            check(c->field_0040 == (k ? 700u : 38u) && c->field_005c == (k ? 800u : 54u), 29);
            check(r->field_053c.word == 0xfffffff2 && r->field_0560.word == 0xffffff80, 30);
            check(c->field_00a8.word == 0xfffffffe && c->field_00d4.word == 127, 31);
            check(r->field_0550 == (k ? 0u : 1u), 32);
            check(g_gameNetworkEventCode == -32768 && g_gameQuittingPlayerIndex == 1, 33);
        }
    }
    if (updated == -1)
        check(!g_gameNetworkEventCode, 34);
}

int main(void)
{
    Dispatch run = entry();
    operations.send = transmit;
    operations.receive = receive;
    for (mode = 3; mode <= 4; ++mode) {
        for (test = 0; test < PK_CASES; ++test) {
            prepare();
            run();
            inspect();
            if (wrong) {
                printf("packet mutation %d %d %d\n", wrong, mode, test);
                return 181;
            }
            if (bad) {
                printf("packet failure %d %d %d\n", bad, mode, test);
                return 196;
            }
        }
    }
    printf("packet scenarios %d\n", 2*PK_CASES);
    return 0;
}
