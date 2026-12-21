/* Both targets enter via the actual dispatcher push/call/cleanup/phase read.
 * The game owns the transport and sender resolution. Only the session is fake. */
#include "menu.h"
#include "race_network_state.h"

typedef struct Fixup {
    uint32_t offset;
    const void *target;
    uint32_t add, initial, relative;
} Fixup;
#include "reference.h"

enum Script {
    DRAIN, REDIRECT, NO_PACKET, OTHER_MARKER, INACTIVE, NONONE, PRELOADED,
    SHRINK_RECEIVE, GROW_SEND, SHRINK_SEND, WRONG_PEER, CHANGE_ON_SEND,
    CHANGE_ON_RECEIVE, SEND_ERROR, SILENT
};
typedef struct Scenario {
    int32_t mode, count, ticks, script, frames;
} Scenario;
static const Scenario scenarios[] = {
    {3,  3, 0, DRAIN, 1},
    {3,  1, 0, DRAIN, 1},
    {3, 23, 0, DRAIN, 1},
    {3,  3, 0, REDIRECT, 1},
    {3,  3, 0, NO_PACKET, 1},
    {3,  3, 0, OTHER_MARKER, 1},
    {3,  3, 0, INACTIVE, 1},
    {3,  3, 0, NONONE, 1},
    {3,  3, 0, PRELOADED, 1},
    {3,  3, 0, SHRINK_RECEIVE, 1},
    {3,  1, 0, GROW_SEND, 1},
    {3,  3, 0, SHRINK_SEND, 1},
    {3,  3, 0, SEND_ERROR, 1},
    {3,  0, 0, NO_PACKET, 1},
    {3, -1, 0, NO_PACKET, 1},
    {4,  3, THRESHOLD - 1, DRAIN, 1},
    {4,  3, THRESHOLD, DRAIN, 1},
    {4,  3, THRESHOLD, OTHER_MARKER, 1},
    {4,  3, THRESHOLD, WRONG_PEER, 1},
    {4,  3, THRESHOLD, CHANGE_ON_SEND, 1},
    {4,  3, THRESHOLD, CHANGE_ON_RECEIVE, 1},
    {4,  3, THRESHOLD, SEND_ERROR, 1},
    {4,  3, 0x7fffffff, NO_PACKET, 1},
    {4,  3, 0, SILENT, 24},
    {2,  3, 7, DRAIN, 1},
    {-1, 3, 7, DRAIN, 1}
};

typedef struct Event {
    uint32_t sending, peer, marker, size, phase, ticks, count, flags;
} Event;
typedef struct Observation {
    Event events[100];
    uint32_t calls, received[23], sent, phases[24];
    uint32_t load[256], start[256], flags[23], ids[23];
    int32_t block[3], host, ticks, count, last_result;
    NetworkLocalState local;
} Observation;
static Observation current, expected;
static const Scenario *scenario;
static NetworkSessionVtable operations;
static NetworkSession session = { &operations };
static unsigned char *span, *original;
static uint32_t call_operand;

static void require(int condition, int code)
{
    if (!condition) {
        printf("ready control failed %d\n", code);
        fflush(stdout);
        ExitProcess(190);
    }
}

static void record(NetworkSession *self, uint32_t sending, uint32_t id, void *data, uint32_t size)
{
    uint32_t i;
    Event *event;
    require(self == &session && data == (void *)PACKET && current.calls < 100, 1);
    require(id >= 0x100 && id < 0x100 + 23, 2);
    event = &current.events[current.calls++];
    event->sending = sending;
    event->peer = id - 0x100;
    event->marker = PACKET[0];
    event->size = size;
    event->phase = g_raceNetworkState[2];
    event->ticks = g_menuNetworkReadyRetryTicks;
    event->count = g_networkPlayerCount;
    for (i = 0; i < 23; ++i)
        if (g_menuCarModelActiveSlots[i] == 1)
            event->flags |= 1u << i;
}

static int32_t __stdcall receive(NetworkSession *self, uint32_t *from, uint32_t *to,
                                 uint32_t flags, void *data, uint32_t *size)
{
    uint32_t peer, index;
    int script = scenario->script;
    require(flags == 2 && to == &g_networkLocalPlayer && *size == 1024, 3);
    record(self, 0, *from, data, *size);
    peer = *from - 0x100;
    index = current.received[peer]++;
    *size = 8;
    if (script == NO_PACKET || script == SILENT || script == PRELOADED)
        return (int32_t)0x8877001eu;
    if (scenario->mode == 3) {
        if (index >= 2)
            return (int32_t)0x8877001eu;
        if (script == SHRINK_RECEIVE)
            g_networkPlayerCount = 1;
        if (script == REDIRECT)
            *from = 0x100 + (peer + 1) % 3;
        PACKET[0] = index == 0 || script == OTHER_MARKER ? 0x1122 : REQUEST;
    } else {
        if (script == WRONG_PEER)
            *from = 0x100;
        if (script == CHANGE_ON_RECEIVE) {
            g_menuNetworkHostPeerSlot = 2;
            *from = 0x102;
        }
        PACKET[0] = script == OTHER_MARKER ? REQUEST : REPLY;
    }
    PACKET[1] = 0xaa000000u | (peer << 8) | index;
    return 0;
}

static int32_t __stdcall send_packet(NetworkSession *self, uint32_t from, uint32_t to,
                                     uint32_t flags, void *data, uint32_t size)
{
    require(flags == 8 && from == 0x77 && size == 4, 4);
    record(self, 1, to, data, size);
    ++current.sent;
    if (scenario->script == CHANGE_ON_SEND)
        g_menuNetworkHostPeerSlot = 2;
    if (scenario->script == SHRINK_SEND)
        g_networkPlayerCount = 1;
    if (scenario->script == GROW_SEND) {
        g_networkPlayerCount = 3;
        PACKET[0] = 0x12345678u;
    }
    return scenario->script == SEND_ERROR ? (int32_t)0x8877010eu : 0;
}

static uint32_t word(const unsigned char *address)
{
    uint32_t value;
    memcpy(&value, address, sizeof(value));
    return value;
}

static void observe(int reference, int seed)
{
    int i;
    int32_t (__cdecl *dispatch)(void) = (int32_t (__cdecl *)(void))span;
    uint32_t operand = reference ? (uint32_t)original - (uint32_t)(span + 10) : call_operand;
    memcpy(span + 6, &operand, 4);
    require(FlushInstructionCache(GetCurrentProcess(), span, 22), 5);
    memset(&current, 0, sizeof(current));
    memset((void *)g_menuLoadReadyPacket, seed, sizeof(g_menuLoadReadyPacket));
    memset((void *)g_menuStartReadyPacket, seed ^ 255, sizeof(g_menuStartReadyPacket));
    memset((void *)&g_networkLocalState, seed, sizeof(g_networkLocalState));
    g_networkSession = &session;
    g_networkLocalPlayer = 0x77;
    g_networkPlayerCount = scenario->count;
    g_raceNetworkState[0] = scenario->mode;
    g_raceNetworkState[1] = 0x13572468;
    g_raceNetworkState[2] = PHASE - 1;
    g_menuNetworkHostPeerSlot = 1;
    g_menuNetworkReadyRetryTicks = scenario->ticks;
    g_fileErrorLine = 0x314159;
    for (i = 0; i < 23; ++i) {
        g_networkPlayerActive[i] = 1;
        g_networkPlayerIds[i] = 0x100 + i;
        g_menuCarModelActiveSlots[i] = i >= scenario->count ? 0xa5a5a5a5u :
            (scenario->script == PRELOADED ? 1 : 0);
    }
    if (scenario->script == INACTIVE)
        g_networkPlayerActive[1] = 0;
    if (scenario->script == NONONE)
        g_networkPlayerActive[1] = 2;
    for (i = 0; i < scenario->frames; ++i) {
        current.phases[i] = dispatch();
        require(current.phases[i] == (uint32_t)g_raceNetworkState[2], 6);
    }
    require(g_raceNetworkState[1] == 0x13572468, 7);
    memcpy(current.block, (const void *)g_raceNetworkState, sizeof(current.block));
    memcpy(current.load, (const void *)g_menuLoadReadyPacket, sizeof(current.load));
    memcpy(current.start, (const void *)g_menuStartReadyPacket, sizeof(current.start));
    memcpy(current.flags, (const void *)g_menuCarModelActiveSlots, sizeof(current.flags));
    memcpy(current.ids, (const void *)g_networkPlayerIds, sizeof(current.ids));
    memcpy(&current.local, (const void *)&g_networkLocalState, sizeof(current.local));
    current.host = g_menuNetworkHostPeerSlot;
    current.ticks = g_menuNetworkReadyRetryTicks;
    current.count = g_networkPlayerCount;
    current.last_result = g_fileErrorLine;
    if (reference && scenario == scenarios) {
        require(current.calls == 12 && current.sent == 3 && current.phases[0] == PHASE, 8);
        require(current.events[9].marker == REPLY && current.events[9].flags == 7, 9);
        require(current.flags[0] == (PHASE == 3 ? 0u : 1u), 10);
    }
    if (reference && scenario->script == SILENT)
        require(current.sent == 24 / (THRESHOLD + 1) && current.ticks == 24 % (THRESHOLD + 1), 11);
}

int main(void)
{
    uint32_t i, pass, n, value;
    DWORD old, ignore;
    unsigned char saved;
    operations.receive = receive;
    operations.send = send_packet;
    span = (unsigned char *)Game_StateDispatcher + SPAN_OFFSET;
    call_operand = word(span + 6);
    require(span[0] == 0x68 && word(span + 1) == (uint32_t)g_raceNetworkState, 12);
    require(span[5] == 0xe8 && (uint32_t)(span + 10) + call_operand == (uint32_t)BARRIER, 13);
    require(word(span + 10) == 0xa104c483u && word(span + 14) == (uint32_t)&g_raceNetworkState[2], 14);
    require(span[18] == 0x83 && span[19] == 0xf8 && span[20] == PHASE, 15);

    original = VirtualAlloc(NULL, sizeof(reference_body), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    require(original != NULL, 16);
    memcpy(original, reference_body, sizeof(reference_body));
    for (i = 0; i < sizeof(fixups) / sizeof(fixups[0]); ++i) {
        const Fixup *f = &fixups[i];
        require(word(original + f->offset) == f->initial, 17);
        value = (uint32_t)f->target + f->add;
        if (f->relative)
            value -= (uint32_t)(original + f->offset + 4);
        memcpy(original + f->offset, &value, 4);
    }
    require(VirtualProtect(original, sizeof(reference_body), PAGE_EXECUTE_READ, &ignore), 18);
    require(FlushInstructionCache(GetCurrentProcess(), original, sizeof(reference_body)), 19);
    require(VirtualProtect(span, 22, PAGE_EXECUTE_READWRITE, &old), 20);
    saved = span[21];
    span[21] = 0xc3; /* End the control before the branch into audio/timing work. */
    for (pass = 0; pass < 2; ++pass) {
        for (n = 0; n < 2 * sizeof(scenarios) / sizeof(scenarios[0]); ++n) {
            int seed = n & 1 ? 0xd5 : 0x36;
            scenario = &scenarios[n / 2];
            observe(1, seed);
            expected = current;
            observe(pass == 0, seed);
            if (memcmp(&current, &expected, sizeof(current))) {
                printf("ready mismatch %u %u\n", pass, n);
                return 181;
            }
        }
    }
    span[21] = saved;
    require(word(span + 6) == call_operand, 21);
    require(FlushInstructionCache(GetCurrentProcess(), span, 22), 22);
    require(VirtualProtect(span, 22, old, &ignore), 23);
    require(VirtualFree(original, 0, MEM_RELEASE), 24);
    printf("ready controls %u original %u\n", n, n);
    return 0;
}
