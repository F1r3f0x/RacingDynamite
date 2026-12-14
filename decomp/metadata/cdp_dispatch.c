/* Writable CDP control data. No instructions or runtime code are defined here. */
#define MENU_CDP_ADDRESS_VIEW 1
#include "menu.h"

#define CDP_TARGET(n) ((const volatile uint8_t *)(Cdp_DecompressRLE + (n)))
#define CDP_LITERAL2 CDP_TARGET(152), CDP_TARGET(152)
#define CDP_LITERAL4 CDP_LITERAL2, CDP_LITERAL2
#define CDP_LITERAL16 CDP_LITERAL4, CDP_LITERAL4, CDP_LITERAL4, CDP_LITERAL4
const volatile uint8_t * volatile g_menuCdpDispatchTable[256] = {
    CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16,
    CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16,
    CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16,
    CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL16, CDP_LITERAL4, CDP_LITERAL2,
    CDP_TARGET(28), CDP_TARGET(40), CDP_TARGET(49), CDP_TARGET(58), CDP_TARGET(67),
    CDP_TARGET(76), CDP_TARGET(92), CDP_TARGET(111), CDP_TARGET(130), CDP_TARGET(161)
};
volatile MenuCdpStream * volatile g_menuCdpDecodeStream = 0;
#undef CDP_LITERAL16
#undef CDP_LITERAL4
#undef CDP_LITERAL2
#undef CDP_TARGET

typedef char Cdp_DispatchCellWidth[(sizeof(g_menuCdpDispatchTable[0])==4)?1:-1];
typedef char Cdp_DispatchEntryCount[(sizeof(g_menuCdpDispatchTable)/sizeof(g_menuCdpDispatchTable[0])==256)?1:-1];
typedef char Cdp_SavedStreamWidth[(sizeof(g_menuCdpDecodeStream)==4)?1:-1];
typedef char Cdp_StreamLayout[(sizeof(MenuCdpStream)==34 && offsetof(MenuCdpStream,cur_frame_ptr)==30 && offsetof(MenuCdpStream,current_frame)==20 && offsetof(MenuCdpStream,frame_count)==8 && offsetof(MenuCdpStream,loop_flag)==10)?1:-1];
