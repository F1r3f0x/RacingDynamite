"""Adapt the original packed defaults and reset callbacks to per-engine storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Menu_InitDefaultSettings', 'Menu_RestoreSettingsCallback', 'Menu_ResetGhostsCallback',
             'Menu_ApplySettings', 'Menu_DrawPageFrame', 'Menu_InitConfiguration')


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
    # Each native page supplies its selected index without a PE32 pointer.
    apply = body('Menu_ApplySettings').replace('g_menuItemPointers[i]->selected_index', 'choices[i]')
    apply = apply.replace('*(volatile uint32_t *)destination = 1;',
                          'memcpy((void *)destination, &one, sizeof(one));')
    apply = apply.replace('strcpy(dst, src);', 'copy_driver(dst, src);')
    apply = apply.replace('((const volatile int32_t *)g_menuLobbyState)[0]', 'lobby')
    first = text.index('const char *g_defaultDriverNames[11] =')
    tags = text[first:text.index('};', first)+2]
    start = text.index('    if (g_menuPersistentSettings.player1_custom_name[0] == 0)', text.index('void Menu_DrawPageFrame(void)'))
    names = text[start:text.index('    page = g_menuPageRuntime.saved_current_page;', start)]
    names = names.replace('g_menuPersistentSettings.player1_custom_name', 'first_name')
    names = names.replace('g_menuPersistentSettings.driver_names[0]', 'second_driver')
    start = text.index('    value = (int32_t)(3u - (uint32_t)g_menuInverseLapCount);', text.index('void *Menu_InitConfiguration(void)'))
    restore_fields = text[start:text.index('    for (language = 0;', start)]
    first = text.index('typedef struct MenuGhostFilenames')
    last = text.index('#pragma data_seg()', first)
    files = '\n'.join(line for line in text[first:last].splitlines() if not line.startswith('#pragma'))
    files = files.replace('MenuGhostFilenames g_menuGhostFilenames', 'static const MenuGhostFilenames g_menuGhostFilenames')
    return f'''#include <rd/core/input/menu_reset.h>
#include <menu_settings.h>
#include <menu_extra_text.h>
#include <string.h>

{checks}
#define g_menuPersistentSettings (*state)
static const uint32_t one = 1;
static {tags}

void rd_menu_prepare_names(char first_name[15], char second_driver[15])
{{
{names.rstrip()}
}}

// Match strcpy through the first NUL while confining malformed profile
// strings to the original 15-byte slot. Preserve the untouched tail.
static void copy_driver(char *dst, const char *src)
{{
    for (int i = 0; i < 15; ++i) {{
        dst[i] = src[i];
        if (!src[i]) break;
    }}
}}

static void apply_settings(MenuPersistentSettings *state, const int32_t choices[25],
                           const int32_t g_carIndexMap[11], int32_t lobby)
{apply}

void rd_menu_apply(uint8_t image[1431], const int32_t choices[25], const int32_t cars[11], int32_t lobby)
{{
    MenuPersistentSettings settings;
    memcpy(&settings, image, sizeof settings);
    apply_settings(&settings, choices, cars, lobby);
    memcpy(image, &settings, sizeof settings);
}}

static void restore_fields(MenuPersistentSettings *state)
{{
    int32_t value, choice, limit;
{restore_fields.rstrip()}
}}

void rd_menu_load_fields(uint8_t image[1431])
{{
    MenuPersistentSettings settings;
    memcpy(&settings, image, sizeof settings);
    restore_fields(&settings);
    memcpy(image, &settings, sizeof settings);
}}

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
