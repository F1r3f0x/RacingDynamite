/* Writable instruction-pointer banks used by the three threaded line handlers. */
typedef const unsigned char *LineEntry;
extern const unsigned char Lisa_DrawRasterLookupLine[];
extern const unsigned char Lisa_DrawRasterFlatLine[];
extern const unsigned char Lisa_DrawRasterShadedLine[];

typedef struct LisaLineTables {
    LineEntry down_steep[605];
    LineEntry down_shallow[1405];
    LineEntry up_steep[605];
    LineEntry up_shallow[1405];
} LisaLineTables;

#define TEN(p) p,p,p,p,p,p,p,p,p,p
#define HUNDRED(p) TEN(p),TEN(p),TEN(p),TEN(p),TEN(p),TEN(p),TEN(p),TEN(p),TEN(p),TEN(p)
#define TWO_HUNDRED(p) HUNDRED(p),HUNDRED(p)
#define SIX_HUNDRED(p) TWO_HUNDRED(p),TWO_HUNDRED(p),TWO_HUNDRED(p)
#define FOURTEEN_HUNDRED(p) SIX_HUNDRED(p),SIX_HUNDRED(p),TWO_HUNDRED(p)

#define ENTRY(offset) (Lisa_DrawRasterLookupLine + (offset))
LisaLineTables g_lisaLookupLineTables = {
    {0, ENTRY(0x62d), ENTRY(0x674), ENTRY(0x6d0), ENTRY(0x741),
     SIX_HUNDRED(ENTRY(0x5db))},
    {0, ENTRY(0x814), ENTRY(0x856), ENTRY(0x8a8), ENTRY(0x90a),
     FOURTEEN_HUNDRED(ENTRY(0x7c7))},
    {0, ENTRY(0x9ce), ENTRY(0xa15), ENTRY(0xa71), ENTRY(0xae2),
     SIX_HUNDRED(ENTRY(0x97c))},
    {0, ENTRY(0xbb5), ENTRY(0xbf7), ENTRY(0xc49), ENTRY(0xcab),
     FOURTEEN_HUNDRED(ENTRY(0xb68))}
};
#undef ENTRY

#define ENTRY(offset) (Lisa_DrawRasterFlatLine + (offset))
LisaLineTables g_lisaFlatLineTables = {
    {0, ENTRY(0x514), ENTRY(0x53b), ENTRY(0x567), ENTRY(0x597),
     SIX_HUNDRED(ENTRY(0x4e1))},
    {0, ENTRY(0x5f9), ENTRY(0x633), ENTRY(0x673), ENTRY(0x69d),
     FOURTEEN_HUNDRED(ENTRY(0x5cb))},
    {0, ENTRY(0x6fd), ENTRY(0x724), ENTRY(0x750), ENTRY(0x780),
     SIX_HUNDRED(ENTRY(0x6ca))},
    {0, ENTRY(0x7e2), ENTRY(0x821), ENTRY(0x84d), ENTRY(0x896),
     FOURTEEN_HUNDRED(ENTRY(0x7b4))}
};
#undef ENTRY

#define ENTRY(offset) (Lisa_DrawRasterShadedLine + (offset))
LisaLineTables g_lisaShadedLineTables = {
    {0, ENTRY(0x62f), ENTRY(0x672), ENTRY(0x6c8), ENTRY(0x731),
     SIX_HUNDRED(ENTRY(0x5e1))},
    {0, ENTRY(0x7f6), ENTRY(0x834), ENTRY(0x880), ENTRY(0x8da),
     FOURTEEN_HUNDRED(ENTRY(0x7ad))},
    {0, ENTRY(0x990), ENTRY(0x9d3), ENTRY(0xa29), ENTRY(0xa92),
     SIX_HUNDRED(ENTRY(0x942))},
    {0, ENTRY(0xb57), ENTRY(0xb95), ENTRY(0xbe1), ENTRY(0xc3b),
     FOURTEEN_HUNDRED(ENTRY(0xb0e))}
};
#undef ENTRY
