#include "lisa3d.h"
extern int32_t Lisa_FlattenDepthBuckets(void);
__declspec(dllimport) void __stdcall ExitProcess(unsigned long code);
static LisaDepthCommand nodes[4];
static LisaDepthCommand *buckets[6002];
static uint32_t words[8];

int main(void)
{
    unsigned i;
    g_lisaDepthBuckets = buckets;
    g_lisaDrawCommands = words;
    nodes[0].packet = (void *)0x11;
    nodes[0].next = nodes + 1;
    nodes[1].packet = 0;
    nodes[1].next = 0;
    nodes[2].packet = (void *)0x22;
    nodes[2].next = 0;
    buckets[5999] = nodes;
    buckets[0] = nodes + 2;
    words[4] = 0xdeadbeef;
    if (Lisa_FlattenDepthBuckets() != 0 || words[0] != 0x11 || words[1] != 0 ||
        words[2] != 0x22 || words[3] != 0 || words[4] != 0xdeadbeef)
        ExitProcess(11);
    for (i=0;i<6000;++i)
        if (buckets[i]) ExitProcess(12);

    /* Publishing the head packet redirects its link. Reload it after the store. */
    nodes[0].packet = nodes + 2;
    nodes[0].next = nodes + 1;
    nodes[1].packet = (void *)0x11;
    nodes[1].next = 0;
    nodes[2].packet = (void *)0x22;
    nodes[2].next = 0;
    buckets[5999] = nodes;
    g_lisaDrawCommands = (uint32_t *)&nodes[0].next;
    if (Lisa_FlattenDepthBuckets() != 0 || nodes[0].next != nodes + 2 ||
        nodes[1].packet != (void *)0x22 || nodes[1].next != 0)
        ExitProcess(42);

    /* The initial zero link test must survive a store that makes it nonzero. */
    nodes[0].packet = nodes + 2;
    nodes[0].next = 0;
    nodes[1].packet = (void *)0x11;
    buckets[5999] = nodes;
    if (Lisa_FlattenDepthBuckets() != 0 || nodes[1].packet != 0)
        ExitProcess(13);

    /* A future bucket created by output is visited; an earlier cleared one is not. */
    nodes[0].packet = nodes + 1;
    nodes[0].next = 0;
    nodes[1].packet = (void *)0x22;
    nodes[1].next = 0;
    buckets[5999] = nodes;
    g_lisaDrawCommands = (uint32_t *)(buckets + 5998);
    if (Lisa_FlattenDepthBuckets() != 0 || buckets[5998] != 0 ||
        buckets[5999] != (LisaDepthCommand *)0x22 || buckets[6000] != 0)
        ExitProcess(14);
    return 0;
}
