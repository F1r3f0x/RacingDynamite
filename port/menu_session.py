"""Route menu notifications and the network item callback through local state."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_AddNotification', 'Menu_DrawNotifications', 'Menu_ResetCarPreviewState',
             'Menu_FilterCarIndex', 'Menu_ToggleScreenModeCallback')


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
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
