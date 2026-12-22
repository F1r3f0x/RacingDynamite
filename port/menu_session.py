"""Bind menu callbacks, lobby messages and race transitions to per-engine state."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_AddNotification', 'Menu_DrawNotifications', 'Menu_ResetCarPreviewState',
             'Menu_FilterCarIndex', 'Menu_ToggleScreenModeCallback',
             'Menu_NetworkLobbyTick', 'Menu_SyncMultiplayerTransition')


def exchange(text, body):
    packets = text[text.index('typedef struct MenuLobbySettingsPacket'):text.index('/* This is the observed1024-byte')]
    work = text[text.index('typedef struct MenuLobbyWork'):text.index('typedef char MenuLobbyWorkLayout')]
    lobby = body('int32_t Menu_NetworkLobbyTick(volatile uint32_t *state,\n')
    sync = body('void Menu_SyncMultiplayerTransition(')
    # The original sends partly initialized stack slots. Keep the layout
    # and zero private tails. Use aligned copies for the packed driver flags.
    lobby = lobby.replace('MenuLobbyWork work;', 'MenuLobbyWork work = {0};')
    lobby = lobby.replace('work.flags = &settings->player1_driver_type;', 'work.flags = flags;')
    sync = sync.replace('(&settings->player1_driver_type)[car]', 'flags[car]')
    sync = sync.replace('} message;', '} message = {0};')
    lobby = lobby.replace('(const char *)settings->player1_custom_name + 15 * i',
                          '(const char *)settings + offsetof(MenuPersistentSettings, player1_custom_name) + 15 * i')
    lobby = lobby.replace('(char *)settings->driver_names[0]', '(char *)&settings->driver_names')
    sync = sync.replace('(char *)settings->player1_custom_name + 15 * car',
                        '(char *)settings + offsetof(MenuPersistentSettings, player1_custom_name) + 15 * car')
    lobby = lobby.replace('sprintf(', 'copy_label(').replace(' g_logStringFormat,', '')
    sync = sync.replace('sprintf(', 'copy_label(').replace(' g_logStringFormat,', '')
    return '''
#include <menu_settings.h>
''' + packets + work + '''
static void copy_label(char *dst, const char *src) {
    int i = 0;
    while (i < 14 && src[i]) { dst[i] = src[i]; ++i; }
    dst[i] = 0;
}

static int receive_packet(RdMenuSession *session, const RdLobbyOps *ops, void *context,
                          int32_t *sender, uint32_t *packet, uint32_t *size, int any) {
    int32_t peer = any ? -1 : *sender;
    uint32_t bytes = ops->receive(context, &peer, packet, *size);
    if (bytes < 4 || bytes > *size || peer < 0 || peer >= session->peers ||
        (!any && peer != *sender)) return 0;
    *sender = peer;
    *size = bytes;
    switch (packet[0]) {
    case 1: return bytes == 8 && packet[1] > 0 && packet[1] < 8;
    case 7: return bytes == 27 && packet[1] < 11 && packet[2] <= 2;
    case 8: return bytes == 4;
    case 6:
        if (bytes != sizeof(MenuLobbySettingsPacket) || packet[1] >= 7 || packet[2] > 3 ||
            packet[3] > 1 || packet[4] > 3 || packet[5] < 1 || packet[5] > 8 ||
            packet[6] > 7 || (uint32_t)session->selected >= packet[5]) return 0;
        for (uint32_t i = 0; i < packet[5]; ++i)
            if (packet[7+i] > 2 || packet[15+i] >= 11 || packet[23+i] >= 8) return 0;
        return 1;
    default: return 0;
    }
}

#undef g_menuNetworkLobbyTickCounter
#undef g_menuNetworkHostPeerSlot
#undef g_menuSelectedCarPreviewIndex
#define g_menuNetworkLobbyTickCounter session->ticks
#define g_menuNetworkHostPeerSlot session->host
#define g_menuSelectedCarPreviewIndex session->selected
#define g_menuNetworkSessionPlayerCount session->racers
#define g_networkPlayerCount session->peers
#define g_networkPlayerActive session->connected
#define Menu_FilterCarIndex(i) rd_preview_peer(session, i)
#define Network_PollPlayers() session->peers = poll_slots(session, ops, context)
#define Network_Send(peer, data, size) ops->send(context, peer, data, size)
#define Network_Receive(peer, data, size, any) receive_packet(session, ops, context, peer, data, size, any)

static int poll_slots(RdMenuSession *session, const RdLobbyOps *ops, void *context) {
    int count = ops->poll(context, session->connected);
    return count >= 0 && count <= 7 ? count : 0;
}

static int tick(uint32_t *state, MenuPersistentSettings *settings, int32_t *flags,
                RdMenuSession *session, const RdLobbyOps *ops, void *context,
                uint32_t g_menuLobbyPacket[256])
''' + lobby.replace('sizeof(g_menuLobbyPacket)', '1024') + '''
static void transition(uint32_t *state, MenuPersistentSettings *settings, int32_t *flags,
                       RdMenuSession *session, const RdLobbyOps *ops, void *context,
                       uint32_t g_menuNetworkPacketBuffer[256])
''' + sync.replace('sizeof(g_menuNetworkPacketBuffer)', '1024') + '''
int rd_menu_exchange(RdMenuSession *session, uint8_t image[1431], int sync,
                     const RdLobbyOps *ops, void *context) {
    MenuPersistentSettings settings;
    int32_t flags[8];
    uint32_t packet[256] = {0};
    uint32_t state[] = {session->mode, 0, session->stage, session->ready};
    if (session->peers < 0 || session->peers > 7) return 0;
    memcpy(&settings, image, sizeof settings);
    memcpy(flags, image + offsetof(MenuPersistentSettings, player1_driver_type), sizeof flags);
    int changed = 0;
    if (sync) transition(state, &settings, flags, session, ops, context, packet);
    else changed = tick(state, &settings, flags, session, ops, context, packet);
    session->stage = state[2];
    session->ready = state[3];
    memcpy(image, &settings, sizeof settings);
    memcpy(image + offsetof(MenuPersistentSettings, player1_driver_type), flags, sizeof flags);
    return changed;
}
'''


def generate(source):
    text = source.read_text()

    def body(signature):
        start = text.index('{', text.index(signature))
        return text[start:text.index('\n}', start) + 2]

    callback = body('void Menu_ToggleScreenModeCallback(')
    # The original leaves and restores fullscreen around a Win32 modal
    # dialog. No window or device teardown is needed for a native menu.
    begin = callback.index('        g_nativeIsChangingDisplayMode = 1;')
    end = callback.index('        if (g_multiplayerMode')
    callback = callback[:begin] + '        g_multiplayerMode = ops->setup(context);\n' + callback[end:]
    callback = callback.replace('    (void)item;', '')
    callback = callback.replace('Network_CloseSession();', 'ops->close(context);\n    g_multiplayerMode = 0;')
    callback = callback.replace('Network_PollPlayers();', 'ops->poll(context);')
    begin = callback.index('        g_menuSkipInitPresentation = 1;')
    callback = callback[:begin] + '''        rd_preview_reset(state);
    }
    return g_menuSettingsControl[1];
}'''
    # Keep byte-stride traversal within the whole text buffer.
    notices = body('void Menu_DrawNotifications(').replace('text = g_menuNotificationTexts[0];',
                                                           'text = (char *)&g_menuNotificationTexts;')
    return f'''#include <rd/core/input/menu_session.h>
#include <string.h>

#define g_menuNotificationTimeouts queue->timeout
#define g_menuNotificationTexts queue->text
#define Font_DrawText(text,font,x,y) draw(context, text, font, x, y)
static void insert(RdMenuNotices *queue, const char *text, double timeout)
{body('void Menu_AddNotification(')}

int rd_menu_notify(RdMenuNotices *queue, const char *text, double timeout) {{
    if (!text || strlen(text) >= sizeof(queue->text[0])) return 0;
    insert(queue, text, timeout);
    return 1;
}}

void rd_menu_notices(RdMenuNotices *queue, double g_menuDeltaTime, int font, RdNoticeDraw draw, void *context)
{notices.replace('g_SystemFonts[0]', 'font')}

#define g_menuCarModelActiveSlots state->active
#define g_menuNetworkLobbyTickCounter state->ticks
#define g_menuNetworkReadyRetryTicks state->retry
#define g_menuNetworkHostPeerSlot state->host
#define g_menuSelectedCarPreviewIndex state->selected
void rd_preview_reset(RdMenuSession *state)
{body('void Menu_ResetCarPreviewState(void *unused)').replace('    (void)unused;', '')}

int32_t rd_preview_peer(const RdMenuSession *state, int32_t val)
{body('int32_t Menu_FilterCarIndex(int32_t val)')}

#define g_multiplayerMode state->mode
#define g_menuPendingMultiplayerSelection state->pending
#define g_menuLobbyStage state->stage
int rd_menu_session(RdMenuSession *state, uint8_t event, const RdSessionOps *ops, void *context)
{{
    uint8_t g_menuSettingsControl[2] = {{0}};
{callback[1:]}
''' + exchange(text, body)


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
