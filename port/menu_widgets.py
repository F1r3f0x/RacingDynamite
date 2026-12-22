"""Bind the reconstructed menu widget walk to native localized visual tables."""
from pathlib import Path
import re
import sys

FUNCTIONS = ('Menu_DrawPageWidgets', 'Menu_DrawWidgetElement', 'Menu_DrawPageBackground',
             'Menu_InitConfiguration')
PAGES = {0: 'confirmation', 7: 'first_key', 8: 'second_key', 9: 'game_option',
         10: 'graphics_option', 11: 'sound_option', 12: 'first_player', 13: 'second_player',
         15: 'track', 18: 'race_mode', 20: 'multiplayer', 21: 'best_time', 22: 'settings', 23: 'main'}


def tables(text):
    # Resolve the startup stores to the writable track and best-time visuals.
    # Offsets in each string pool are kept in the compiled C initializer.
    names = re.findall(r'g_menuExtraTextStorage.startup_names \+ \d+',
                       text.split('g_menuResourceTrackNames[8] = {')[1].split('};')[0])
    titles, updates = {}, {}
    for line in text.split('void *Menu_InitConfiguration(void)\n{')[1].split('/* Original uses immediate')[0].splitlines():
        title = re.search(r'titles\[(\d)\] = g_menuResourceTrackNames\[(\d)\]', line)
        if title:
            titles[f'titles[{title[1]}]'] = names[int(title[2])]
        store = re.search(r'(first|localized\[(\d)\]).controls.(\w+)_visuals\[(\d+)\]\)->(\w+) = (.*);', line)
        if store:
            lang = int(store[2])+1 if store[2] else 0
            fields = updates.setdefault((lang, store[3], int(store[4])), {})
            fields[store[5]] = titles.get(store[6], store[6])
    assert len(updates) == 6 * 42
    configs = text.split('MenuConfigurationData g_menuConfigurationData = {')[1].split('/* confirmation_visuals */')[1:]
    assert len(configs) == 6
    for lang, block in enumerate(configs):
        block = '/* confirmation_visuals */' + block
        for page, group in PAGES.items():
            def section(tag):
                return block.split('/* ' + tag + ' */', 1)[1].split('/*', 1)[0]

            visuals = section(group + '_visuals')
            rows = re.findall(r'\{(NULL, [^{}]+)\},', visuals)
            assert rows, group
            key = f'p{lang}_{page}'
            yield f'static const MenuWidgetVisual {key}_visuals[] = {{'
            for pos, row in enumerate(rows):
                values = row.split(', ')
                assert len(values) == 10
                for field, value in updates.get((lang, group, pos), {}).items():
                    values['picture x y width height options text text_x text_y font'.split().index(field)] = value
                yield '    {' + ', '.join(values) + '},'
            yield '};'
            editors = []
            if page in (7, 8, 12, 13):
                tag = group + '_editors' if page < 9 else group.split('_')[0] + '_name_editor'
                editors = re.findall(r'g_menuPersistentSettings \+ \d+, ([^}]+)\}', section(tag))
                assert len(editors) == (8 if page < 9 else 1)
            yield f'static const WidgetRow {key}[] = {{'
            items = [line.strip()[1:-2].split(', ') for line in section(group + '_items').splitlines()
                     if '.controls.' + group + '_visuals' in line]
            if page == 0:
                items = items[:2]
            assert 0 < len(items) <= 8, (group, items)
            for i, item in enumerate(items):
                start = int(item[3].split(' + ')[1]) if ' + ' in item[3] else 0
                stop = len(rows)
                if i+1 < len(items):
                    stop = int(items[i+1][3].split(' + ')[1])
                editor = 'NULL, NULL, ' + editors[i] if i < len(editors) else '0'
                yield f'    {{{key}_visuals + {start}, {stop-start}, {int(item[0] != "NULL")}, {item[1]}, {item[2]}, {{{editor}}}}},'
            yield '};'
    yield 'static const WidgetPage pages[6][25] = {'
    for lang in range(6):
        yield '    {'
        for page in PAGES:
            key = f'p{lang}_{page}'
            yield f'        [{page}] = {{{key}, sizeof({key}) / sizeof(WidgetRow)}},'
        yield '    },'
    yield '};'


def generate(source, memory):
    text = source.read_text()

    def declaration(prefix):
        start = text.index(prefix)
        return text[start:text.index(';', start) + 1] if prefix.startswith('char g_menuResource') else text[start:text.index('\n};', start)+3]

    def body(signature):
        start = text.index('{', re.search(re.escape(signature) + r'[^;{]*\{', text).start())
        return text[start+1:text.index('\n}', start)]

    yield '''#include <rd/core/gfx/menu_widgets.h>
#include "menu_audio_choice_labels.h"
#include "menu_extra_text.h"
#include "menu_key_option_labels.h"
#include <string.h>
'''
    yield declaration('MenuKeyOptionLabels g_menuKeyOptionLabels =')
    yield declaration('MenuExtraTextStorage g_menuExtraTextStorage =')
    yield from credits(text)
    yield re.search(r'MenuAudioChoiceLabels g_menuAudioChoiceLabels = .*?;', memory.read_text())[0]
    yield 'static ' + declaration('char g_menuResourceTextPool[3912] =')
    yield 'static ' + declaration('unsigned char g_menuKeyNameText[1732] =')
    yield 'static ' + declaration('unsigned char * volatile g_menuKeyNames[256] =')
    yield '''
typedef struct MenuWidgetVisual {
    const void *picture;
    int16_t x, y, width, height, options;
    const char *text;
    int16_t text_x, text_y, font;
} MenuWidgetVisual;
typedef struct MenuTransitionEditor {
    const MenuWidgetVisual *visual;
    const char *text;
    int16_t text_x, text_y, selected_font, unselected_font;
    uint8_t maximum_length, cursor;
    int16_t cursor_period, mode;
} MenuTransitionEditor;
typedef struct {
    const MenuWidgetVisual *visuals;
    int32_t slots, numeric, minimum, maximum;
    MenuTransitionEditor editor;
} WidgetRow;
typedef struct { const WidgetRow *rows; int32_t count; } WidgetPage;
'''
    yield from tables(text)
    # The Linux renderer queues the captions and draws them after the panel
    # layer. All these page records have null picture pointers. Flags and
    # vehicle previews are handled separately by Menu_DrawPageFrame.
    element = body('void Menu_DrawWidgetElement(')
    coords = element[element.index('        if (scale) {'):element.index('        if (!text) {')]
    background = text
    width = background[background.index('                    if (g_menuPageRuntime.saved_editor_mode'):].splitlines()[0]
    width = width.replace('g_menuPageRuntime.saved_editor_mode', 'input->editing').replace('g_menuEditorWidthText', '"WWW|"')
    yield '''
typedef struct {
    const RdWidgetPage *input;
    RdWidgetLayer *layer;
    const WidgetRow *row;
    int32_t value, secondary;
} Target;

static void element(Target *target, const MenuWidgetVisual *visual) {
    const RdWidgetPage *input = target->input;
    const RdWidgetPage *state = input;
    int text = 1, scale = input->scale;
    uint32_t x, y, height, center;
    if (!visual || !visual->text) return;
''' + coords.replace('screen_width', 'width').replace('screen_height', 'height').replace('center_flag', 'center') + '''
    RdWidgetCaption *caption = &target->layer->captions[target->layer->count++];
    caption->x = (int32_t)x;
    caption->y = (int32_t)y;
    caption->text = visual->text;
    caption->font = visual->font;
    const WidgetRow *row = target->row;
    int secondary = target->secondary;
    caption->secondary = secondary;
    if (secondary && row->editor.mode) {
        const char *text = row->editor.text;
        if (row->editor.mode == 3) text = (const char *)g_menuKeyNames[(uint8_t)*text];
''' + width + '''
        caption->panel_text = text;
        caption->panel_font = row->editor.selected_font;
    } else {
        const MenuWidgetVisual *primary = row->visuals;
        if (secondary) primary += 2 + 2 * (target->value - row->minimum);
        caption->panel_text = primary->text;
        caption->panel_font = primary->font;
    }
}
'''
    walk = body('int32_t Menu_DrawPageWidgets(')
    walk = walk.replace('MenuWidgetVisual label;', 'MenuWidgetVisual label = {0};')
    walk = walk.replace('volatile MenuTransitionItem *item = ITEM(PAGE()->items, i);',
                        '''WidgetRow local = page_data->rows[i];
        WidgetRow *item = &local;
        target.row = item;
        target.secondary = 0;
        target.value = input->values[i];
        if (item->numeric && (target.value < item->minimum ||
            target.value >= item->minimum + item->slots / 2 - 1)) return 0;
        if (item->editor.mode == 3) item->editor.text = (const char *)&input->keys[i];
        if (item->editor.mode == 1) item->editor.text = input->name;
        int enabled = !((input->page == 15 && i >= input->courses) ||
                        (input->page == 18 && i == 0 && !input->championship));''')
    walk = walk.replace('volatile MenuTransitionPageRecord *page;', '').replace('page = PAGE();', '')
    walk = walk.replace('uint32_t visuals, value;', 'const MenuWidgetVisual *visuals;')
    walk = walk.replace('item->enabled', 'enabled').replace('item->value', 'item->numeric')
    walk = walk.replace('value = item->numeric;', '').replace('if (value)', 'if (item->numeric)')
    walk = walk.replace('*(volatile uint32_t *)value', '(uint32_t)target.value')
    walk = walk.replace('item = ITEM(PAGE()->items, i);', 'target.secondary = 1;')
    walk = walk.replace('PAGE()->count', 'page_data->count')
    walk = walk.replace('ITEM(page->items, i)->editor', 'item->editor.mode')
    walk = walk.replace('ITEM(PAGE()->items, i)->editor', 'item->editor.mode')
    walk = walk.replace('(volatile MenuTransitionEditor *)item->editor.mode', '&item->editor')
    walk = walk.replace('STATE.selected_item', '(uint32_t)input->selected')
    walk = walk.replace('STATE.editor_length', 'length_in').replace('(volatile char *)&STATE', 'output->editor_text')
    walk = walk.replace('(uint32_t)STATE.editor_text', 'output->editor_text')
    walk = walk.replace('(uint32_t)g_menuKeyNames', '(const char *)g_menuKeyNames')
    walk = walk.replace('g_menuVehiclePreviewMode', 'input->editing').replace('g_nativeLastFrameTime', 'input->time')
    walk = walk.replace('volatile uint32_t handle = g_menuVehicleSpriteTable[i][1];', '')
    walk = re.sub(r'Menu_DrawWidgetElement\(\(const void \*\)\(visuals \+ (slot|overlay) \* sizeof\(MenuWidgetVisual\)\),\s+\(GfxSpriteHandle \*\)g_menuVehicleSpriteTable\[i\]\[0\]\);',
                  r'{ if (\1 >= (uint32_t)item->slots) return 0; element(&target, visuals + \1); }', walk)
    walk = walk.replace('Menu_DrawWidgetElement((const void *)editor->visual, (GfxSpriteHandle *)handle);',
                        'element(&target, editor->visual);').replace('Menu_DrawWidgetElement(&label, 0);', 'element(&target, &label);')
    yield '''int rd_menu_widgets(const RdWidgetPage *input, RdWidgetLayer *output) {
    if ((unsigned)input->language >= 6 || (unsigned)input->page >= 25) return 0;
    const WidgetPage *page_data = &pages[input->language][input->page <= 2 ? 0 : input->page];
    if (!page_data->count) return 0;
    Target target = {input, output, NULL, 0, 0};
    memset(output, 0, sizeof(*output));
    output->rows = page_data->count;
    output->first_y = page_data->rows[0].visuals->y;
    memcpy(output->editor_text, input->draft, sizeof(input->draft));
    const int32_t length_in = (int32_t)strlen(output->editor_text);
''' + walk + '\n}'


def credits(source):
    start = source.index('volatile MenuTextBacking g_menuTextResources = {{')
    resources = source[source.index('{{', start)+1:source.index('}};', start)+1]
    yield '''static const struct {
    const char *messages[6][50];
    const char *credit_names[18];
    int16_t credits[16][4];
} resources = ''' + resources + ';'
    start = source.index('const double g_menuTickCoefficients[21] =')
    yield 'static ' + source[start:source.index('};', start)+2]
    start = source.index('double t = g_menuTimer598.value +')
    step = source[start:source.index('                    if (!Menu_LtOrUnord(g_menuTimer598', start)]
    step = step.replace('g_menuTimer598.value', 'timer').replace('g_menuStepDeltaTime.value', 'step')
    step = step.replace('!Menu_LtOrUnord(t, c[7])', 't >= c[7]')
    yield '''
const char *rd_menu_message(int language, int index) {
    return resources.messages[language][index];
}

double rd_menu_idle(double timer, double delta, int page) {
    const double *c = g_menuTickCoefficients;
    if (page == 24 || page == 14) return timer;
    while (delta > 0) {
        double step = delta > 1.0 ? 1.0 : delta;
        delta -= step;
        ''' + step.strip().replace('                    ', '        ') + '''
    }
    return timer;
}

int rd_menu_wake(double *timer) {
    int active = *timer >= g_menuTickCoefficients[8];
    *timer = 0;
    return active;
}

int rd_menu_credits(RdCredits *out, double timer, int language, int32_t now) {
    if (timer < g_menuTickCoefficients[8]) return 0;
    int credit = (int)(timer - g_menuTickCoefficients[8]) / 168;
    // The redraw condition stops after card 15 until the timer wraps.
    if (credit > 15) credit = 15;
    const int16_t *card = resources.credits[credit];
    int title = card[0];
    out->sprite = title == -2 ? 1 : title == -3 ? 2 : 0;
    out->heading = title >= 0 ? resources.messages[language][title] : NULL;
    for (int index = 0; index < 3; ++index) {
        title = card[3-index];
        out->names[index] = title >= 0 ? resources.credit_names[title] : NULL;
    }
    out->prompt = resources.messages[language][1];
    out->bottom = now % 809 < 500 ? 199 : 191;
    return 1;
}
'''


if __name__ == '__main__':
    Path(sys.argv[3]).write_text('\n'.join(generate(Path(sys.argv[1]), Path(sys.argv[2]))))
