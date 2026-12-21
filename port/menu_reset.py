"""Adapt the original packed defaults and reset callbacks to per-engine storage."""
from pathlib import Path
import sys


def generate(source):
    text = source.read_text()

    def body(name):
        start = text.index('void ' + name + '(')
        return text[text.index('{', start):text.index('\n}', start) + 2]

    defaults = body('Menu_InitDefaultSettings')
    # Place the Windows layout checks at file scope to retain compile-time checks.
    checks = '\n'.join(line.strip() for line in defaults.splitlines() if 'typedef char Defaults' in line)
    defaults = '\n'.join(line for line in defaults.splitlines() if 'typedef char Defaults' not in line)
    # The second REP span starts at offset 0x163. Use an unaligned-safe
    # four-byte copy, retaining the source's counts and byte strides.
    defaults = defaults.replace('*(volatile uint32_t *)destination = 1;',
                                'memcpy((void *)destination, &one, sizeof(one));')
    first = text.index('typedef struct MenuGhostFilenames')
    last = text.index('#pragma data_seg()', first)
    files = '\n'.join(line for line in text[first:last].splitlines() if not line.startswith('#pragma'))
    files = files.replace('MenuGhostFilenames g_menuGhostFilenames', 'static const MenuGhostFilenames g_menuGhostFilenames')
    return f'''#include <rd/core/input/menu_reset.h>
#include <menu_settings.h>
#include <string.h>

{checks}
#define g_menuPersistentSettings (*state)
static const uint32_t one = 1;
static void init_defaults(MenuPersistentSettings *state)
{defaults}

void rd_menu_defaults(uint8_t image[1431])
{{
    MenuPersistentSettings settings;
    memcpy(&settings, image, sizeof settings);
    init_defaults(&settings);
    memcpy(image, &settings, sizeof settings);
}}

#define Menu_InitDefaultSettings() init_defaults(state)
static void restore(MenuPersistentSettings *state, uint8_t *g_menuSettingsControl, void *item, uint8_t event)
{body('Menu_RestoreSettingsCallback')}

uint8_t rd_menu_restore(uint8_t image[1431], uint8_t event)
{{
    MenuPersistentSettings settings;
    uint8_t control[2] = {{0}};
    memcpy(&settings, image, sizeof settings);
    restore(&settings, control, NULL, event);
    memcpy(image, &settings, sizeof settings);
    return control[1];
}}

{files}

// Translate the fixed retail names to course slots. Only the backend
// resolves files under the selected profile directory.
static const char *const paths[7] = {{
    g_menuGhostFilenames.moosejaw, g_menuGhostFilenames.goldrush,
    g_menuGhostFilenames.snakeisl, g_menuGhostFilenames.lostruin,
    g_menuGhostFilenames.yodelpea, g_menuGhostFilenames.capethor,
    g_menuGhostFilenames.tokyobul
}};

const char *rd_ghost_filename(unsigned track)
{{
    return paths[track] + 7;  // skip the DOS directory prefix
}}

#define File_Delete(path) do {{ for (unsigned i = 0; i < 7; ++i) if (paths[i] == (path)) tracks[count++] = i; }} while (0)
static void reset_ghosts(uint8_t *tracks, uint8_t *g_menuSettingsControl, void *item, uint8_t event)
{body('Menu_ResetGhostsCallback').replace('(void)item;', '(void)item; unsigned count = 0;')}

uint8_t rd_menu_reset_ghosts(uint8_t tracks[7], uint8_t event)
{{
    uint8_t control[2] = {{0}};
    reset_ghosts(tracks, control, NULL, event);
    return control[1];
}}
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1])))
