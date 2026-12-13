/* Windows graphics dispatch and lifecycle; original translation unit unknown. */
#include "geputget.h"

/*
 * @original Gfx_SelectBackend (IGN_WIN.EXE @ 0x00456AF0, geputget.c)
 * @fidelity EXACT
 */
/* Native register-flow exception: six full-unit C forms retain EAX for the
 * argument or choose a shorter memory comparison. See the matching evidence. */
__declspec(naked)
int Gfx_SelectBackend(int backend) {
    __asm {
        mov ecx, dword ptr [esp + 4]
        test ecx, ecx
        jne backend_unsupported
        call Gfx_InstallSurfaceDispatch
        call Gfx_InstallSpriteDispatch
        mov eax, 1
        ret
backend_unsupported:
        mov eax, 2
        ret
    }
}

/* Windows sprite dispatch words; 20 dwords from 0x0050EBA0 to 0x0050EBF0. */
extern GfxSpriteOpenProc volatile g_spriteOpen; /* VA 0x0050EBA0 */
extern GfxSpriteShutdownProc volatile g_spriteShutdown; /* VA 0x0050EBA4 */
extern GfxSpriteCloseProc volatile g_spriteClose; /* VA 0x0050EBA8 */
extern GfxSpriteOptionProc volatile g_spriteOption; /* VA 0x0050EBAC */
extern GfxSpriteConfigureProc volatile g_spriteConfigure; /* VA 0x0050EBB0 */
extern GfxSpriteSetClipProc volatile g_spriteSetClip; /* VA 0x0050EBB4 */
extern GfxSpriteDrawListProc volatile g_spriteDrawList; /* VA 0x0050EBB8 */
extern GfxSpriteDrawProc volatile g_spriteDraw; /* VA 0x0050EBBC */
extern GfxSpriteHandleOpProc volatile g_spriteHandleOp; /* VA 0x0050EBC0 */
extern GfxSpriteUninstalled2Proc volatile g_spriteUninstalled56D60; /* VA 0x0050EBC4 */
extern GfxSpriteUninstalled1Proc volatile g_spriteUninstalled56D80; /* VA 0x0050EBC8 */
extern GfxSpriteUninstalled2Proc volatile g_spriteUninstalled56D90; /* VA 0x0050EBCC */
extern GfxSpriteUninstalled1Proc volatile g_spriteUninstalled56DB0; /* VA 0x0050EBD0 */
extern GfxSpriteCreateDescriptorProc volatile g_spriteCreateDescriptor; /* VA 0x0050EBD4 */
extern GfxSpriteImageOpProc volatile g_spriteImageOp; /* VA 0x0050EBD8 */
extern GfxSpriteFreeDescriptorProc volatile g_spriteFreeDescriptor; /* VA 0x0050EBDC */
extern GfxSpriteCopyDescriptorProc volatile g_spriteCopyDescriptor; /* VA 0x0050EBE0 */
extern GfxSpriteReservedProc volatile g_spriteReserved; /* VA 0x0050EBE4 */
extern GfxSpriteSetStateProc volatile g_spriteSetState; /* VA 0x0050EBE8 */
extern GfxSpriteGetStateProc volatile g_spriteGetState; /* VA 0x0050EBEC */

/*
 * @original Gfx_CloseDispatch (IGN_WIN.EXE @ 0x00456CA0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_CloseDispatch(void) {
    return g_spriteClose();
}

/*
 * @original Gfx_OptionDispatch (IGN_WIN.EXE @ 0x00456CB0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_OptionDispatch(unsigned int option) {
    return g_spriteOption(option);
}

/*
 * @original Gfx_ConfigureDispatch (IGN_WIN.EXE @ 0x00456CC0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_ConfigureDispatch(unsigned char *pixels, int stride, int width, int height, unsigned int option) {
    return g_spriteConfigure(pixels, stride, width, height, option);
}

/*
 * @original Gfx_SetClipDispatch (IGN_WIN.EXE @ 0x00456CF0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SetClipDispatch(int left, int top, int right, int bottom) {
    return g_spriteSetClip(left, top, right, bottom);
}

/*
 * @original Gfx_DrawListDispatch (IGN_WIN.EXE @ 0x00456D10, geputget.c)
 * @fidelity EXACT
 */
int Gfx_DrawListDispatch(const unsigned int *list) {
    return g_spriteDrawList(list);
}

/*
 * @original Gfx_DrawDispatch (IGN_WIN.EXE @ 0x00456D20, geputget.c)
 * @fidelity EXACT
 */
int Gfx_DrawDispatch(GfxSpriteHandle *handle, Point2D *position, const GfxSpriteTransform *transform) {
    return g_spriteDraw(handle, position, transform);
}

/*
 * @original Gfx_HandleOpDispatch (IGN_WIN.EXE @ 0x00456D40, geputget.c)
 * @fidelity EXACT
 */
GfxSpriteHandle *Gfx_HandleOpDispatch(const GfxSpriteDescriptor *descriptor, GfxSpriteHandle *handle) {
    return g_spriteHandleOp(descriptor, handle);
}

/*
 * @original Gfx_UninstalledDispatch_56D60 (IGN_WIN.EXE @ 0x00456D60, geputget.c)
 * @fidelity EXACT
 */
int Gfx_UninstalledDispatch_56D60(unsigned int arg0, unsigned int arg1) {
    return g_spriteUninstalled56D60(arg0, arg1);
}

/*
 * @original Gfx_UninstalledDispatch_56D80 (IGN_WIN.EXE @ 0x00456D80, geputget.c)
 * @fidelity EXACT
 */
int Gfx_UninstalledDispatch_56D80(unsigned int arg0) {
    return g_spriteUninstalled56D80(arg0);
}

/*
 * @original Gfx_UninstalledDispatch_56D90 (IGN_WIN.EXE @ 0x00456D90, geputget.c)
 * @fidelity EXACT
 */
int Gfx_UninstalledDispatch_56D90(unsigned int arg0, unsigned int arg1) {
    return g_spriteUninstalled56D90(arg0, arg1);
}

/*
 * @original Gfx_UninstalledDispatch_56DB0 (IGN_WIN.EXE @ 0x00456DB0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_UninstalledDispatch_56DB0(unsigned int arg0) {
    return g_spriteUninstalled56DB0(arg0);
}

/*
 * @original Gfx_ImageOpDispatch (IGN_WIN.EXE @ 0x00456DC0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_ImageOpDispatch(const GfxSpriteDescriptor *descriptor, int image_id) {
    return g_spriteImageOp(descriptor, image_id);
}

/*
 * @original Gfx_CreateDescriptorDispatch (IGN_WIN.EXE @ 0x00456DE0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_CreateDescriptorDispatch(GfxSpriteDescriptor *descriptor, int image_id) {
    return g_spriteCreateDescriptor(descriptor, image_id);
}

/*
 * @original Gfx_FreeDescriptorDispatch (IGN_WIN.EXE @ 0x00456E00, geputget.c)
 * @fidelity EXACT
 */
int Gfx_FreeDescriptorDispatch(GfxSpriteDescriptor *descriptor) {
    return g_spriteFreeDescriptor(descriptor);
}

/*
 * @original Gfx_CopyDescriptorDispatch (IGN_WIN.EXE @ 0x00456E10, geputget.c)
 * @fidelity EXACT
 */
int Gfx_CopyDescriptorDispatch(GfxSpriteDescriptor *descriptor, int image_id) {
    return g_spriteCopyDescriptor(descriptor, image_id);
}

/*
 * @original Gfx_ReservedDispatch (IGN_WIN.EXE @ 0x00456E30, geputget.c)
 * @fidelity EXACT
 */
int Gfx_ReservedDispatch(unsigned int option) {
    return g_spriteReserved(option);
}

/*
 * @original Gfx_GetStateDispatch (IGN_WIN.EXE @ 0x00456E40, geputget.c)
 * @fidelity EXACT
 */
int Gfx_GetStateDispatch(GfxSpriteState *state) {
    return g_spriteGetState(state);
}

/*
 * @original Gfx_SetStateDispatch (IGN_WIN.EXE @ 0x00456E50, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SetStateDispatch(const GfxSpriteState *state) {
    return g_spriteSetState(state);
}

/*
 * @original Gfx_InstallSpriteDispatch (IGN_WIN.EXE @ 0x00456E60, geputget.c)
 * @fidelity EXACT
 */
int Gfx_InstallSpriteDispatch(void) {
    g_spriteOpen = Gfx_SpriteOpenNative;
    g_spriteShutdown = Gfx_SpriteShutdownNative;
    g_spriteClose = Gfx_SpriteCloseNative;
    g_spriteOption = Gfx_SpriteOptionNative;
    g_spriteConfigure = Gfx_SpriteConfigureNative;
    g_spriteSetClip = Gfx_SpriteSetClipNative;
    g_spriteDrawList = Gfx_SpriteDrawListNative;
    g_spriteDraw = Gfx_DrawSpriteNative;
    g_spriteHandleOp = Gfx_SpriteHandleOpNative;
    g_spriteImageOp = Gfx_SpriteImageOpNative;
    g_spriteCreateDescriptor = Gfx_SpriteCreateDescriptorNative;
    g_spriteFreeDescriptor = Gfx_SpriteFreeDescriptorNative;
    g_spriteCopyDescriptor = Gfx_SpriteCopyDescriptorNative;
    g_spriteReserved = Gfx_SpriteReservedNative;
    g_spriteGetState = Gfx_SpriteGetStateNative;
    g_spriteSetState = Gfx_SpriteSetStateNative;
    Gfx_InitSpriteWorkspaceA();
    Gfx_InitSpriteWorkspaceB();
    Gfx_InitSpriteHandles();
    return 1;
}

/* Native graphics lifecycle entry points. */
/*
 * @original Gfx_SpriteOpenNative (IGN_WIN.EXE @ 0x00456F20, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteOpenNative(void) {
    return 1;
}

/*
 * @original Gfx_SpriteShutdownNative (IGN_WIN.EXE @ 0x00456F30, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteShutdownNative(void) {
    return 1;
}

/*
 * @original Gfx_SpriteCreateDescriptorNative (IGN_WIN.EXE @ 0x0045C920, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteCreateDescriptorNative(GfxSpriteDescriptor *descriptor, int image_id) {
    Gfx_CreateSpriteDescriptor(descriptor, image_id);
    return 1;
}

/*
 * @original Gfx_SpriteFreeDescriptorNative (IGN_WIN.EXE @ 0x0045C940, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteFreeDescriptorNative(GfxSpriteDescriptor *descriptor) {
    Gfx_FreeSpriteDescriptor(descriptor);
    return 1;
}

/*
 * @original Gfx_SpriteCopyDescriptorNative (IGN_WIN.EXE @ 0x0045C960, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteCopyDescriptorNative(GfxSpriteDescriptor *descriptor, int image_id) {
    Gfx_CopySpriteDescriptor(descriptor, image_id);
    return 1;
}

/*
 * @original Gfx_SpriteReservedNative (IGN_WIN.EXE @ 0x00461A80, geputget.c)
 * @fidelity EXACT
 */
int Gfx_SpriteReservedNative(unsigned int option) {
    (void)option;
    return 0;
}

/*
 * @original Gfx_Open (IGN_WIN.EXE @ 0x00456BC0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_Open(void) {
    if (g_surfaceOpen() == 0) {
        return 0;
    }
    return g_spriteOpen();
}

/*
 * @original Gfx_Rebuild (IGN_WIN.EXE @ 0x00456BE0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_Rebuild(void) {
    return g_surfaceRebuild();
}

/*
 * @original Gfx_Shutdown (IGN_WIN.EXE @ 0x00456BF0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_Shutdown(void) {
    if (g_surfaceShutdown() == 0) {
        return 0;
    }
    return g_spriteShutdown();
}
/* @original Gfx_ClearSurfaceNative (IGN_WIN.EXE @ 0x00456BB0, inferred graphics entry)
 * @fidelity EXACT */
int Gfx_ClearSurfaceNative(GfxSurfaceRecord *surface) {
    return g_surfaceClear(surface);
}

/* @original Gfx_PresentSurfaceNative (IGN_WIN.EXE @ 0x00456C90, inferred graphics entry)
 * @fidelity EXACT */
int Gfx_PresentSurfaceNative(GfxSurfaceRecord *surface) {
    return g_surfacePresent(surface);
}

/* @original Gfx_SetPaletteNative (IGN_WIN.EXE @ 0x00456C40, inferred graphics entry)
 * @fidelity EXACT */
int Gfx_SetPaletteNative(const unsigned char *rgb) {
    return g_surfaceSetPalette(rgb);
}

/* End native graphics lifecycle entry points. */

/*
 * @original Gfx_SpriteImageOpForwardNative (IGN_WIN.EXE @ 0x0045C900, original source unknown)
 * @fidelity EXACT
 */
int Gfx_SpriteImageOpForwardNative(const GfxSpriteDescriptor *descriptor, int image_id) {
    return Gfx_SpriteImageOpNative(descriptor, image_id);
}

/*
 * @original Gfx_SpriteReservedForwardNative (IGN_WIN.EXE @ 0x0045C980, original source unknown)
 * @fidelity EXACT
 */
int Gfx_SpriteReservedForwardNative(unsigned int option) {
    return Gfx_SpriteReservedNative(option);
}
