"""Bind the reconstructed menu widget walk to native localized visual tables."""
from pathlib import Path
from textwrap import dedent, indent
import re
import sys

FUNCTIONS = ('Menu_TickStub', 'Menu_DrawPageWidgets', 'Menu_DrawWidgetElement', 'Menu_DrawPageBackground',
             'Menu_InitConfiguration', 'Menu_Tick', 'Menu_DrawPageFrame',
             'Menu_DrawSprite', 'Menu_DrawSpriteAlt', 'Menu_DrawSpriteTransformed', 'Menu_UpdateCheatCodes', 'Menu_ProcessPageKey')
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
                assert values[0] == 'NULL', (key, pos)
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
        for page in range(25):
            if page in PAGES:
                key = f'p{lang}_{page}'
                yield f'        {{{key}, sizeof({key}) / sizeof(WidgetRow)}},'
            else:
                yield '        {NULL, 0},'
        yield '    },'
    yield '};'


def unlocks(poll, key, frame):
    # The track refresh flag also applies during an active preview animation.
    poll = poll.replace('Input_MatchCheatCode(', 'match(context, ')
    poll = re.sub(r'Menu_PlaySound\(0, (.*?), (.*?), 0x55F0\)', r'play(context, \1, \2)', poll)
    poll = poll.replace('g_menuPageRedrawRequired', 'limits->redraw')
    poll = poll.replace('g_menuTrackPreviewDirty', 'limits->preview_dirty')
    poll = poll.replace('g_menuAvailableCarCount', 'limits->count')
    excluded = re.search(r'const int8_t excluded_cars.*?;', key)[0]
    start = key.index('            count = 0;\n            excluded =')
    cars = key[start:key.index('            if (g_menuLoadSettingsFlag)', start)]
    # Valid saved tiers only index the four exclusions. Do not port VC stack reads.
    cars = cars[:cars.index('                    if (match < 4)')] + '''
                    excluded_car = excluded_cars[match];
''' + cars[cars.index('                    if (excluded_car == car)'):]
    cars = re.sub(r'page = KEY_PAGE\(([45])\);', r'page = \1 - 4;', cars)
    cars = cars.replace('KEY_ITEM(page, 0)->maximum', 'maximum[page]')
    cars = cars.replace('KEY_ITEM(KEY_PAGE(5), 0)->maximum', 'maximum[1]')
    start = frame.index('        item = g_menuItemPointers[6];\n        ((volatile FrameWidget *)item->sub_data)[5]')
    tracks = frame[start:frame.index('        g_menuTrackPreviewDirty = 0;', start)]
    tracks = re.sub(r' +item = g_menuItemPointers\[\d+\];\n', '', tracks)
    tracks = tracks.replace('((volatile FrameWidget *)item->sub_data)', 'tracks')
    tracks = tracks.replace('((volatile int32_t *)item->sub_data)[2]', 'limit')
    return '''
typedef struct { int32_t sub_data[3]; } MenuItem;
void rd_menu_codes(RdMenuLimits *limits, uint32_t g_gameStateArray[7], int32_t g_carIndexMap[11],
                   void *context, int (*match)(void *, const char *), void (*play)(void *, int, int)) {
    MenuItem a = {{0, 0, limits->maximum[0]}}, b = {{0, 0, limits->maximum[1]}};
    MenuItem options = {{0, 0, limits->limit}};
    MenuItem *g_menuItemPointers[16] = {NULL, NULL, NULL, NULL, &a, &b, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &options};
''' + poll + '''
    limits->limit = options.sub_data[2];
    limits->maximum[0] = a.sub_data[2];
    limits->maximum[1] = b.sub_data[2];
}

int rd_menu_cars(uint32_t g_menuSettingPlayerCount, uint32_t g_menuSettingPlayerMode,
                 int32_t g_carIndexMap[11], int32_t g_playerSelectedCar[2]) {
    ''' + excluded + '''
    int32_t count, excluded, car, value, match, excluded_car, own, page, maximum[2], g_menuAvailableCarCount;
    if (g_menuSettingPlayerCount >= 4) {
        g_menuSettingPlayerCount = 4;
        g_menuSettingPlayerMode = 0;
    }
''' + indent(dedent(cars), '    ') + '''
    return g_menuAvailableCarCount;
}

int rd_menu_courses(int32_t limit) {
    struct { int enabled; } tracks[7];
    int count;
    if (limit < 0) return 0;
''' + indent(dedent(tracks), '    ') + '''
    return 5 + tracks[5].enabled + tracks[6].enabled;
}
'''


def motion(source):
    def section(begin, end):
        start = source.index(begin)
        return source[start:source.index(end, start)]

    timers = section('            if (g_menuCarSelectAnimTimer > 0)', '            if (*(const int32_t *)(settings + 0xfb)')
    timers += section('            if (g_menuKeyConflictTimer != 0) {', '            if (g_menuExitRequested')
    keys = section('    if (current == page && (magnitude == 1 || magnitude == 2))', '    for (own = 13;')
    keys += section('    if ((current == KEY_PAGE(4) || current == KEY_PAGE(5))', '    return 0;')
    keys = keys.replace('current == page', 'current == 15').replace('KEY_PAGE(4)', '17').replace('KEY_PAGE(5)', '16')
    keys = keys.replace('Menu_ReadKeyDelay()', '(double)state->track').replace('Gfx_SetViewDistance(400)', 'rd_set_view_distance(delay, 400)')
    timers = timers.replace('g_menuPageRuntime.saved_current_page', 'current')
    for slot, page in [(4, 17), (5, 16), (6, 15)]:
        timers = timers.replace(f'(uint32_t)g_menuItemPointers[{slot}]', str(page))
    enter = section('                item = g_menuItemPointers[0];\n                if (item->selected_index == 1)', '\n            }')
    enter = enter.replace('                item = g_menuItemPointers[0];', '').replace('                    item = g_menuItemPointers[2];', '')
    enter = enter.replace('item->selected_index == 1', 'main_choice == 1').replace('item->selected_index == 0', 'multiplayer_choice == 0')
    stub = section('void Menu_TickStub(void) {', '\n\n')
    threshold = section('const volatile double g_menuPageKeyDelayLimit =', ';')
    result = '''
#include <rd/core/gfx/menu_preview.h>
static ''' + stub + '''
static ''' + threshold + ''';
#define Menu_LtOrUnord(a,b) (!((a) >= (b)))
#define Menu_LeOrUnord(a,b) (!((a) > (b)))
void rd_menu_motion_step(RdMenuMotion *state, int current, double delta) {
    const double *c = g_menuTickCoefficients;
    for (int step = 0; step <= (int)delta; ++step) {
        Menu_TickStub();
''' + indent(dedent(timers), '        ') + '''
    }
}
#undef Menu_LtOrUnord
#undef Menu_LeOrUnord

void rd_menu_motion_key(RdMenuMotion *state, int current, int action, int32_t *delay) {
    int magnitude = action < 0 ? -action : action;
''' + keys + '''
}

void rd_menu_motion_enter(RdMenuMotion *state, int page, int main_choice, int multiplayer_choice) {
    if (page == 15) {
''' + indent(dedent(enter), '        ') + '''
    } else if (page == 16) {
        g_menuTwoPlayerPageTimer = 1;
    }
}
'''
    for name, field in [('CarSelectAnimTimer', 'car'), ('CarSlideDirection', 'direction'),
                        ('SinglePlayerPageTimer', 'single'), ('TwoPlayerPageTimer', 'dual'),
                        ('TrackPreviewAnimTimer', 'track'), ('KeyConflictTimer', 'conflict'),
                        ('TrackPreviewDirty', 'track_dirty'), ('CarBannerDirty', 'car_dirty'),
                        ('PageRedrawRequired', 'redraw')]:
        result = result.replace('g_menu' + name, 'state->' + field)

    offsets = section('uint32_t g_menuTrackPixelOffsets[8] =', ';')
    car = section('            g_menuSpriteDesc.width = 186;', '            selected = item->selected_index;')
    car += section('            offset = (uint32_t)value * 11346u;', '            handle = g_menuCarBannerSpriteHandle;')
    track = section('        g_menuSpriteDesc.height = 99;', '        selected = item->selected_index;')
    track += section('        pixels = ((const volatile uint32_t *)g_menuTrackPixelOffsets)', '        g_menuSpriteDesc.pixels =')
    track = re.sub(r'^        (?:item|picture) = .*?;\n', '', track, flags=re.M)
    image = '''
static const ''' + offsets + ''';
RdMenuImage rd_menu_image(int track, int selected) {
    RdMenuImage out = {0};
    if (track) {
        if ((unsigned)selected >= 7) return out;
''' + track.replace('pixels =', 'out.offset =') + '''
    } else {
        if ((unsigned)selected >= 11) return out;
''' + indent(dedent(car), '        ').replace('offset = (uint32_t)value', 'out.offset = (uint32_t)selected') + '''
    }
    return out;
}
'''
    return result + image.replace('g_menuSpriteDesc.', 'out.').replace('field_18', 'origin_x').replace('field_1c', 'origin_y')


def generate(source, memory):
    text = source.read_text()

    def declaration(prefix):
        start = text.index(prefix)
        return text[start:text.index(';', start) + 1] if prefix.startswith('char g_menuResource') else text[start:text.index('\n};', start)+3]

    def body(signature):
        start = text.index('{', re.search(re.escape(signature) + r'[^;{]*\{', text).start())
        return text[start+1:text.index('\n}', start)]

    yield '''#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/math/x87_trig.h>
#include "menu_audio_choice_labels.h"
#include "menu_extra_text.h"
#include "menu_key_option_labels.h"
#include <string.h>
'''
    yield declaration('MenuKeyOptionLabels g_menuKeyOptionLabels =')
    yield declaration('MenuExtraTextStorage g_menuExtraTextStorage =')
    yield 'static ' + declaration('char * volatile g_menuResourceTrackNames[8] =')
    layout = text.split('    positions[0] = 0;\n    positions[1] = 0;', 1)[1]
    assignments = re.findall(r'positions\[(\d+)\] = (-?\d+);', layout)[:70]
    assert [int(i) for i, _ in assignments] == list(range(2, 72))
    yield '''const char *rd_lobby_track(unsigned track) {
    return track < 7 ? g_menuResourceTrackNames[track] : "";
}
void rd_lobby_position(int count, int slot, int *x, int *y) {
    static const int offsets[] = {0, 0, ''' + ', '.join(v for _, v in assignments) + '''};
    if (count >= 1 && count <= 6 && slot >= 0 && slot < count) {
        int index = 12 * (count - 1) + slot * 2;
        *x = 160 + offsets[index];
        *y = 105 + offsets[index + 1];
    } else {
        // The original table ends at six cars. Keep additional peers visible.
        *x = 70 + 60 * (slot % 4);
        *y = slot < 4 ? 75 : 135;
    }
}'''
    yield 'static ' + declaration('char *g_menuCheatStrings[7] =')
    yield unlocks(body('void Menu_UpdateCheatCodes(void)'), body('int32_t Menu_ProcessPageKey('),
                  text.split('void Menu_DrawPageFrame(void)\n{', 1)[1])
    for table in ('Keys', 'AcceptedKeys'):
        yield 'static const ' + declaration('uint8_t g_menuResource' + table + '[256] =')
    yield 'static const ' + re.search(r'uint8_t g_menuResourceKeyRestore[^;]+;', text)[0]
    key_start = text.index('    keys[14] = 0;')
    key_mode = text[key_start:text.index('    if (g_menuPersistentSettings.player1_custom_name', key_start)]
    begin = text.index('    if ((uint32_t)(uintptr_t)g_menuItemPointers[5] == page)', key_start)
    keys = text[begin:text.index('    page = g_menuPageRuntime.saved_current_page;', begin)]
    keys = keys.replace('(uint32_t)(uintptr_t)g_menuItemPointers[5]', '16')
    keys = keys.replace('g_menuPersistentSettings.key_bindings[', 'bindings[-8 + ')
    yield '''void rd_menu_actions(uint8_t keys[256], int page, int editing, const uint8_t bindings[8]) {
    int key, index;
    memcpy(keys, g_menuResourceKeys, 256);
''' + key_mode + keys + '}'
    # Use profile bytes in place of the two pages' editor pointers.
    start = text.index('            for (index = 0; index < count; index++)', text.index('for (own = 13; own <= 14; own++)'))
    loop = text[start:text.index('\n        }', start)]
    loop = re.sub(r'item = KEY_ITEM\(KEY_PAGE\((own|other)\), index\);\s+editor = [^;]+;\s+'
                  r'if \(\*\(volatile uint8_t \*\)\(uintptr_t\)editor->text == scan\) {[^}]+}',
                  r'if (\1[index] == scan) return -1;', loop)
    yield '''int rd_menu_bind(uint8_t own[8], const uint8_t other[8], int value, uint8_t scan) {
    int index, count = 8;
''' + '\n'.join(line[8:] for line in loop.splitlines()) + '''
    if (!g_menuResourceAcceptedKeys[scan]) return 0;
    own[value] = scan;
    return 1;
}'''
    yield from credits(text)
    yield motion(text)
    yield from sprites(text)
    yield re.search(r'MenuAudioChoiceLabels g_menuAudioChoiceLabels = .*?;', memory.read_text())[0]
    yield 'static ' + declaration('char g_menuResourceTextPool[3912] =')
    yield 'static ' + declaration('unsigned char g_menuKeyNameText[1732] =')
    yield 'static ' + declaration('unsigned char * volatile g_menuKeyNames[256] =')
    yield '''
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
    yield bounds(text)
    yield frame_layers(text)
    yield confirmation_defaults(text)
    # The Linux renderer queues the captions and draws them after the panel
    # layer. All these page records have null picture pointers. Flags and
    # vehicle previews are handled separately by Menu_DrawPageFrame.
    element = body('void Menu_DrawWidgetElement(')
    element = element.replace('volatile MenuPageRuntime *state = &g_menuPageRuntime;', 'volatile RdWidgetDraw *state = draw;')
    element = element.replace('g_spriteRenderLookup', 'state->lookup').replace('g_pGameColorLookup', 'state->game_lookup')
    element = element.replace('Menu_DrawSpriteAlt(sprite_handle, (int32_t)x, (int32_t)y);',
                              'draw->sprite(draw->context, sprite_alt(sprite_handle, (int32_t)x, (int32_t)y));')
    element = element.replace('Font_DrawText(', 'draw->text(draw->context, ')
    yield '''void rd_widget_draw(RdWidgetDraw *draw, const MenuWidgetVisual *element, uint32_t sprite_handle) {
''' + element + '\n}'
    background = text
    width = background[background.index('                    if (g_menuPageRuntime.saved_editor_mode'):].splitlines()[0]
    width = width.replace('g_menuPageRuntime.saved_editor_mode', 'input->editing').replace('g_menuEditorWidthText', '"WWW|"')
    yield '''
typedef struct {
    const RdWidgetPage *input;
    RdWidgetLayer *layer;
    const WidgetRow *row;
    int32_t value, secondary;
    RdWidgetDraw draw;
} Target;

static void caption_text(void *context, const char *string, int32_t font, int32_t x, int32_t y) {
    Target *target = (Target *)context;
    const RdWidgetPage *input = target->input;
    RdWidgetCaption *caption = &target->layer->captions[target->layer->count++];
    caption->x = x;
    caption->y = y;
    caption->text = string;
    caption->font = font;
    caption->lookup = target->draw.lookup;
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

static void element(Target *target, const MenuWidgetVisual *visual) {
    rd_widget_draw(&target->draw, visual, 0);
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
    if (!input->fonts || (unsigned)input->language >= 6 || (unsigned)input->page >= 25) return 0;
    const WidgetPage *page_data = &pages[input->language][input->page <= 2 ? 0 : input->page];
    if (!page_data->count) return 0;
    Target target = {input, output, NULL, 0, 0,
                     {input->width, input->height, input->scale, input->center,
                      input->fonts, NULL, input->lookup, NULL, NULL, caption_text}};
    target.draw.context = &target;
    memset(output, 0, sizeof(*output));
    output->rows = page_data->count;
    output->first_y = page_data->rows[0].visuals->y;
    memcpy(output->editor_text, input->draft, sizeof(input->draft));
    const int32_t length_in = (int32_t)strlen(output->editor_text);
''' + walk + '\n}'


def sprites(source):
    # Capture the original dispatch arguments before the renderer consumes
    # them. No Windows pointers or shared frame storage survive this call.
    yield '''typedef struct { int32_t x, y; } Point2D;
typedef struct { float scale, angle_radians; } GfxSpriteTransform;
static RdMenuSprite request(uint32_t handle, const Point2D *pos, const GfxSpriteTransform *xf) {
    return (RdMenuSprite){handle, pos->x, pos->y, xf != NULL,
                          xf ? xf->scale : 1.0f, xf ? xf->angle_radians : 0.0f};
}'''
    start = source.index('typedef struct MenuSpritePositionFrame')
    end = source.index('\n}', source.index('void Menu_DrawSpriteTransformed(', start))
    code = source[start:end+2]
    code = code.replace('GfxSpriteHandle *handle', 'uint32_t handle')
    code = code.replace('void Menu_DrawSpriteTransformed(', 'RdMenuSprite rd_menu_transform(')
    code = code.replace('void Menu_DrawSprite(', 'RdMenuSprite rd_menu_sprite(')
    start = source.index('void Menu_DrawSpriteAlt(GfxSpriteHandle *handle, int32_t x, int32_t y) {')
    alt = source[start:source.index('\n}', start) + 2]
    code += '\n' + alt.replace('void Menu_DrawSpriteAlt(GfxSpriteHandle *handle',
                               'static RdMenuSprite sprite_alt(uint32_t handle')
    yield code.replace('Gfx_DrawDispatch(', 'return request(')

    yield '''RdMenuSprite rd_menu_preview_sprite(uint32_t handle, int track, int32_t timer) {
    rd_ext80_t phase;
    double scale;
    if (track) {'''
    for timer in ('g_menuTrackPreviewAnimTimer', 'g_menuCarSelectAnimTimer'):
        start = source.index('            phase = (long double)' + timer)
        end = source.index('\n            }', source.index('Menu_DrawSpriteTransformed(', start))
        code = source[start:end+14].replace(timer, 'timer').replace('g_menuFrameTimers.zero', '0.0')
        code = re.sub(r' +handle = g_menu\w+;\n', '', code)
        code = code.replace('Menu_DrawSpriteTransformed((GfxSpriteHandle *)(uintptr_t)handle,',
                            'return rd_menu_transform(handle,')
        code = code.replace('Menu_DrawSprite((GfxSpriteHandle *)(uintptr_t)handle,',
                            'return rd_menu_sprite(handle,')
        yield indent(dedent(code), '        ')
        yield '    } else {' if 'Track' in timer else '    }\n}'



def confirmation_defaults(source):
    frame = source[source.index('void Menu_DrawPageFrame(void)\n{'):]
    start = frame.index('    if ((uint32_t)(uintptr_t)g_menuItemPointers[22] != page')
    block = frame[start:frame.index('    tracks =', start)]
    ids = dict(re.findall(r'g_menuItemPointers\[(\d+)\] = .*?first.pages\[(\d+)\];', source))
    block = re.sub(r'\(uint32_t\)\(uintptr_t\)g_menuItemPointers\[(\d+)\]',
                   lambda match: ids[match[1]], block)
    block = re.sub(r'\(\(volatile MenuItem \*\)g_menuItemPointers\[(\d+)\]\)->selected_index',
                   lambda match: f'selections[{ids[match[1]]}]', block)
    return 'void rd_menu_confirm_defaults(int page, int32_t *selections) {\n' + block + '}\n'


def frame_layers(source):
    frame = source[source.index('void Menu_DrawPageFrame(void)\n{'):]
    timers = source.split('const MenuFrameTimers g_menuFrameTimers = {')[1].split('};')[0]
    preview = timers.split(',')[2].strip()
    a = frame.index('            phase = (long double)g_menuPreviewPhase.value')
    phase = frame[a:frame.index('            source =', a)]
    phase = phase.replace('g_menuPreviewPhase.value', '*stored').replace('Menu_RenderScriptPlayerFrame();', 'return 1;')
    ids = dict(re.findall(r'g_menuItemPointers\[(\d+)\] = .*?first.pages\[(\d+)\];', source))
    a = frame.index('    if ((uint32_t)(uintptr_t)g_menuItemPointers[21] != page')
    logo = frame[a:frame.index('        high =', a)]
    logo = re.sub(r'\(uint32_t\)\(uintptr_t\)g_menuItemPointers\[(\d+)\]', lambda m: ids[m[1]], logo)
    border = frame.split('frame_border:')[1].split('g_menuTimer850.value >= ')[1].split(')')[0]
    a = frame.index('            for (index = 0; index < 5; index++)', frame.index('frame_shade_done:'))
    flags = frame[a:frame.index('            font =', a)]
    flags = flags.replace('g_menuFlagHandles[index]', 'flags[index + (index == language ? 6 : 0)]')
    flags = flags.replace('Menu_DrawSprite((GfxSpriteHandle *)(uintptr_t)handle,', 'out[value] = rd_menu_sprite(handle,')
    return '''int rd_menu_advance_script(double *stored, double g_menuDeltaTime) {
    rd_ext80_t phase;
''' + indent(dedent(phase), '    ') + '''
    return 0;
}
int rd_menu_layers(int page, double intro) {
    if (intro != 0 && intro < ''' + preview + ''') return 0;
    int layers = page == ''' + ids['21'] + ''' ? RD_MENU_BLACK : RD_MENU_BACKDROP;
    if (intro != 0 && intro < ''' + border + ''') return layers;
''' + logo + '''        layers |= RD_MENU_LOGO;
    }
    if (page != ''' + ids['21'] + ''') layers |= RD_MENU_CORNERS;
    return layers;
}
void rd_menu_flags(RdMenuSprite out[4], const uint32_t flags[12], int language) {
    int index, value;
    uint32_t handle;
''' + indent(dedent(flags), '    ') + '''
}'''


def bounds(source):
    # Resolve the frame routine's page pointers to the corresponding page IDs.
    ids = dict(re.findall(r'g_menuItemPointers\[(\d+)\] = .*?first.pages\[(\d+)\];', source))
    assert len(ids) == 25
    start = source.index('    if (g_menuTimer598.value > g_menuFrameTimers.credit_time)')
    end = source.index('    current = (volatile FramePage', start)
    rects = source[start:end].replace('g_menuTimer598.value', 'timer').replace('g_menuFrameTimers.credit_time',
                                                                              'g_menuTickCoefficients[8]')
    rects = re.sub(r'        resolution = .*?width;\n', '', rects, flags=re.S)
    rects = rects.replace('    page = g_menuPageRuntime.saved_current_page;\n', '')
    rects = re.sub(r'\(uint32_t\)\(uintptr_t\)g_menuItemPointers\[(\d+)\]', lambda m: ids[m[1]], rects)
    rects = re.sub('goto frame_(shade_call|load_shade);', 'goto done;', rects)
    # Special rectangles bypass the normal widget fade check.
    gate = source[source.index('    if (((high & 0x7fffffffu) | low) != 0 && !(g_menuTimer850.value', end):]
    gate = gate[:gate.index('    resolution =')].replace('((high & 0x7fffffffu) | low) != 0', 'intro != 0')
    gate = gate.replace('g_menuTimer850.value', 'intro').replace('goto frame_shade_done;', 'return (RdMenuBounds){0};')
    return '''RdMenuBounds rd_menu_bounds(int page, int lang, double timer, int32_t g_nativeLastFrameTime, double intro) {
    int left, top, right, bottom, remainder;
    const WidgetPage *data = &pages[lang][page];
''' + rects + gate + '''
    if (!data->count) return (RdMenuBounds){0};
    left = 0;
    top = 100 + data->rows[0].visuals->y - 4;
    right = 319;
    bottom = top + data->count * 19 + 5;
done:
    return (RdMenuBounds){left, top, right, bottom};
}'''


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
    # Menu_ProcessPageKey uses a separate pair of thresholds from Menu_Tick.
    thresholds = source.split('g_menuPageKeyTimers = {')[1].split('};')[0]
    predicate = re.search(r'if \((.*g_menuPageKeyTimers.preview_time.*)\) {', source)[1]
    predicate = predicate.replace('g_menuTimer850.value <=', '*intro <=')
    predicate = predicate.replace('Menu_ReadKeyTimer(&g_menuTimer850.value)', '*intro')
    predicate = predicate.replace('g_menuPageKeyTimers.preview_time', 'limits[1]')
    start = source.index('    magnitude = action < 0 ?', source.index('int32_t Menu_ProcessPageKey('))
    redraw = source[start:source.index('    current = KEY_CURRENT();', start)]
    redraw = redraw.replace('g_menuPageRuntime.saved_editor_mode', 'editor').replace('g_menuPageRedrawRequired', '*dirty')
    yield '''void rd_menu_key_redraw(int32_t *dirty, int action, int editor) {
    int magnitude;
''' + redraw + '''
}
int rd_menu_wake(double *timer, double *intro, int32_t *dirty) {
    static const double limits[] = {''' + thresholds + '''};
    int active = *timer >= limits[0];
    *timer = 0;
    if (active) {
        *dirty = 1;
        return 1;
    }
    if (intro && ''' + predicate + ''') {
        *intro = g_menuTickCoefficients[2];
        return 1;
    }
    return 0;
}'''
    # Extract the timer math on both sides of the platform audio and video
    # calls. The engine consumes the decode request before the following step.
    def timer_block(first, last):
        start = source.index(first, source.index('int32_t Menu_Tick(void)'))
        block = source[source.rindex('\n', 0, start)+1:source.index(last, start)]
        for original, local in [('g_menuTimer850.value', '(*intro)'), ('g_menuTimer560.value', '(*frame)'),
                                ('g_menuTimer5a8.value', 'timer'), ('g_menuTimer598.value', '(*idle)'), ('g_menuStepDeltaTime.value', 'step'),
                                ('g_menuPageRedrawRequired = 1;', 'flags |= RD_MENU_REDRAW;')]:
            block = block.replace(original, local)
        return indent(dedent(block.rstrip()), '        ')

    intro = timer_block('double t = g_menuTimer850.value +', 'Menu_UpdateAudio();')
    release = timer_block('if (!Menu_LeOrUnord(g_menuTimer850.value, c[4]))', '\n\n')
    release = release.replace('Gfx_SetViewDistance(0);', 'flags |= RD_MENU_RELEASE_CONTROLS;')
    opening = timer_block('double t = g_menuTimer5a8.value +', '\n            }')
    wave = timer_block('double w = g_menuTimer5a8.value *', 'Menu_DrawTransitionWave(w);')
    # At 0x40304f x87 compares the sum before rounding it into the timer.
    opening = opening.replace('double t = timer +', 'rd_ext80_t t = (rd_ext80_t)timer +')
    wave = wave.replace('timer *', '(rd_ext80_t)timer *')
    idle = timer_block('double t = g_menuTimer598.value +', '\n                }')
    start = source.index('        if (!Menu_LtOrUnord(g_menuTimer850.value, c[1])', source.index('int32_t Menu_Tick(void)'))
    audio = source.index(' else if (g_menuStartupTables.resources.flag_47dc48', start)
    fade = source[start:audio]
    # The audio branch follows the second blend decision, even on a tick
    # that also blends white into the first movie palette.
    start_audio = source[audio:source.index('\n        }', audio)]
    sounds = re.findall(r'Menu_PlaySound\(0, (.*?), (.*?), (.*?)\);', start_audio)
    assert len(sounds) == 2 and sounds[0] == sounds[1]
    start_audio = start_audio[:start_audio.index('{')].replace('g_menuStartupTables.resources.flag_47dc48', 'pending')
    start_audio += '''{
            out.start = 1;
            out.sample = %s;
            out.volume = %s;
            out.rate = %s;
        }''' % sounds[0]
    for token, replacement in [('g_menuTimer850.value', '(rd_ext80_t)elapsed'),
                               ('g_menuPaletteBufferPrimary', 'RD_FADE_WHITE'),
                               ('g_menuCdpStream.palette', 'RD_FADE_MOVIE'),
                               ('g_menuActivePalette', 'RD_FADE_MENU'),
                               ('g_menuPaletteData', 'RD_FADE_BLACK')]:
        fade = fade.replace(token, replacement)
    fade = re.sub(r'Color_BlendPalette\((.*?), (.*?), g_menuPaletteBufferSecondary,\s+(.*)\);\s*Gfx_SetPaletteNative\(g_menuPaletteBufferSecondary\);',
                  r'out = (RdMenuFade){.from=\1, .to=\2, .factor=\3};', fade)
    assert fade.count('out = (RdMenuFade)') == 4
    fade += start_audio
    yield '''
const char *rd_menu_message(int language, int index) {
    return resources.messages[language][index];
}

#define Menu_LtOrUnord(a, b) (!((a) >= (b)))
#define Menu_LeOrUnord(a, b) (!((a) > (b)))
int rd_menu_step(double *intro, double *frame, double *idle, double step, int page) {
    const double *c = g_menuTickCoefficients;
    int flags = 0;
    if (*intro != 0) {
''' + intro + '''
                flags |= RD_MENU_DECODE;
            }
        }
''' + release + '''
        if (*intro >= c[5]) {
            *intro = 0;
            *idle = c[6];
        }
    }
    if (*intro == 0 && page != 24 && page != 14) {
''' + idle + '''
    }
    return flags;
}
RdMenuFade rd_menu_fade(double elapsed, int pending) {
    RdMenuFade out = {0};
    const double *c = g_menuTickCoefficients;
    if (elapsed != 0) {
''' + fade + '''
    }
    return out;
}
double rd_menu_opening_step(double timer, double delta) {
    const double *c = g_menuTickCoefficients;
    for (int i = 0; timer != 0 && i <= (int)delta; ++i) {
        double step = i == (int)delta ? delta - i : 1.0;
''' + opening + '''
    }
    return timer;
}
double rd_menu_opening_progress(double timer) {
    const double *c = g_menuTickCoefficients;
''' + indent(dedent(wave), '    ') + '''
    return w;
}
#undef Menu_LtOrUnord
#undef Menu_LeOrUnord

double rd_menu_idle(double timer, double delta, int page, int32_t *dirty) {
    double intro = 0, frame = 0;
    for (int i = 0; i <= (int)delta; ++i) {
        int flags = rd_menu_step(&intro, &frame, &timer, i == (int)delta ? delta - i : 1.0, page);
        if (flags & RD_MENU_REDRAW) *dirty = 1;
    }
    return timer;
}

int rd_menu_credits(RdCredits *out, double timer, int language) {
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
    return 1;
}
'''


if __name__ == '__main__':
    emitted = '\n'.join(generate(Path(sys.argv[1]), Path(sys.argv[2])))
    emitted = emitted.replace('(long double)', '(rd_ext80_t)').replace('long double', 'rd_ext80_t')
    emitted = re.sub(r'\b(\d+\.\d+)L\b', r'RD_EXT80(\1)', emitted)
    Path(sys.argv[3]).write_text(emitted)
