"""Select weather routines and static geometry from the Win32 race.c owner."""
from pathlib import Path
import sys

RACE_FUNCTIONS = ('Race_FadePalette', 'Race_UpdatePointParticleType2', 'Race_UpdatePaletteParticleType6',
                  'Race_UpdateFlyingPartParticleType5', 'Race_UpdateSpriteParticleType1',
                  'Race_UpdateSpriteParticleType4', 'Race_UpdateMeshParticleType8',
                  'Race_UpdateSnapshotQuadParticleType9', 'Race_UpdateAttachedSpriteParticleType11')
FUNCTIONS = (*RACE_FUNCTIONS, 'Race_UpdateWeatherBounds')


def strip_non_fp_volatile(code):
    code = code.replace('volatile SceneryParticle', 'SceneryParticle')
    code = code.replace('volatile LisaObjectDescriptor', 'LisaObjectDescriptor')
    code = code.replace('volatile RaceSpriteParticleMesh', 'RaceSpriteParticleMesh')
    code = code.replace('volatile RacePointParticleMesh', 'RacePointParticleMesh')
    code = code.replace('volatile RaceBillboardPointMesh', 'RaceBillboardPointMesh')
    code = code.replace('volatile RaceBillboardQuadMesh', 'RaceBillboardQuadMesh')
    code = code.replace('volatile RaceRandomParticleMesh', 'RaceRandomParticleMesh')
    code = code.replace('volatile LisaObjectMesh', 'LisaObjectMesh')
    code = code.replace('volatile uint8_t', 'uint8_t')
    code = code.replace('volatile uint32_t', 'uint32_t')
    code = code.replace('volatile int32_t', 'int32_t')
    return code


def attached(body, quad):
    # The host selects one racer and one descriptor. Supply the original
    # arithmetic with typed fields instead of a 32-bit pointer in the packet.
    body = body[body.index('    volatile RaceBillboardQuadMesh *mesh;' if quad else
                           '    volatile RaceSpriteParticleMesh *mesh;'):]
    body = body.replace('uint32_t descriptor_offset = (uint32_t)slot * 32u;', 'uint32_t descriptor_offset = 0;')
    body = body.replace('uint32_t geometry_offset = (uint32_t)slot * 800u;', 'uint32_t geometry_offset = 0;')
    if quad:
        body = body.replace('frames = p->frames;', 'frames = g_raceCheckpointTextureRects[5];')
        head = 'void rd_quad(RdSplash *p, WeatherPose *pose, uint8_t *bytes)'
        member = 'quad'
    else:
        body = body.replace('int32_t racer_index, angles', 'int32_t angles')
        body = body.replace('uint32_t racer_offset, quotient;', 'uint32_t quotient;')
        body = body.replace('    racer_index = p->racer_index;', '')
        body = body.replace('    racer_offset = (uint32_t)racer_index * 18508u;', '')
        for offset, name in (('', 'x'), (' + 8', 'y'), (' + 16', 'z')):
            body = body.replace(f'*(const volatile double *)(g_pGameRacerStates + racer_offset{offset})',
                                'p->' + name)
        body = body.replace('g_raceProjectionWidth', 'projection_x').replace('g_raceProjectionHeight', 'projection_y')
        head = 'void rd_orbit(RdOrbit *p, WeatherPose *pose, uint8_t *bytes, int projection_x, int projection_y)'
        member = 'sprite'
    body = strip_non_fp_volatile(body)
    return head + f"""
{{
    g_pSceneryObjectDescriptors = pose;
    if (((uintptr_t)bytes & 3u) == 0) {{
        g_sceneryGeometryPtr = bytes;
""" + body[:-1] + f"""    }} else {{
        g_sceneryGeometryPtr = &geometry;
        memcpy(&geometry.{member}, bytes, sizeof(geometry.{member}));
""" + body[:-1] + f"""        memcpy(bytes, &geometry.{member}, sizeof(geometry.{member}));
    }}
    g_pSceneryObjectDescriptors = NULL;
}}"""


def fragment(body):
    # Publication is synchronous. A rejected trail skips the sound draw.
    body = body[body.index('    volatile SceneryParticle *p ='):body.rindex('}')]
    body = body.replace('RANDOM_MESH()', '((RaceRandomParticleMesh *)g_sceneryGeometryPtr)').replace('RANDOM_DESCRIPTOR()', 'pose')
    body = body.replace('Random_GetUnitFloat()', 'rd_weather_random(seed)')
    body = body.replace('Race_PublishSceneryParticle(', 'publish(context, ')
    body = body.replace('(int32_t)(mode == 0 ? g_raceEffectFrames : g_raceRandomParticleFrames)', '0')
    sound = 'Race_PlaySpatialSound(0, 2, 8, 0, 0x4000, 0, 0, (float)(x / 1024), (float)(z / 1024));'
    assert sound in body
    body = strip_non_fp_volatile(body.replace(sound, 'sound = 1;'))
    return """
int rd_fragment(SceneryParticle *particle, WeatherPose *pose, uint8_t *bytes, uint32_t *seed,
                void *context, uint32_t (*publish)(void *, const SceneryParticle *))
{
    int sound = 0;
    g_pSceneryObjectDescriptors = pose;
    if (((uintptr_t)bytes & 3u) == 0) {
        g_sceneryGeometryPtr = bytes;
""" + body + """
    } else {
        g_sceneryGeometryPtr = &geometry;
        memcpy(&geometry.fragment, bytes, sizeof(geometry.fragment));
""" + body + """
        memcpy(bytes, &geometry.fragment, sizeof(geometry.fragment));
    }
    g_pSceneryObjectDescriptors = NULL;
    return sound;
}
#undef RANDOM_WRAP
"""


def bounds(source):
    lines = source.read_text().splitlines()
    write = next(i for i, line in enumerate(lines) if line.startswith('#define SET_VIEW('))
    first = lines.index('void Race_UpdateWeatherBounds(void)')
    last = lines.index('}', first)
    body = lines[first + 1:last + 1]
    body.remove('    uint32_t offset;')
    # The dispatcher supplies the current racer's section and independent view flags.
    yield '#define READ_POSITION() (position = section)'
    yield from lines[write:lines.index('} while (0)', write) + 1]
    yield 'void rd_weather_bounds(int32_t g_CurrentTrackIndex, int32_t g_WeatherType,'
    yield '                      int32_t g_ActiveVehicleIndex, int32_t g_IsSplitScreen,'
    yield '                      int32_t section, bool g_WeatherActive[2])'
    yield f'#line {first + 2} "decomp/src/race_weather_bounds.c"'
    yield from body
    yield '#undef SET_VIEW'
    yield '#undef READ_POSITION'


def generate(source, bounds_source):
    lines = source.read_text().splitlines()
    yield '#include "weather_adapter.h"'
    for prefix in ('const volatile double g_racePointParticleScale ',
                   'const volatile double g_raceRandomParticle',
                   'const volatile double g_raceSpriteParticleScale ',
                   'const volatile double g_raceBillboardPointScale ',
                   'const volatile double g_raceResolutionRainFactors',
                   'const volatile double g_raceLightning', 'const double g_raceLightningFade['):
        values = [s for s in lines if s.startswith(prefix)]
        if not values:
            raise ValueError(prefix)
        yield from values
    mesh, = (i for i, line in enumerate(lines) if line.startswith('RaceLightningMesh g_raceLightningMesh ='))
    yield from lines[mesh:lines.index('};', mesh) + 1]
    for table in ('g_raceSmokeFrames', 'g_raceMovingFrames', 'g_raceCheckpointTextureRects'):
        first, = (i for i, line in enumerate(lines) if line.startswith('int32_t ' + table + '['))
        yield 'static const ' + '\n'.join(lines[first:lines.index('};', first) + 1])
    yield """
void rd_shape(SceneryParticle *p, WeatherPose *pose, uint8_t *bytes,
              int width, int height, int first, const int32_t *custom_uv)
{
    const int aligned = ((uintptr_t)bytes & 3u) == 0;
    g_pSceneryObjectDescriptors = pose;
    g_raceProjectionWidth = width;
    g_raceProjectionHeight = height;
    if (p->type == 8) {
        if (aligned) {
            g_sceneryGeometryPtr = bytes;
            Race_UpdateMeshParticleType8(p, 0);
        } else {
            g_sceneryGeometryPtr = &geometry;
            memcpy(&geometry.dirt, bytes, sizeof(geometry.dirt));
            Race_UpdateMeshParticleType8(p, 0);
            memcpy(bytes, &geometry.dirt, sizeof(geometry.dirt));
        }
    } else {
        if (aligned) {
            g_sceneryGeometryPtr = bytes;
        } else {
            g_sceneryGeometryPtr = &geometry;
            memcpy(&geometry.sprite, bytes, sizeof(geometry.sprite));
        }
        if (p->type == 4) {
            frames = g_raceMovingFrames;
            Race_UpdateSpriteParticleType4(p, 0);
        } else {
            frames = g_raceSmokeFrames + (first == 9 ? 9 : 0);
            override_uv = custom_uv;
            Race_UpdateSpriteParticleType1(p, 0);
            override_uv = NULL;
        }
        if (!aligned) {
            memcpy(bytes, &geometry.sprite, sizeof(geometry.sprite));
        }
    }
    g_pSceneryObjectDescriptors = NULL;
}
"""
    for name in RACE_FUNCTIONS:
        first, = (i for i, line in enumerate(lines)
                  if line.startswith(('void ', 'uint8_t *')) and name + '(' in line)
        last = lines.index('}', first)
        body = '\n'.join(lines[first:last + 1])
        if body.count('{') != body.count('}') or '\n{\n' not in body:
            raise ValueError(name)
        yield f'#line {first + 1} "decomp/src/race.c"'
        if name == 'Race_UpdateFlyingPartParticleType5':
            start, = (i for i, line in enumerate(lines) if line.startswith('#define RANDOM_WRAP('))
            yield from lines[start:lines.index('} while (0)', start) + 1]
            yield fragment(body)
        elif name in ('Race_UpdateSnapshotQuadParticleType9', 'Race_UpdateAttachedSpriteParticleType11'):
            yield attached(body, name.endswith('Type9'))
        else:
            yield strip_non_fp_volatile(body.replace('(void *)texture', '(uintptr_t)texture'))

    # Preserve the mode-switch conditions and floating-point operation order.
    start = lines.index('        Race_RestorePalette();', lines.index('int32_t Race_ConfigureScreenResolution(void)'))
    stop = lines.index('    }', start)
    yield """
void rd_resolution_palette(uint8_t *out, const uint8_t *colors, int active,
                           int split, int type, int32_t faces)
{
    int32_t mesh[2] = {0, faces};
    int g_WeatherActive[1] = {active};
    int g_IsSplitScreen = split, g_WeatherType = type, views = 1 + split;
    memcpy(track_colors + 8, colors, 768);
#define g_WeatherViewportCount views
#define g_pRainMesh_P2 mesh
#define Race_RestorePalette() memcpy(out, colors, 768)
#define Gfx_SetPaletteNative(rgb) memcpy(out, (rgb), 768)
"""
    yield f'#line {start + 1} "decomp/src/race.c"'
    yield from lines[start:stop]
    yield """
#undef Gfx_SetPaletteNative
#undef Race_RestorePalette
#undef g_pRainMesh_P2
#undef g_WeatherViewportCount
}
"""
    yield from bounds(bounds_source)


if __name__ == '__main__':
    import re
    source, bounds_source, target = map(Path, sys.argv[1:])
    emitted = '\n'.join(generate(source, bounds_source)) + '\n'
    emitted = re.sub(r'\bconst volatile (double|float)\b', r'const \1', emitted)
    target.write_text(emitted)
