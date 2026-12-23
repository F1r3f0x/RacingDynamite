"""Bind Lisa's mesh radii, scene tail and depth traversal to per-scene Linux storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_CreateDynamicObject', 'Lisa_SetDynamicObjectMesh',
             'Lisa_TouchRandomMemory', 'Lisa_FlattenDepthBuckets', 'Lisa_RenderScene',
             'Lisa_PrintVersion')


def radius_loop(source, name):
    body = source.split('int32_t Lisa_' + name + '(', 1)[1]
    loop = body[body.index('        int32_t maximum = -1000;'):body.index('        object->radius = (uint16_t)maximum;')]
    loop = loop.replace('        const volatile LisaObjectVertex *vertex = mesh->vertices;', '')
    loop = loop.replace('++vertex', 'vertex += 12')
    for index, axis in enumerate('xyz'):
        loop = loop.replace(f'int32_t {axis} = vertex->{axis};',
                            f'int32_t {axis} = coordinate(vertex + {4 * index});')
        loop = loop.replace(f'double d{axis} = vertex->{axis};', f'double d{axis} = {axis};')
    # Convert via a wide integer to avoid an out-of-range floating cast.
    return loop.replace('(int32_t)sqrt', '(int32_t)(long long)sqrt') + '        return (uint16_t)maximum;'


def generate(source):
    sampler = source.split('void Lisa_TouchRandomMemory(int32_t iterations)', 1)[1].split('\n}', 1)[0]
    sampler = sampler.replace('g_lisaMemoryTouchWordCount / 2', 'region_count')
    sampler = sampler.replace('g_lisaMemoryTouchRegions', 'regions').replace('Crt_Random()', 'draw(seed)')
    sampler = sampler.replace('uintptr_t base;', 'const uint8_t *base;').replace('(uintptr_t)', '')
    sampler = sampler.replace('g_lisaMemoryTouchChecksum', '*checksum')
    scene = source.split('uint32_t *Lisa_RenderScene(void)', 1)[1]
    tail = scene[scene.index('    iteration ='):scene.index('    return g_lisaDrawCommands;')]
    tail = tail.replace('Lisa_TouchRandomMemory(', 'sample(regions, region_count, checksum, seed, draw, ')
    tail = tail.replace('g_lisaMemoryTouchIteration', '*counter')
    flatten = source.split('int32_t Lisa_FlattenDepthBuckets(void)', 1)[1]
    flatten = flatten[flatten.index('    uint32_t count'):flatten.index('    output[count] = 0;')]
    # One-based handles replace Win32 pointers. Each packet occupies the
    # corresponding zero-based slot in raster_packet_storage.
    flatten = flatten.replace('volatile LisaDepthCommand *', 'uint32_t ').replace('LisaDepthCommand *', 'uint32_t ')
    flatten = flatten.replace('void *packet', 'uint32_t packet').replace('command->packet', 'command - 1u')
    flatten = flatten.replace('command->next', 'links[command - 1u]')
    version = 'int Lisa_PrintVersion(void)' + source.split('int Lisa_PrintVersion(void)', 1)[1].split('\n}', 1)[0] + '\n}'
    magnitude = next(line for line in source.splitlines() if line.startswith('#define LISA_MAGNITUDE('))
    return '''#include <rd/core/gfx/lisa/lisa_scene.h>
#include <math.h>
#include <stdio.h>

static int32_t coordinate(const uint8_t *p) {
    return (int32_t)(p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

''' + magnitude + '''
uint16_t rd_mesh_radius(const uint8_t *vertex, int32_t remaining, int replacing) {
    if (replacing) {
''' + radius_loop(source, 'SetDynamicObjectMesh') + '''
    } else {
''' + radius_loop(source, 'CreateDynamicObject') + '''
    }
}
#undef LISA_MAGNITUDE

static void sample(const RdTouchRegion *regions, int32_t region_count, uint32_t *checksum,
                   uint32_t *seed, RdSceneRandom draw, int32_t iterations)''' + sampler + '''
}

void rd_scene_finish(const RdTouchRegion *regions, int32_t region_count, uint32_t *checksum,
                     uint32_t *seed, RdSceneRandom draw, int32_t *counter) {
    int32_t iteration;
''' + tail + '''
}

void rd_flatten_buckets(uint32_t buckets[6000], const uint32_t *links, uint32_t *output) {
''' + flatten + '''
}

''' + version + '''
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
