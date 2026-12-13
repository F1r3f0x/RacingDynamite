/* VC4.2 preserves interior DIR32 addends on a byte-address declaration. */
#define LISA_RASTER_DISPATCH_BYTE_VIEW
#include "lisa3d.h"

typedef void (*LisaRasterCommandTarget)(void);
typedef struct LisaRasterCommandTables {
    LisaRasterCommandTarget commands[23];
    LisaRasterizerCallbackFn initializers[10];
} LisaRasterCommandTables;
typedef char LisaRasterCallbackOffset92[(offsetof(LisaRasterCommandTables, initializers) == 92) ? 1 : -1];
typedef char LisaRasterCommandTablesSize132[(sizeof(LisaRasterCommandTables) == 132) ? 1 : -1];

#define ENTRY(offset) ((LisaRasterCommandTarget)&Lisa_ExecuteRasterCommands[offset])
enum {
    INVALID = 0xb1, QUAD = 0xb8, TEXTURED = 0xbf, WRAPPED = 0xcc,
    COMPOSITED = 0xd9, LOOKUP_TRIANGLE = 0xe6, PERSPECTIVE = 0xed,
    FLAT_TRIANGLE = 0xfa,
    SHADED_TRIANGLE = 0x103
};

/* Interior offsets are verified against the complete compiled dispatcher. */
LisaRasterCommandTables g_lisaRasterCommandTables = {
    {
        (LisaRasterCommandTarget)Lisa_ClearRasterCommand, (LisaRasterCommandTarget)Lisa_DrawRasterPoint,
        (LisaRasterCommandTarget)Lisa_DrawRasterLookupPoint, ENTRY(INVALID),
        ENTRY(INVALID), ENTRY(INVALID), ENTRY(INVALID), ENTRY(QUAD),
        ENTRY(INVALID), ENTRY(INVALID), ENTRY(INVALID), (LisaRasterCommandTarget)Lisa_DrawRasterFlatLine,
        (LisaRasterCommandTarget)Lisa_DrawRasterShadedLine, (LisaRasterCommandTarget)Lisa_DrawRasterLookupLine, ENTRY(INVALID), ENTRY(FLAT_TRIANGLE),
        ENTRY(SHADED_TRIANGLE), ENTRY(TEXTURED), ENTRY(COMPOSITED), ENTRY(LOOKUP_TRIANGLE),
        ENTRY(PERSPECTIVE), ENTRY(PERSPECTIVE), ENTRY(WRAPPED)
    },
    {
        Lisa_InitRasterizerWidthStepsA,
        Lisa_InitRasterizerWidthStepsB,
        Lisa_InitRasterizerReciprocalAddressA,
        Lisa_InitRasterizerReciprocalAddressB,
        Lisa_InitRasterizerWorkspaceA,
        Lisa_InitRasterizerDispatch,
        Lisa_InitRasterizerWorkspaceB,
        Lisa_InitRasterizerWidthStepsC,
        Lisa_InitRasterizerPerspectiveTables,
        NULL
    }
};
