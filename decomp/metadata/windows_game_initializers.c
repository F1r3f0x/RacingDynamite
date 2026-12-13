/* Game-owned registration in the original constructor slot at VA 0x0047C004. */
extern void __cdecl Menu_InitModelDataThunk(void);
typedef void (__cdecl *GameInitializer)(void);
typedef char GameInitializerPointerSize[(sizeof(GameInitializer) == 4) ? 1 : -1];

#pragma data_seg(".CRT$XCU")
GameInitializer g_startupMenuInitializer = Menu_InitModelDataThunk;
#pragma data_seg()
