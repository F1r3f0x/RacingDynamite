/* Complete linked menu startup and page 21 -> scene path. Only normal
 * surface, sprite and keyboard callbacks are supplied by this fixture. */
#include "menu.h"
#include "resources.h"
#include "input_directinput.h"
#include <math.h>
#include <stdlib.h>

extern LPDIRECTINPUTDEVICEA volatile g_nativeKeyboardDevice;
struct MenuResourceGuard { uint8_t flags, untouched[3]; };
extern struct MenuResourceGuard g_menuResourceGuards[6];
static IDirectInputDeviceAVtbl methods;
static IDirectInputDeviceA keyboard = {&methods};
static uint8_t system_picture[0x20000], data[0x1f000];
static unsigned profile, event, handles;
static struct {
    uint32_t before;
    LisaObjectDescriptor objects[11];
    uint32_t after;
} checked;

static void fail(int id)
{
    printf("startup mismatch %d %u %u\n", id, profile, event);
    fflush(stdout);
    ExitProcess(181);
}
#define CHECK(condition, id) do { if (!(condition)) fail(id); } while (0)
static void write_file(const char *path, const void *bytes, unsigned n)
{
    FILE *f = fopen(path,"wb");
    CHECK(f && fwrite(bytes,1,n,f)==n && !fclose(f), 1);
}

static void create_data(void)
{
    static const char *const names[] = {
        "baltazar\\data\\bilar.pic", "baltazar\\data\\trk_spr.pic",
        "baltazar\\data\\ign_logo.pic", "baltazar\\data\\car_sel.pic",
        "baltazar\\data\\flaggor.pic"
    };
    static const unsigned sizes[] = {0x1e786, 0x1374f, 0x2685, 0x49b6, 0x978c};
    uint32_t table = 0x1357, end = 0x7878696c, mesh[5] = {1,0,3,4,12};
    uint32_t locations[56] = {11};
    unsigned i;
    uint8_t index = 0x5a;
    MenuPersistentSettings settings;
    CreateDirectoryA("baltazar",0);
    CreateDirectoryA("baltazar\\data",0);
    CreateDirectoryA("baltazar\\data\\TEXTURES",0);
    CreateDirectoryA("levels",0);
    CreateDirectoryA("levels\\canada",0);
    for (i=0; i<sizeof(data); ++i)
        data[i] = (uint8_t)(i*11+37+profile);
    for (i=0; i<5; ++i)
        write_file(names[i], data, sizes[i]+0x34e);
    write_file("baltazar\\data\\menu.col", data, 776);
    write_file("baltazar\\data\\menu.tab", data, 65536);
    write_file("baltazar\\data\\default.psq", &table, 4);
    write_file("baltazar\\data\\test.pfm", &end, 4);
    write_file("baltazar\\data\\menucar.plc", locations, sizeof(locations));
    write_file("baltazar\\data\\menucar.msh", mesh, sizeof(mesh));
    write_file("baltazar\\data\\menucar.tex", &index, 1);
    for (i=0; i<8; i++) {
        index=(uint8_t)(0x10+i);
        write_file(g_menuTextureFilePaths[i], &index, 1);
    }
    write_file("levels\\canada\\canada.SHD", data, 65536);
    if (profile) {
        memset(&settings, 0, sizeof(settings));
        settings.format_version = profile==2 ? 29 : 30;
        settings.difficulty_tier = 7;
        settings.menu_setting_player_count = 3;
        settings.screen_size = 2;
        write_file("ign_win.btz", &settings, profile==1 ? 1 : 1431);
    }
}

static void verify_engine(void)
{
    unsigned i;
    LisaCamera *camera = g_lisaCamera;
    void **owned = g_lisaOwnedAllocations;
    CHECK(camera && camera==g_menuCameraObject && camera->depth_bias==44, 2);
    CHECK(g_lisaOwnedAllocationCount==9 && owned && owned[0]==g_lisaVisibleObjects &&
          owned[1]==g_lisaVisibleSubmeshes && owned[2]==g_lisaDepthBuckets &&
          owned[3]==camera && owned[4]==g_lisaVertexStorage &&
          owned[5]==g_lisaDepthCommands && owned[6]==g_lisaTextureSheets &&
          owned[7]==g_lisaRasterPacketStorage && owned[8]==g_lisaSineBacking, 3);
    for (i=0; i<9; i++) CHECK(owned[i] && camera->render_pass_options[i]==1, 4);
    CHECK(camera->projection_scale_x==253 && camera->projection_scale_y==207 &&
          !camera->projection_mode && camera->zoom==1.0 &&
          camera->screen_center_x==160 && camera->screen_center_y==100, 5);
    CHECK(g_lisaMemoryTouchWordCount==6 &&
          g_lisaMemoryTouchRegions[0].base==owned[2] && g_lisaMemoryTouchRegions[0].sample_span==6800 &&
          g_lisaMemoryTouchRegions[1].base==owned[6] && g_lisaMemoryTouchRegions[1].sample_span==4000 &&
          g_lisaMemoryTouchRegions[2].base==owned[8] && g_lisaMemoryTouchRegions[2].sample_span==10800, 6);
    for (i=0; i<6200; i++) CHECK(!g_lisaDepthBuckets[i], 7);
    CHECK(g_lisaCosineBacking==g_lisaSineBacking+900, 8);
    for (i=0; i<8100; i++) {
        double radians = ((int)i-1800)*0.0017453292519943296;
        CHECK(fabs(g_lisaSineBacking[i]-sin(radians))<0.0000001, 9);
    }
}

static int rebuild(void)
{
    CHECK(event==0, 10);
    verify_engine();
    ++event;
    return 1;
}

static int palette(const unsigned char *rgb)
{
    CHECK(event==1 && rgb==g_menuActivePalette && !memcmp(rgb,data+8,768), 11);
    ++event;
    return 1;
}

static int configure(unsigned char *pixels, int stride, int width, int height, unsigned option)
{
    CHECK(event==2 && pixels==g_menuFrameBuffer && stride==320 &&
          width==320 && height==200 && option==8, 12);
    ++event;
    return 1;
}

static int copy(const unsigned char *pixels, int stride, int x, int y, int w, int h,
                GfxSurfaceRecord *surface, int dx, int dy)
{
    CHECK(event==3 && pixels==g_menuFrameBuffer && stride==320 && !x && !y &&
          !dx && !dy && w==320 && h==200 && surface, 13);
    ++event;
    return 1;
}

static int present(GfxSurfaceRecord *surface)
{
    CHECK(event==4 && surface, 14);
    ++event;
    return 1;
}

static HRESULT WINAPI poll(LPDIRECTINPUTDEVICEA device, DWORD size,
                            DIDEVICEOBJECTDATA *records, LPDWORD count, DWORD flags)
{
    CHECK(event==5 && device==&keyboard && *count==32 && !flags, 15);
    ++event;
    *count=0;
    return 0;
}

static int restore(void)
{
    unsigned i;
    CHECK(event==6 && g_menuPalette!=g_menuActivePalette &&
          !memcmp(g_menuPalette,data+8,768), 16);
    for (i=0; i<768; i++)
        CHECK(!g_menuPaletteData[i] && g_menuPaletteBufferPrimary[i]==255, 17);
    CHECK(!memcmp(g_menuCarsPic,data+0x34e,0x1e786) &&
          !memcmp(g_menuTrackSprPic,data+0x34e,0x1374f) &&
          !memcmp(g_menuLogoPic,data+0x34e,0x2685) &&
          !memcmp(g_menuCarSelPic,data+0x34e,0x49b6) &&
          !memcmp(g_menuFlagsPic,data+0x34e,0x978c), 18);
    ++event;
    return 1;
}

static GfxSpriteHandle *sprite(const GfxSpriteDescriptor *d, GfxSpriteHandle *old)
{
    unsigned n = handles++;
    const volatile SpriteDesc *s = &g_menuSpriteDesc;
    CHECK(event==7 && d==(const GfxSpriteDescriptor *)s && !old && n<16, 19);
    CHECK(g_menuPageRuntime.route_count==25, 20);
    if (n==0)
        CHECK(s->width==173 && s->height==57 && s->stride==173 && s->pixels==g_menuLogoPic, 21);
    else if (n==1)
        CHECK(s->width==253 && s->height==58 && s->stride==256 && s->pixels==system_picture+0xfb4e, 22);
    else if (n==2)
        CHECK(s->width==126 && s->height==106 && s->stride==256 && s->pixels==system_picture+0x1354e, 23);
    else if (n==15)
        CHECK(s->width==255 && s->height==74 && s->stride==255 && s->pixels==g_menuCarSelPic, 24);
    else {
        unsigned index = n-3;
        CHECK(s->width==51 && s->height==44 && s->stride==256 &&
              s->pixels==system_picture+0x34e+(index/4)*0x2c00+(index%4)*51 &&
              s->field_18==0x1900 && s->field_1c==0x1600, 25);
    }
    return (GfxSpriteHandle *)(0x12340000u+n);
}

static void startup(void)
{
    unsigned i;
    create_data();
    g_menuAudioEnabled=0;
    g_soundInitialized=0;
    g_menuLoadSettingsFlag=0;
    g_menuLanguageIndex=0;
    g_pSysGfxPic=system_picture;
    g_lisaMemoryTouchWordCount=0;
    g_surfaceRebuild=rebuild;
    g_surfaceSetPalette=palette;
    g_surfaceCopyPixels=copy;
    g_surfacePresent=present;
    g_surfaceRestore=restore;
    g_spriteHandleOp=sprite;
    g_spriteConfigure=configure;
    methods.GetDeviceData=poll;
    g_nativeKeyboardDevice=&keyboard;
    handles=event=0;
    g_menuPageRedrawRequired=0;
    for (i=0; i<6; ++i) {
        g_menuResourceGuards[i].flags=(uint8_t)(profile*85);
        memset(g_menuResourceGuards[i].untouched,0xc5,3);
    }
    CHECK(Menu_InitMenuData()==1, 26);
    CHECK(event==7 && handles==16 && g_menuPageRedrawRequired==1, 27);
    CHECK(g_lisaOwnedAllocationCount==12 && g_lisaNextFreeObjectSlot==g_lisaFreeObjectSlots &&
          !g_menuCameraObject->render_pass_options[1], 28);
    CHECK(g_menuSpriteHandleLogo==0x12340000 && g_menuSpriteHandleSecondary==0x12340001 &&
          g_menuSpriteHandleTertiary==0x12340002 && g_menuSpriteHandlePrimary==0x1234000f, 29);
    for (i=0; i<12; ++i) CHECK(g_menuSpriteArray[i]==0x12340003+i, 30);
    CHECK(g_menuPageRuntime.root_page && g_menuPageRuntime.screen_width==320 &&
          g_menuPageRuntime.screen_height==200 && g_menuPageRuntime.center_flag==1 &&
          g_menuPageRuntime.remember_selection==1 && g_menuVehiclePreviewFirstFrame==1, 31);
    for (i=0; i<6; ++i) {
        CHECK(g_menuResourceGuards[i].flags==255 &&
              g_menuResourceGuards[i].untouched[0]==0xc5 &&
              g_menuResourceGuards[i].untouched[1]==0xc5 &&
              g_menuResourceGuards[i].untouched[2]==0xc5, 32);
        CHECK(g_menuLocalizedPages.tables[i] && g_menuLocalizedPages.items[i][0], 33);
    }
    if (profile==3)
        CHECK(g_menuDifficultyTier==3 && g_menuSettingPlayerCount==3 && g_menuLapCount==1, 34);
    else
        CHECK(g_menuDifficultyTier!=7 && g_menuLapCount==(int)(3u-(uint32_t)g_menuInverseLapCount), 35);
    if (profile==1) CHECK((uint8_t)g_menuSettingsFormatVersion==30,36);
}

static void scene(void)
{
    unsigned i;
    LisaCamera *camera=g_menuCameraObject;
    LisaTextureBinding *binding;
    checked.before=checked.after=0x5a176f35;
    memset(checked.objects,0xaa,sizeof(checked.objects));
    g_menuModelObjects=checked.objects;
    g_menuModelBufferSizeA=24;
    g_menuModelBufferSizeB=16;
    g_menuMemoryPool=42;
    g_menuShadeTablePtr=0; /* use the single-plane texture path */
    g_menuPageRuntime.saved_current_page=(uint32_t)g_menuItemPointers[21];
    g_menuSettingPlayerCount=4;
    g_menuSettingPlayerMode=0;
    g_menuSettingDifficulty=0;
    g_menuTimer850.value=0.0;
    g_menuTimer598.value=0.0;
    g_menuScriptSeqIndex=g_menuScriptFrameOffset=137;
    g_menuPreviewPhase.value=1.0;
    (void)Menu_ProcessPageKey(28,6);
    CHECK(camera->position[0]==1000.0 && camera->position[1]==1100.0 &&
          camera->position[2]==800.0, 37);
    CHECK(camera->target_position[0]==1000 && camera->target_position[1]==1000 &&
          camera->target_position[2]==1000 && !camera->target_roll &&
          camera->screen_center_x==160 && camera->zoom==1.0, 38);
    CHECK(g_menuScriptTableByteSize==4 && g_menuScriptModelByteSize==4 &&
          g_menuCarPlacementByteSize==224 && g_menuCarMeshByteSize==20 && g_menuCarTextureByteSize==1, 39);
    CHECK(!g_menuScriptSeqIndex && !g_menuScriptFrameOffset && !g_menuPreviewPhase.value, 40);
    CHECK(checked.before==0x5a176f35 && checked.after==0x5a176f35 &&
          g_lisaNextFreeObjectSlot==g_lisaFreeObjectSlots+11 && g_menuAvailableCarCount==11, 41);
    for (i=0; i<11; i++) {
        LisaObjectDescriptor *d=&checked.objects[i];
        LisaSpatialObject *o=g_lisaFreeObjectSlots[i];
        CHECK(d->object==o && o->self==o && o->radius==13 && !o->auxiliary &&
              o->mesh==(LisaObjectMesh *)g_menuCarMeshBuffer, 42);
        CHECK(d->position_x==1000 && d->position_y==1000 && d->position_z==1000 &&
              !d->parameter_x && !d->parameter_y && !d->parameter_z && !d->runtime_state, 43);
    }
    CHECK(g_lisaOwnedAllocationCount==13, 44);
    binding=(LisaTextureBinding *)g_lisaOwnedAllocations[12];
    CHECK(binding && g_lisaTextureSheets[0]==(uint8_t *)binding->expanded_planes &&
          binding->expanded_planes[0]==(uint8_t *)(((uint32_t)g_menuCarTextureRawBuffer+65535u)&~65535u) &&
          *binding->expanded_planes[0]==0x5a, 45);
    for (i=0; i<5; ++i) CHECK(binding->mip_levels[i]==binding->expanded_planes[0], 46);
    for (i=0; i<8; ++i) CHECK(g_menuTexturePages[i] && g_menuTexturePages[i][0]==0x10+i, 47);
    CHECK(!memcmp(g_menuShadeLookupPages[0],data,65536) && g_menuModelChunkTable, 48);
}

int main(void)
{
    for (profile=0; profile<4; ++profile)
        startup();
    scene();
    puts("startup scenarios 4; scene via page 21");
    return 0;
}
