"""Bind Lisa's scene tail and depth traversal to per-scene Linux storage."""
from pathlib import Path
import sys

FUNCTIONS = ('Lisa_TouchRandomMemory', 'Lisa_FlattenDepthBuckets', 'Lisa_RenderScene')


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
    return '''#include <rd/core/gfx/lisa/lisa_scene.h>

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
'''


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(generate(Path(sys.argv[1]).read_text()))
