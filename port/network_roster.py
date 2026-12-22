"""Use the Windows enumeration callback and stable player-slot merge on Linux."""
from pathlib import Path
import sys

FUNCTIONS = ('Network_EnumPlayersCallback', 'Network_PollPlayers')


def generate(source):
    callback = source[source.index('int32_t __stdcall Network_EnumPlayersCallback(', source.index('/* @original Network_EnumPlayersCallback')):]
    callback = callback[:callback.index('\n}') + 2].replace('__stdcall ', '')
    poll = source[source.index('int32_t Network_PollPlayers(void)\n{'):]
    clear = poll[poll.index('    g_networkEnumCount = 0;'):poll.index('    session =')]
    merge = poll[poll.index('    if (g_networkPlayerCount > 0)'):poll.index('    for (i = 0; i < g_networkPlayerCount; ++i)')]
    return '''#include <rd/core/hal/roster.h>
#include <string.h>
typedef struct { const char *short_name; } NetworkPlayerNameDesc;
typedef RdPeerRecord NetworkPlayerRecord;
#define g_networkEnumCount roster->enumerated
#define g_networkEnumActive roster->seen
#define g_networkEnumPlayerIds roster->incoming
#define g_networkEnumRecords roster->entries
#define g_networkPlayerCount roster->count
#define g_networkPlayerIds roster->ids
#define g_networkPlayerActive roster->active
#define g_networkPlayerRecords roster->records
#define g_networkPlayerLimitReached roster->full
static ''' + callback.replace('    (void)context;', '    RdRoster *roster = context;') + '''

int rd_poll_roster(RdRoster *roster, const uint32_t *ids, int count) {
    struct { int32_t remaining; } work;
    volatile NetworkPlayerRecord *record;
    volatile uint32_t *next_id;
    volatile int32_t *next_active;
    NetworkPlayerRecord *next_record;
    int32_t i, j, remaining;
    uint32_t id;
    // Bound the entire merge before entering the original append loop.
    if (count < 0 || count > 7 || roster->count < 0 || roster->count > 7) return 3250;
    roster->full = 0;
''' + clear + '''
    // Game names travel separately in the lobby packets.
    const NetworkPlayerNameDesc name = {""};
    for (i = 0; i < count; ++i)
        Network_EnumPlayersCallback(ids[i], 0, &name, 0, roster);
''' + merge + '''
    return 1;
}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
