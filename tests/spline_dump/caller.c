#include <stdio.h>
#include <string.h>
#include "menu.h"

extern void **g_pTrackSplinePointers;

int main(void)
{
    static signed char types[] = {-128, 127};
    static void *nodes[] = {types, types + 1, NULL};
    static void *empty[] = {NULL};
    static void *rows[] = {nodes, empty};
    char expected[256], actual[256];
    FILE *stream;
    size_t length;

    g_pTrackSplinePointers = rows;
    Menu_DumpAISplineLists(2);
    sprintf(expected, "appsEnv[0]:\t0x%08x points to:  0x%08x(type-128)"
            "  0x%08x(type127)  NULL\r\nappsEnv[1]:\t0x%08x points to:  NULL\r\n",
            (unsigned)nodes, (unsigned)types, (unsigned)(types + 1), (unsigned)empty);
    stream = fopen("ailists.txt", "rb");
    if (!stream)
        return 41;
    length = fread(actual, 1, sizeof(actual), stream);
    if (fclose(stream))
        return 42;
    if (length != strlen(expected) || memcmp(actual, expected, length))
        return 86;

    g_pTrackSplinePointers = NULL;
    Menu_DumpAISplineLists(-1);
    stream = fopen("ailists.txt", "rb");
    if (!stream || fgetc(stream) != EOF || fclose(stream))
        return 43;
    return 0;
}
