"""Compile the original packet and event handlers with per-world storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_SendRaceState', 'Menu_ReceiveRaceState', 'Game_ProcessNetworkHostEvents')


def generate(header, menu, platform):
    types = header[header.index('#pragma pack(push, 1)\ntypedef union MenuSyncFlag'):]
    types = types[:types.index('#pragma pack(pop)')+len('#pragma pack(pop)')]
    routines = menu[menu.index('void Menu_ReceiveRaceState('):menu.index('extern volatile uint32_t g_menuLoadReadyPacket', menu.index('void Menu_SendRaceState('))]
    routines = routines.replace('extern volatile MenuRaceStatePacket g_menuOutgoingRacePacket;', '')
    for name in FUNCTIONS[:2]:
        routines = routines.replace('void '+name+'(', 'static void '+name+'(Link *link, ')
    messages = platform[platform.index('char g_networkEventMessages[6]'):]
    messages = messages[:messages.index('};')+2]
    events = platform[platform.index('void Game_ProcessNetworkHostEvents(void)\n{'):]
    events = events[:events.index('\n}')+2].replace('void Game_ProcessNetworkHostEvents(void)',
                                                    'static void process_events(Link *link)')
    return '''#include <rd/core/input/menu_session.h>
#include <stdio.h>
#include <string.h>
''' + types + '''
typedef struct {
    RdRacePackets *state;
    const RdMenuSession *session;
    const RdLobbyOps *ops;
    void *transport;
    MenuRaceReceiveBuffer incoming;
    volatile MenuRaceStatePacket *current;
    RdRaceNotice notice;
    void *world;
    uint8_t *racers;
} Link;

#define g_networkPlayerCount link->session->peers
#define g_networkPlayerActive link->session->connected
#define g_menuNetworkHostPeerSlot link->session->host
#define g_menuSelectedCarPreviewIndex link->session->selected
#define g_menuNetworkSessionPlayerCount link->state->count
#define g_gameNetworkEventCode link->state->event
#define g_gameQuittingPlayerIndex link->state->quitting
#define g_menuIncomingRaceBuffer link->incoming
#define g_menuIncomingRacePacket link->current
#define g_menuOutgoingRacePacket (*(MenuRaceStatePacket *)link->state->outgoing)
#define Menu_FilterCarIndex(i) rd_preview_peer(link->session, i)
#define Network_Send(peer, data, size) link->ops->send(link->transport, peer, data, size)
#define Network_Receive(peer, data, size, any) receive_packet(link, peer, data, size)

static int receive_packet(Link *link, int32_t *peer, void *data, uint32_t *size) {
    *size = link->ops->receive(link->transport, peer, data, *size);
    if (!*size || *size > sizeof(link->incoming)) return 0;
    if (*size != sizeof(MenuRaceStatePacket) || *peer < 0 || *peer >= g_networkPlayerCount)
        link->incoming.packet.type = 0;
    return 1;
}
''' + routines + '''
#define g_gameHostQuitFlag link->state->host_quit
#define g_gameHostRestartFlag link->state->host_restart
#define g_gamePlayerQuitFlags link->state->quit
#define g_pGamePlayers (&link->state->players[0][0])
#define g_pGameRacerStates link->racers
#define g_gameSavedSettings (*link->state)
#define Race_AddNotification(...) link->notice(link->world, __VA_ARGS__)
static const ''' + messages + '\n' + events + '''

static void deliver(Link *link) {
    if (!link->notice || link->state->menu_setting_difficulty >= 6) return;
    if (g_gameNetworkEventCode == 102 &&
        (uint32_t)g_gameQuittingPlayerIndex >= (uint32_t)g_menuNetworkSessionPlayerCount) return;
    if (g_gameNetworkEventCode) process_events(link);
}

void rd_race_packets(RdRacePackets *state, const RdMenuSession *session,
    const RdLobbyOps *ops, void *transport, uint8_t *racers, uint8_t *cameras,
    double elapsed, RdRaceNotice notice, void *world) {
    if (session->peers < 0 || session->peers > 7 || state->count < 1 || state->count > 8) return;
    Link storage = {.state=state, .session=session, .ops=ops, .transport=transport,
                    .notice=notice, .world=world, .racers=racers};
    int32_t mode = session->mode;
    deliver(&storage);
    Menu_SendRaceState(&storage, &mode, racers, cameras);
    Menu_ReceiveRaceState(&storage, &mode, racers, cameras, elapsed);
    deliver(&storage);
}
'''


if __name__ == '__main__':
    Path(sys.argv[4]).write_text(generate(*(Path(p).read_text() for p in sys.argv[1:4])))
