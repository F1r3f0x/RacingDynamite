"""Run both original multiplayer readiness routines with per-session transport callbacks."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_WaitForLoadReady', 'Menu_WaitForStartReady', 'Game_StateDispatcher')


def generate(menu, dispatcher):
    text = menu.read_text()
    start = text.index('static __inline int32_t Menu_CollectReadyPeers(')
    last = text.index('void Menu_WaitForStartReady(', start)
    barriers = text[start:text.index('\n}', last)+2]
    for name in ('Menu_CollectReadyPeers', 'Menu_CheckReadyReply'):
        barriers = barriers.replace(name+'(', name+'(link, ')
        barriers = barriers.replace(name+'(link, volatile', name+'(ReadyLink *link, volatile')
    for name in FUNCTIONS[:2]:
        barriers = barriers.replace('void '+name+'(', 'static void '+name+'(ReadyLink *link, ')
    source = dispatcher.read_text()
    start = source.index('    if (g_raceActivePhase == 2) {')
    labels = re.findall(r'sprintf\(scratch.message, ("[^"]*")\);', source[start:source.index('Menu_WaitForLoadReady(', start)])
    assert len(labels) == 6
    values = source.split('g_stateDispatcherNumeric = {', 1)[1].split('};', 1)[0]
    y, x = values.split(', ')[-2:]
    return '''#include <rd/core/input/menu_session.h>
#include <string.h>

typedef struct {
    RdMenuSession *session;
    const RdLobbyOps *ops;
    void *context;
    uint32_t packet[256];
} ReadyLink;

static int receive_ready(ReadyLink *link, int32_t *peer, void *data, uint32_t *size) {
    *size = link->ops->receive(link->context, peer, data, *size);
    if (!*size || *size > sizeof(link->packet)) return 0;
    // Drain unrelated messages without treating their first word as a signal.
    if (*size != 4 || *peer < 0 || *peer >= link->session->peers)
        link->packet[0] = 0;
    return 1;
}

#define Network_Send(peer, data, size) link->ops->send(link->context, peer, data, size)
#define Network_Receive(peer, data, size, any) receive_ready(link, peer, data, size)
#define g_networkPlayerCount link->session->peers
#define g_networkPlayerActive link->session->connected
#define g_menuCarModelActiveSlots link->session->active
#define g_menuNetworkHostPeerSlot link->session->host
#define g_menuNetworkReadyRetryTicks link->session->retry
#define g_menuLoadReadyPacket link->packet
#define g_menuStartReadyPacket link->packet
''' + barriers + '''

void rd_menu_ready(RdMenuSession *session, const RdLobbyOps *ops, void *context) {
    if (session->peers < 0 || session->peers > 7) return;
    ReadyLink link = {session, ops, context, {0}};
    int32_t state[] = {session->mode, 0, session->stage};
    if (state[2] == 2) Menu_WaitForLoadReady(&link, state);
    else if (state[2] == 3) Menu_WaitForStartReady(&link, state);
    session->stage = state[2];
}

const char *rd_waiting_label(unsigned language, int width, int height, int *x, int *y) {
    static const char *const labels[] = {''' + ', '.join(labels) + '''};
    *x = (int)(width * ''' + x + ''');
    *y = (int)(height * ''' + y + ''');
    return labels[language < 6 ? language : 0];
}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text(generate(Path(sys.argv[1]), Path(sys.argv[2])))
