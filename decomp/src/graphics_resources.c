/* The C++ trial retains the current C ABI; historical language is unknown. */
#ifdef __cplusplus
extern "C" {
#endif
/* Windows sprite resources and primitive state; original translation unit unknown. */
#include "geputget.h"
#include <string.h>

extern void *malloc(unsigned int size);
extern void free(void *pointer);

/* Flags are file-backed zero words; reset/pointer words are separate BSS
 * storage. Allocations remain owned by these workspaces across reinitialization.
 * A nonzero flag retains all pointers, even after an unchecked allocation failure. */
volatile uint32_t g_spriteWorkspaceAAllocated = 0;
extern volatile uint32_t g_spriteWorkspaceACount;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceABuffer0;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceABuffer1;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceABuffer2;
volatile uint32_t g_spriteWorkspaceBAllocated = 0;
extern volatile uint32_t g_spriteWorkspaceBCount;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceBBuffer0;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceBBuffer1;
extern GfxSpriteWorkspaceBuffer *volatile g_spriteWorkspaceBBuffer2;

/* Authenticated native views; unknown surrounding storage remains separate. */
typedef char Gfx_ResourcePointerSize[(sizeof(void *) == 4) ? 1 : -1];
typedef char Gfx_ResourceHandleSize[(sizeof(GfxSpriteHandle) == 12) ? 1 : -1];
typedef char Gfx_ResourceHandleId[(offsetof(GfxSpriteHandle, image_id) == 0) ? 1 : -1];
typedef char Gfx_ResourceHandleX[(offsetof(GfxSpriteHandle, origin_x) == 4) ? 1 : -1];
typedef char Gfx_ResourceHandleY[(offsetof(GfxSpriteHandle, origin_y) == 8) ? 1 : -1];
typedef char Gfx_ResourceDescriptorSize[(sizeof(GfxSpriteDescriptor) == 64) ? 1 : -1];
typedef char Gfx_ResourcePointerTableSize[(sizeof(GfxPointerTable) == 16) ? 1 : -1];
typedef char Gfx_ResourcePointerCapacity[(offsetof(GfxPointerTable, capacity) == 8) ? 1 : -1];
typedef char Gfx_ResourcePointerRecords[(offsetof(GfxPointerTable, records) == 12) ? 1 : -1];
typedef char Gfx_ResourcePairSize[(sizeof(GfxPairStorageControl) == 16) ? 1 : -1];
typedef char Gfx_ResourcePairLimit[(offsetof(GfxPairStorageControl, limit) == 8) ? 1 : -1];
typedef char Gfx_ResourcePairStorage[(offsetof(GfxPairStorageControl, storage) == 12) ? 1 : -1];
typedef char Gfx_ResourceNamedViewSize[(sizeof(GfxNamedPrimitiveDefault) == 37) ? 1 : -1];
typedef char Gfx_ResourceNamedScalars[(offsetof(GfxNamedPrimitiveDefault, scalar_bits) == 12) ? 1 : -1];
typedef char Gfx_ResourceNamedOpaque[(offsetof(GfxNamedPrimitiveDefault, opaque28) == 28) ? 1 : -1];
typedef char Gfx_ResourceNamedFlag[(offsetof(GfxNamedPrimitiveDefault, flag) == 32) ? 1 : -1];
typedef char Gfx_ResourceNamedParameters[(offsetof(GfxNamedPrimitiveDefault, parameters) == 33) ? 1 : -1];
typedef char Gfx_ResourcePackingNodeSize[(sizeof(GfxSpritePackingNode) == 24 &&
    offsetof(GfxSpritePackingNode, range_start) == 0 &&
    offsetof(GfxSpritePackingNode, range_end) == 4 &&
    sizeof(((GfxSpritePackingNode *)0)->range_start) == 4 &&
    sizeof(((GfxSpritePackingNode *)0)->range_end) == 4 &&
    GFX_SPRITE_PACKING_BUCKET_COUNT == 257) ? 1 : -1];
typedef char Gfx_ResourcePackingPixels[(offsetof(GfxSpritePackingNode, pixels) == 8) ? 1 : -1];
typedef char Gfx_ResourcePackingChildren[(offsetof(GfxSpritePackingNode, children) == 12) ? 1 : -1];
typedef char Gfx_ResourcePackingPrevious[(offsetof(GfxSpritePackingNode, previous) == 16) ? 1 : -1];
typedef char Gfx_ResourcePackingNext[(offsetof(GfxSpritePackingNode, next) == 20) ? 1 : -1];
typedef char Gfx_ResourceBucketSize[(sizeof(GfxSpritePackingBucket) == 8) ? 1 : -1];
typedef char Gfx_ResourceBucketNode[(offsetof(GfxSpritePackingBucket, node) == 4) ? 1 : -1];
typedef char Gfx_ResourceHandlePoolSize[(sizeof(g_nativeSpriteHandles) == 24000) ? 1 : -1];
typedef char Gfx_ResourceFreeListSize[(sizeof(g_nativeSpriteFreeList) == 8000) ? 1 : -1];
typedef char Gfx_ResourceBucketTableSize[(sizeof(g_spritePackingBuckets) == 1028) ? 1 : -1];
typedef char Gfx_ResourceSineTableSize[(sizeof(g_nativeSineTable) == 16384) ? 1 : -1];


/*
 * @original Gfx_InitSpriteWorkspaceA (IGN_WIN.EXE @ 0x0045D840, geputget.c)
 * @fidelity EXACT
 */
void Gfx_InitSpriteWorkspaceA(void) {
    g_spriteWorkspaceACount = 0;
    if (g_spriteWorkspaceAAllocated == 0) {
        g_spriteWorkspaceABuffer0 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceABuffer1 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceABuffer2 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceAAllocated = 1;
    }
}

/*
 * @original Gfx_InitSpriteWorkspaceB (IGN_WIN.EXE @ 0x0045C9F0, geputget.c)
 * @fidelity EXACT
 */
void Gfx_InitSpriteWorkspaceB(void) {
    g_spriteWorkspaceBCount = 0;
    if (g_spriteWorkspaceBAllocated == 0) {
        g_spriteWorkspaceBBuffer0 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceBBuffer1 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceBBuffer2 = (GfxSpriteWorkspaceBuffer *)malloc(0x20D8);
        g_spriteWorkspaceBAllocated = 1;
    }
}

/* Statically owned handle pool and copied descriptor views. The default record
 * is loader-zeroed, then RVA 0x611D0 writes only words 0..6; remaining words
 * must survive subsequent initialization. Image records/table belong to the
 * unreconstructed image allocator, not this copy helper. */
extern GfxSpriteHandle *volatile g_nativeSpriteFreeList[GFX_SPRITE_HANDLE_COUNT];
extern volatile GfxSpriteHandle g_nativeSpriteHandles[GFX_SPRITE_HANDLE_COUNT];
extern GfxSpriteHandle *volatile *volatile g_nativeSpriteFreeCursor;
extern volatile GfxSpriteDescriptor g_nativeSpriteScratch;
extern volatile GfxSpriteDescriptor g_nativeSpriteDefault;
const char g_nativeSpriteDefaultName[] = "default"; /* VA 0x004BACF8 */
extern volatile GfxPointerTable g_nativeImageControl; /* VA 0x00520380..8C */
extern volatile GfxSpritePackingNode g_spritePackingTemplate;
extern GfxSpritePackingBucket *volatile g_spritePackingBuckets[GFX_SPRITE_PACKING_BUCKET_COUNT];
extern GfxSpritePackingNode *volatile g_spritePackingPages;

extern volatile GfxPointerTable g_nativeEmptyControl; /* VA 0x0051FD00 */
extern volatile GfxPointerTable g_nativePrimitiveControl; /* VA 0x0051FE98 */
extern volatile GfxPointerTable g_nativeNamedControl; /* VA 0x005203B8 */
extern volatile GfxPointerTable g_nativeSecondaryControl; /* VA 0x00520360 */
extern volatile GfxPointerTable g_nativeLineControl; /* VA 0x0051FE30 */
extern volatile GfxPointerTable g_nativePrimitiveRecordControl; /* VA 0x0051FC88 */
extern volatile GfxPointerTable g_nativeAuxiliaryControl; /* VA 0x005203A0 */
extern volatile GfxPairStorageControl g_nativeGraphicsPairStorage; /* VA 0x0051FC20 */
extern volatile GfxPairStorageControl g_nativeNamedPairStorage; /* VA 0x00520370 */
extern volatile unsigned char g_nativeNamedPrimitiveDefault[77]; /* VA 0x0051AAE0..AB2C */
extern volatile uint32_t g_nativeSecondaryDefaultWords[11]; /* VA 0x0051FBC8..FBF0 */

/* File-backed binary64 sine constants; volatile reads retain the original
 * arithmetic sequence under the provisional x87 compiler contract. */
volatile const double g_nativeSineStep = 0.000244140625; /* VA 0x0047AF48 */
volatile const double g_nativeSineFullCircle = 6.283192; /* VA 0x0047AF50 */
volatile const double g_nativeSineAmplitude = 2147418112.0; /* VA 0x0047AF58 */
extern volatile int32_t g_nativeSineTable[4096]; /* VA 0x0051BB60 */

/*
 * @original Gfx_InitPairStorageControl (IGN_WIN.EXE @ 0x00463AB0, inferred geputget.c)
 * @fidelity EXACT
 */
uint32_t *Gfx_InitPairStorageControl(GfxPairStorageControl *control) {
    volatile GfxPairStorageControl *view;
    uint32_t *storage;
    int32_t offset;

    view = control;
    view->storage = (uint32_t *)Gfx_AllocBytes(128u);
    for (offset = 0; offset < 128; offset += 8) {
        storage = view->storage;
        *(volatile uint32_t *)((char *)storage + offset) = 0;
        storage = view->storage;
        *(volatile uint32_t *)((char *)storage + offset + 4) = 0;
    }
    view->limit = 15u;
    view->opaque_prefix[1] = 0;
    view->opaque_prefix[0] = 16u;
    return storage;
}

/*
 * @original Gfx_InitGraphicsPairStorage (IGN_WIN.EXE @ 0x0045F490, inferred geputget.c)
 * @fidelity EXACT
 */
uint32_t *Gfx_InitGraphicsPairStorage(void) {
    return Gfx_InitPairStorageControl((GfxPairStorageControl *)&g_nativeGraphicsPairStorage);
}

/*
 * @original Gfx_EnablePrimitiveControl (IGN_WIN.EXE @ 0x004607C0, inferred geputget.c)
 * @fidelity EXACT
 */
void Gfx_EnablePrimitiveControl(void) {
    g_nativePrimitiveControl.opaque_prefix[0] = 1u;
}

/*
 * @original Gfx_InitSecondaryDefaultWords (IGN_WIN.EXE @ 0x0045F640, inferred geputget.c)
 * @fidelity EXACT
 */
int Gfx_InitSecondaryDefaultWords(void) {
    g_nativeSecondaryDefaultWords[0] = 0;
    g_nativeSecondaryDefaultWords[2] = 0;
    g_nativeSecondaryDefaultWords[1] = 0;
    g_nativeSecondaryDefaultWords[3] = 0;
    g_nativeSecondaryDefaultWords[4] = 0;
    g_nativeSecondaryDefaultWords[6] = 0;
    g_nativeSecondaryDefaultWords[5] = 0;
    g_nativeSecondaryDefaultWords[7] = 0;
    g_nativeSecondaryDefaultWords[8] = 0;
    g_nativeSecondaryDefaultWords[9] = 0;
    g_nativeSecondaryControl.opaque_prefix[0] = 1u;
    g_nativeSecondaryDefaultWords[10] = 0;
    return 0;
}

/*
 * @original Gfx_InitPrimitiveLineControl (IGN_WIN.EXE @ 0x0045FA50, inferred geputget.c)
 * @fidelity EXACT
 */
void Gfx_InitPrimitiveLineControl(void) {
    g_nativeLineControl.opaque_prefix[0] = 8u;
}

/*
 * @original Gfx_InitNamedPrimitiveDefault (IGN_WIN.EXE @ 0x00460B50, inferred geputget.c)
 * @fidelity EXACT
 */
/* Native allocation/zero-register/publication schedule; C hoists EBX or the
 * outgoing argument across field faults. See windows_gfx_named_initialization_matching.md.
 * Existing packed37-byte view and 12/28/32/33 field assertions remain. */
__declspec(naked)
uint32_t *Gfx_InitNamedPrimitiveDefault(void) {
    __asm {
        push ebx
        push offset g_nativeNamedPairStorage
        call Gfx_InitPairStorageControl
        mov dword ptr [g_nativeNamedPrimitiveDefault], offset g_nativeSpriteDefaultName
        mov dword ptr [g_nativeNamedPrimitiveDefault+12], 3f800000h
        add esp, 4
        xor ebx, ebx
        mov dword ptr [g_nativeNamedPrimitiveDefault+28], ebx
        mov dword ptr [g_nativeNamedPrimitiveDefault+4], ebx
        push 16
        mov byte ptr [g_nativeNamedPrimitiveDefault+32], bl
        mov dword ptr [g_nativeNamedPrimitiveDefault+24], 3ecccccdh
        mov dword ptr [g_nativeNamedPrimitiveDefault+20], 3f000000h
        mov dword ptr [g_nativeNamedPrimitiveDefault+16], 3dcccccDh
        call Gfx_AllocBytes
        add esp, 4
        mov dword ptr [g_nativeNamedPrimitiveDefault+33], eax
        mov dword ptr [eax], 12
        mov [eax+4], ebx
        mov dword ptr [eax+8], 4095
        mov [eax+12], ebx
        pop ebx
        mov dword ptr [g_nativeNamedControl], 1
        ret
    }
}

/*
 * @original Gfx_InitPrimitiveState (IGN_WIN.EXE @ 0x0045E610, inferred geputget.c)
 * @fidelity EXACT
 */
void Gfx_InitPrimitiveState(void) {
    g_nativeEmptyControl.opaque_prefix[0] = 0;
    g_nativeEmptyControl.opaque_prefix[1] = 0;
    g_nativeEmptyControl.capacity = 0;
    g_nativeEmptyControl.records = 0;
    /* Explicit aggregate copies retain the native bulk-copy operations and
     * allow the same owner to be tested with the C++ frontend. */
    memcpy((void *)&g_nativePrimitiveControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativeNamedControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativeSecondaryControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativeLineControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativePrimitiveRecordControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativeAuxiliaryControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    memcpy((void *)&g_nativeImageControl, (const void *)&g_nativeEmptyControl, sizeof(GfxPointerTable));
    Gfx_InitGraphicsPairStorage();
    Gfx_InitSineTable();
    Gfx_InitDefaultSpriteDescriptor();
    Gfx_InitSpritePackingState();
    Gfx_EnablePrimitiveControl();
    Gfx_InitSecondaryDefaultWords();
    Gfx_InitPrimitiveLineControl();
    Gfx_InitNamedPrimitiveDefault();
}

/*
 * @original Gfx_InitDefaultSpriteDescriptor (IGN_WIN.EXE @ 0x004611D0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_InitDefaultSpriteDescriptor(void) {
    g_nativeSpriteDefault.words[0] = (uint32_t)g_nativeSpriteDefaultName;
    g_nativeSpriteDefault.words[1] = 0;
    g_nativeSpriteDefault.words[2] = 0;
    g_nativeSpriteDefault.words[3] = 0;
    g_nativeSpriteDefault.words[4] = 0;
    g_nativeSpriteDefault.words[5] = 0;
    g_nativeSpriteDefault.words[6] = 0;
    g_nativeNextImageId = 1;
    return 0;
}

/*
 * @original Gfx_InitSpritePackingState (IGN_WIN.EXE @ 0x004614D0, geputget.c)
 * @fidelity EXACT
 */
/* Native register/publication and REP scheduling exception after complete-unit
 * C trials. Keep the original stores, saved EDI and caller DF; see
 * windows_gfx_resource_c_scheduling.md. */
__declspec(naked)
int Gfx_InitSpritePackingState(void) {
    __asm {
        push edi
        xor edx, edx
        mov dword ptr [g_spritePackingTemplate+16], edx
        mov dword ptr [g_spritePackingTemplate+20], edx
        mov edi, offset g_spritePackingBuckets
        mov dword ptr [g_spritePackingTemplate+12], edx
        xor eax, eax
        mov ecx, 257
        mov dword ptr [g_spritePackingTemplate], edx
        mov dword ptr [g_spritePackingTemplate+4], edx
        mov dword ptr [g_spritePackingTemplate+8], edx
        rep stosd
        pop edi
        mov g_spritePackingPages, edx
        ret
    }
}

/*
 * @original Gfx_LinkSpritePackingNode (IGN_WIN.EXE @ 0x00461690, geputget.c)
 * @fidelity EXACT
 */
GfxSpritePackingNode *Gfx_LinkSpritePackingNode(GfxSpritePackingNode *previous,
    GfxSpritePackingNode *current, GfxSpritePackingNode *next) {
    ((volatile GfxSpritePackingNode *)current)->next = next;
    ((volatile GfxSpritePackingNode *)current)->previous = previous;
    if (previous) {
        ((volatile GfxSpritePackingNode *)previous)->next = current;
    }
    if (next) {
        ((volatile GfxSpritePackingNode *)next)->previous = current;
    }
    return previous;
}

/*
 * @original Gfx_AllocBytes (IGN_WIN.EXE @ 0x0045F4A0, geputget.c)
 * @fidelity EXACT
 */
void *Gfx_AllocBytes(uint32_t size) {
    if (size == 0) {
        return 0;
    }
    return malloc(size);
}

/*
 * @original Gfx_AllocAlignedBytes (IGN_WIN.EXE @ 0x00461840, geputget.c)
 * @fidelity EXACT
 */
unsigned char *Gfx_AllocAlignedBytes(uint32_t size, uint32_t alignment) {
    uint32_t allocation;
    uint32_t remainder;
    uint32_t header;

    allocation = (uint32_t)Gfx_AllocBytes(size + alignment + 4u);
    remainder = (allocation + 4u) % alignment;
    header = allocation - remainder;
    *(volatile uint32_t *)(header + alignment) = allocation;
    /* Keep saved registers and the DIV result live until this unchecked
     * store completes. This VC4.2 scheduling boundary emits no instruction. */
    __asm { }
    header += 4u;
    return (unsigned char *)(header + alignment);
}

/*
 * @original Gfx_FreeBytes (IGN_WIN.EXE @ 0x0045F8B0, geputget.c)
 * @fidelity EXACT
 */
void Gfx_FreeBytes(void *pointer) {
    if (pointer != 0) {
        free(pointer);
    }
}

/*
 * @original Gfx_FreeAlignedBytes (IGN_WIN.EXE @ 0x00461A60, geputget.c)
 * @fidelity EXACT
 */
void Gfx_FreeAlignedBytes(unsigned char *pointer) {
    uint32_t allocation;

    allocation = *(const volatile uint32_t *)((uint32_t)pointer - 4u);
    Gfx_FreeBytes((void *)allocation);
}

/*
 * @original Gfx_AddSpritePackingPage (IGN_WIN.EXE @ 0x004617E0, geputget.c)
 * @fidelity EXACT
 */
void *Gfx_AddSpritePackingPage(void) {
    volatile GfxSpritePackingNode *page;
    GfxSpritePackingNode *repair;
    unsigned char *result;

    page = (GfxSpritePackingNode *)Gfx_AllocBytes(24u);
    memcpy((void *)page, (const void *)&g_spritePackingTemplate, sizeof(GfxSpritePackingNode));
    page->next = g_spritePackingPages;
    result = Gfx_AllocAlignedBytes(0x10000u, 0x10000u);
    page->pixels = result;
    if (g_spritePackingPages != 0) {
        repair = g_spritePackingPages;
        ((volatile GfxSpritePackingNode *)repair)->previous =
            (GfxSpritePackingNode *)page;
        result = (unsigned char *)repair;
    }
    g_spritePackingPages = (GfxSpritePackingNode *)page;
    return result;
}

/*
 * @original Gfx_FindSpritePackingGap (IGN_WIN.EXE @ 0x00461870, geputget.c)
 * @fidelity EXACT
 */
GfxSpritePackingNode *Gfx_FindSpritePackingGap(int32_t size,
    GfxSpritePackingNode *first) {
    const volatile GfxSpritePackingNode *current;
    GfxSpritePackingNode *next;
    uint32_t limit;
    uint32_t gap;

    if (first == 0) {
        return (GfxSpritePackingNode *)0xFFFFFFFFu;
    }
    current = first;
    if ((int32_t)current->range_start >= size) {
        return (GfxSpritePackingNode *)0xFFFFFFFFu;
    }
    do {
        next = current->next;
        limit = 256u;
        if (next != 0) {
            limit = ((const volatile GfxSpritePackingNode *)next)->range_start;
        }
        if ((int32_t)(limit - current->range_end) < size) {
            current = next;
        } else {
            return (GfxSpritePackingNode *)current;
        }
    } while (current != 0);
    return 0;
}

/*
 * @original Gfx_AddSpritePackingBucket (IGN_WIN.EXE @ 0x004616C0, geputget.c)
 * @fidelity EXACT
 */
/* Complete native bucket/read/copy/publication schedule after whole-owner C
 * trials; see windows_gfx_packing_bucket_matching.md. This borrowed frame
 * view allocates no backing storage. */
typedef struct GfxPackingBucketFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    GfxSpritePackingNode *node;
    void *return_address;
    int32_t size;
    GfxSpritePackingNode *first_page;
} GfxPackingBucketFrame;
enum {
    BUCKET_LOCAL_BYTES = sizeof(((GfxPackingBucketFrame *)0)->node),
    BUCKET_PAGE_AFTER_TWO_SAVES = offsetof(GfxPackingBucketFrame, first_page) -
        2 * sizeof(uint32_t),
    BUCKET_SIZE = offsetof(GfxPackingBucketFrame, size),
    BUCKET_NODE = offsetof(GfxPackingBucketFrame, node),
    BUCKET_WORD = sizeof(uint32_t),
    BUCKET_NODE_BYTES = sizeof(GfxSpritePackingNode),
    BUCKET_NODE_WORDS = sizeof(GfxSpritePackingNode) / sizeof(uint32_t),
    BUCKET_BYTES = sizeof(GfxSpritePackingBucket)
};
typedef char Gfx_PackingBucketFrameLayout[(
    sizeof(GfxPackingBucketFrame)==32 &&
    offsetof(GfxPackingBucketFrame,saved_ebp)==0 &&
    offsetof(GfxPackingBucketFrame,saved_edi)==4 &&
    offsetof(GfxPackingBucketFrame,saved_esi)==8 &&
    offsetof(GfxPackingBucketFrame,saved_ebx)==12 &&
    offsetof(GfxPackingBucketFrame,node)==16 &&
    offsetof(GfxPackingBucketFrame,return_address)==20 &&
    offsetof(GfxPackingBucketFrame,size)==24 &&
    offsetof(GfxPackingBucketFrame,first_page)==28 &&
    sizeof(GfxSpritePackingNode)==24 && sizeof(GfxSpritePackingBucket)==8 &&
    sizeof(void *)==4 && sizeof(uint32_t)==4) ? 1 : -1];
__declspec(naked)
GfxSpritePackingBucket *Gfx_AddSpritePackingBucket(int32_t size,
    GfxSpritePackingNode *first_page) {
    __asm {
        sub esp, BUCKET_LOCAL_BYTES
        push ebx
        push esi
        mov ebx, [esp+BUCKET_PAGE_AFTER_TWO_SAVES]
        push edi
        push ebp
bucket_initial:
        test ebx, ebx
        jne bucket_search
        call Gfx_AddSpritePackingPage
        mov ebx, dword ptr g_spritePackingPages
        jmp bucket_initial
bucket_scan:
        test ebx, ebx
        je bucket_exhausted
bucket_search:
        mov eax, [ebx+12]
        mov ecx, [esp+BUCKET_SIZE]
        push eax
        push ecx
        call Gfx_FindSpritePackingGap
        add esp, 2*BUCKET_WORD
        mov ebp, eax
        test ebp, ebp
        jne bucket_allocate
        mov ebx, [ebx+20]
        jmp bucket_scan
bucket_allocate:
        push BUCKET_NODE_BYTES
        cmp ebp, -1
        jne bucket_interior
        mov esi, offset g_spritePackingTemplate
        call Gfx_AllocBytes
        mov [esp+BUCKET_NODE+BUCKET_WORD], eax
        add esp, BUCKET_WORD
        mov edi, eax
        mov ecx, BUCKET_NODE_WORDS
        rep movsd
        mov eax, [esp+BUCKET_NODE]
        mov ecx, [esp+BUCKET_SIZE]
        mov edx, [esp+BUCKET_NODE]
        mov [eax+4], ecx
        mov ecx, [ebx+8]
        mov eax, [eax]
        shl eax, 8
        add ecx, eax
        mov [edx+8], ecx
        mov eax, [ebx+12]
        mov [edx+20], eax
        test eax, eax
        je bucket_prefix_publish
        mov [eax+16], edx
bucket_prefix_publish:
        mov edx, [esp+BUCKET_NODE]
        mov [ebx+12], edx
        jmp bucket_record
bucket_exhausted:
        call Gfx_AddSpritePackingPage
        mov ebx, dword ptr g_spritePackingPages
        jmp bucket_initial
bucket_interior:
        mov esi, offset g_spritePackingTemplate
        call Gfx_AllocBytes
        mov [esp+BUCKET_NODE+BUCKET_WORD], eax
        add esp, BUCKET_WORD
        mov edi, eax
        mov ecx, BUCKET_NODE_WORDS
        rep movsd
        mov eax, [ebp+4]
        mov edx, [esp+BUCKET_NODE]
        mov [edx], eax
        mov eax, [ebp+4]
        add eax, [esp+BUCKET_SIZE]
        mov [edx+4], eax
        mov eax, [edx]
        shl eax, 8
        mov ecx, [ebx+8]
        add ecx, eax
        mov [edx+8], ecx
        mov eax, [ebp+20]
        push eax
        push edx
        push ebp
        call Gfx_LinkSpritePackingNode
        add esp, 3*BUCKET_WORD
bucket_record:
        push BUCKET_BYTES
        call Gfx_AllocBytes
        mov ecx, [esp+BUCKET_SIZE+BUCKET_WORD]
        mov ebx, [esp+BUCKET_NODE+BUCKET_WORD]
        add esp, BUCKET_WORD
        lea ecx, dword ptr g_spritePackingBuckets[ecx*4]
        mov edx, [ecx]
        pop ebp
        pop edi
        mov [eax], edx
        pop esi
        mov [eax+4], ebx
        pop ebx
        mov [ecx], eax
        add esp, BUCKET_LOCAL_BYTES
        ret
    }
}

/*
 * Five explicit live DWORD copies and the volatile cursor decrement reproduce
 * the original complete C schedule; see windows_sprite_handle_schedule.md.
 * @original Gfx_SpriteHandleOpNative (IGN_WIN.EXE @ 0x0045C830, inferred geputget.c)
 * @fidelity EXACT
 */
GfxSpriteHandle *Gfx_SpriteHandleOpNative(const GfxSpriteDescriptor *descriptor,
    GfxSpriteHandle *handle) {
    volatile GfxSpriteHandle *selected;
    const volatile GfxSpriteDescriptor *source;
    uint32_t word;
    uint32_t image_id;
    uint32_t cursor;
    int result;

    selected = handle;
    if (selected == 0) {
        if (descriptor == 0) {
            return 0;
        }
        if (g_nativeSpriteFreeCursor == g_nativeSpriteFreeList) {
            return 0;
        }
        --g_nativeSpriteFreeCursor;
        cursor = (uint32_t)g_nativeSpriteFreeCursor;
        selected = (volatile GfxSpriteHandle *)*(const volatile uint32_t *)cursor;
        selected->image_id = 0;
    } else {
        image_id = (uint32_t)selected->image_id;
        if (image_id == 0) {
            return 0;
        }
        if (descriptor == 0) {
            Gfx_SpriteImageOpNative(0, (int32_t)image_id);
            selected->image_id = 0;
            cursor = (uint32_t)g_nativeSpriteFreeCursor;
            *(volatile uint32_t *)cursor = (uint32_t)selected;
            g_nativeSpriteFreeCursor = (GfxSpriteHandle *volatile *)
                ((uint32_t)g_nativeSpriteFreeCursor + 4u);
            return 0;
        }
    }
    source = descriptor;
    g_nativeSpriteScratch.words[0] = 0;
    g_nativeSpriteScratch.words[1] = source->words[1];
    g_nativeSpriteScratch.words[2] = source->words[2];
    g_nativeSpriteScratch.words[3] = source->words[3];
    g_nativeSpriteScratch.words[4] = source->words[4];
    g_nativeSpriteScratch.words[5] = source->words[5];
    image_id = (uint32_t)selected->image_id;
    result = Gfx_SpriteImageOpNative((const GfxSpriteDescriptor *)&g_nativeSpriteScratch,
        (int32_t)image_id);
    selected->image_id = result;
    word = source->words[6];
    selected->origin_x = (int32_t)word;
    word = source->words[7];
    selected->origin_y = (int32_t)word;
    return (GfxSpriteHandle *)selected;
}

/*
 * @original Gfx_SpriteImageOpNative (IGN_WIN.EXE @ 0x00461360, inferred geputget.c)
 * @fidelity EXACT
 */
/* Complete native ownership/read/copy schedule after whole-owner C trials;
 * see windows_gfx_image_operation_matching.md. */
__declspec(naked)
int Gfx_SpriteImageOpNative(const GfxSpriteDescriptor *descriptor, int image_id) {
    enum {
        IMAGE_WORD = sizeof(uint32_t),
        IMAGE_SOURCE_ARGUMENT = 3 * sizeof(uint32_t),
        IMAGE_ID_ARGUMENT = 5 * sizeof(uint32_t),
        IMAGE_NEXT = offsetof(GfxPointerTable, opaque_prefix),
        IMAGE_CAPACITY = offsetof(GfxPointerTable, capacity),
        IMAGE_RECORDS = offsetof(GfxPointerTable, records),
        IMAGE_DESCRIPTOR_BYTES = sizeof(GfxSpriteDescriptor),
        IMAGE_DESCRIPTOR_WORDS = sizeof(GfxSpriteDescriptor) / sizeof(uint32_t)
    };
    __asm {
        push ebx
        push esi
        mov esi, [esp+IMAGE_SOURCE_ARGUMENT]
        push edi
        mov ebx, [esp+IMAGE_ID_ARGUMENT]
        push ebp
image_retry:
        test esi, esi
        je image_delete
        test ebx, ebx
        jne image_explicit
        mov eax, dword ptr g_nativeImageControl[IMAGE_NEXT]
        cmp dword ptr g_nativeImageControl[IMAGE_CAPACITY], eax
        jg image_automatic
        push offset g_nativeImageControl
        call Gfx_GrowPointerTable
        add esp, IMAGE_WORD
        jmp image_retry
image_delete:
        test ebx, ebx
        jle image_deleted
        cmp dword ptr g_nativeImageControl[IMAGE_CAPACITY], ebx
        jle image_deleted
        mov eax, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov eax, [eax+ebx*4]
        test eax, eax
        je image_delete_hint
        mov eax, [eax]
        push eax
        call Gfx_FreeBytes
        add esp, IMAGE_WORD
        mov eax, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov ecx, [eax+ebx*4]
        push ecx
        call Gfx_ReleaseSpritePackingStorage
        add esp, IMAGE_WORD
image_delete_hint:
        cmp dword ptr g_nativeImageControl[IMAGE_NEXT], ebx
        jle image_delete_record
        mov dword ptr g_nativeImageControl[IMAGE_NEXT], ebx
image_delete_record:
        mov eax, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov ecx, [eax+ebx*4]
        push ecx
        call Gfx_FreeBytes
        add esp, IMAGE_WORD
        mov ecx, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov dword ptr [ecx+ebx*4], 0
image_deleted:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
image_automatic:
        mov ebx, dword ptr g_nativeImageControl[IMAGE_NEXT]
        lea eax, [ebx+1]
        cmp eax, dword ptr g_nativeImageControl[IMAGE_CAPACITY]
        jge image_scan_done
        lea ecx, [eax*4]
        add ecx, dword ptr g_nativeImageControl[IMAGE_RECORDS]
image_scan:
        cmp dword ptr [ecx], 0
        je image_scan_done
        add ecx, IMAGE_WORD
        inc eax
        cmp eax, dword ptr g_nativeImageControl[IMAGE_CAPACITY]
        jl image_scan
image_scan_done:
        mov dword ptr g_nativeImageControl[IMAGE_NEXT], eax
        jmp image_publish
image_explicit:
        jl image_invalid
        cmp dword ptr g_nativeImageControl[IMAGE_CAPACITY], ebx
        jle image_invalid
image_publish:
        mov eax, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        lea edi, [eax+ebx*4]
        mov eax, [edi]
        test eax, eax
        jne image_replace
        push IMAGE_DESCRIPTOR_BYTES
        call Gfx_AllocBytes
        add esp, IMAGE_WORD
        mov [edi], eax
        jmp image_copy
image_replace:
        mov ecx, [eax]
        push ecx
        call Gfx_FreeBytes
        add esp, IMAGE_WORD
        mov ecx, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov edx, [ecx+ebx*4]
        push edx
        call Gfx_ReleaseSpritePackingStorage
        add esp, IMAGE_WORD
image_copy:
        mov eax, dword ptr g_nativeImageControl[IMAGE_RECORDS]
        mov ecx, IMAGE_DESCRIPTOR_WORDS
        mov ebp, [eax+ebx*4]
        mov edi, ebp
        push ebp
        rep movsd
        mov ecx, [ebp]
        push ecx
        call Gfx_CopyAllocatedString
        add esp, 2 * IMAGE_WORD
        push ebp
        call Gfx_AssignSpritePackingStorage
        add esp, IMAGE_WORD
        mov eax, ebx
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
image_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* Borrowed saved/caller stack view; no storage is defined by this type. */
typedef struct GfxPointerGrowthFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    void *return_address;
    GfxPointerTable *control;
} GfxPointerGrowthFrame;
enum {
    GROW_WORD = sizeof(uint32_t),
    GROW_ARGUMENT = offsetof(GfxPointerGrowthFrame, control),
    GROW_SAVED_BYTES = offsetof(GfxPointerGrowthFrame, return_address),
    GROW_RECORDS = offsetof(GfxPointerTable, records),
    GROW_CAPACITY = offsetof(GfxPointerTable, capacity),
    GROW_INCREMENT = 1000,
    GROW_ALLOCATION_BYTES = 1000 * sizeof(uint32_t)
};
typedef char GfxPointerGrowthFrameLayout[(sizeof(GfxPointerGrowthFrame)==24 &&
    sizeof(void *)==4 && sizeof(uint32_t)==4 &&
    offsetof(GfxPointerGrowthFrame,saved_ebp)==0 &&
    offsetof(GfxPointerGrowthFrame,saved_edi)==4 &&
    offsetof(GfxPointerGrowthFrame,saved_esi)==8 &&
    offsetof(GfxPointerGrowthFrame,saved_ebx)==12 &&
    GROW_SAVED_BYTES==16 && GROW_ARGUMENT==20 &&
    GROW_RECORDS==12 && GROW_CAPACITY==8 && GROW_WORD==4 &&
    GROW_INCREMENT==1000 && GROW_ALLOCATION_BYTES==4000) ? 1 : -1];

/*
 * @original Gfx_GrowPointerTable (IGN_WIN.EXE @ 0x0045F560, inferred geputget.c)
 * @fidelity EXACT
 */
/* Native live-load/register and fault-state exception after complete-owner C
 * forms fail; see windows_gfx_pointer_growth_matching.md. */
__declspec(naked)
void Gfx_GrowPointerTable(GfxPointerTable *control) {
    __asm {
        push ebx
        push esi
        mov esi, [esp+GROW_ARGUMENT-GROW_SAVED_BYTES+2*GROW_WORD]
        push edi
        push ebp
        mov edi, [esi+GROW_RECORDS]
        mov eax, [esi+GROW_CAPACITY]
        lea ecx, [eax*GROW_WORD+GROW_ALLOCATION_BYTES]
        push ecx
        call malloc
        add esp, GROW_WORD
        xor edx, edx
        mov [esi+GROW_RECORDS], eax
        cmp [esi+GROW_CAPACITY], edx
        jle grow_copied
        mov ecx, edi
        xor eax, eax
grow_copy:
        mov ebx, [ecx]
        mov ebp, [esi+GROW_RECORDS]
        add ecx, GROW_WORD
        add eax, GROW_WORD
        inc edx
        mov [ebp+eax-GROW_WORD], ebx
        cmp [esi+GROW_CAPACITY], edx
        jg grow_copy
grow_copied:
        mov edx, [esi+GROW_CAPACITY]
        lea eax, [edx+GROW_INCREMENT]
        cmp eax, edx
        jle grow_published
        lea ecx, [edx*GROW_WORD]
grow_clear:
        mov eax, [esi+GROW_RECORDS]
        add ecx, GROW_WORD
        inc edx
        mov dword ptr [eax+ecx-GROW_WORD], 0
        mov eax, [esi+GROW_CAPACITY]
        add eax, GROW_INCREMENT
        cmp eax, edx
        jg grow_clear
grow_published:
        add dword ptr [esi+GROW_CAPACITY], GROW_INCREMENT
        push edi
        call free
        add esp, GROW_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Gfx_CopyAllocatedString (IGN_WIN.EXE @ 0x00460480, inferred geputget.c)
 * @fidelity EXACT
 */
/* Observed nonnull EAX count; historical return type unknown. Null input
 * deliberately uses VC4.2 bare return (C4033): callers discard its C result,
 * and native EAX remains the incoming value. Do not invent a null result. */
/* Preserve its complete established72-byte body across growth-owner context;
 * see windows_gfx_pointer_growth_matching.md. No new allocation policy. */
__declspec(naked)
uint32_t Gfx_CopyAllocatedString(const char *source, char **destination)
{
    __asm {
        push esi
        push edi
        xor esi, esi
        mov edi, [esp+12]
        cmp edi, esi
        jne grow_string_nonnull
        mov ecx, [esp+16]
        pop edi
        mov [ecx], esi
        pop esi
        ret
grow_string_nonnull:
        cmp byte ptr [edi], 0
        je grow_string_allocate
grow_string_count:
        inc esi
        cmp byte ptr [edi+esi], 0
        jne grow_string_count
grow_string_allocate:
        inc esi
        push esi
        call Gfx_AllocBytes
        mov ecx, [esp+20]
        add esp, 4
        mov edx, eax
        mov [ecx], eax
        xor eax, eax
        test esi, esi
        jle grow_string_done
grow_string_copy:
        mov cl, [edi+eax]
        inc eax
        cmp eax, esi
        mov [eax+edx-1], cl
        jl grow_string_copy
grow_string_done:
        pop edi
        pop esi
        ret
    }
}

/*
 * @original Gfx_ReleaseSpritePackingStorage (IGN_WIN.EXE @ 0x004618B0, geputget.c)
 * @fidelity EXACT
 */
/* Complete native release/read/unlink/free schedule after whole-owner C
 * trials; see windows_gfx_packing_release_matching.md. Borrowed frame only. */
typedef struct GfxPackingReleaseFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    GfxSpritePackingBucket *previous_bucket;
    void *return_address;
    GfxSpriteDescriptor *descriptor;
} GfxPackingReleaseFrame;
enum {
    RELEASE_INITIAL_DESCRIPTOR = offsetof(GfxPackingReleaseFrame, descriptor) -
        offsetof(GfxPackingReleaseFrame, return_address),
    RELEASE_DESCRIPTOR = offsetof(GfxPackingReleaseFrame, descriptor),
    RELEASE_PREVIOUS_BUCKET = offsetof(GfxPackingReleaseFrame, previous_bucket),
    RELEASE_LOCAL_BYTES = sizeof(((GfxPackingReleaseFrame *)0)->previous_bucket),
    RELEASE_WORD = sizeof(uint32_t)
};
__declspec(naked)
void Gfx_ReleaseSpritePackingStorage(GfxSpriteDescriptor *descriptor) {
    __asm {
        mov ecx, [esp+RELEASE_INITIAL_DESCRIPTOR]
        sub esp, RELEASE_LOCAL_BYTES
        push ebx
        mov edx, [ecx+8]
        push esi
        test edx, edx
        push edi
        push ebp
        jle release_done
        cmp edx, 256
        jg release_done
        mov ecx, [ecx+4]
        test ecx, ecx
        jle release_done
        cmp ecx, 256
        jg release_done
        mov ecx, [esp+RELEASE_DESCRIPTOR]
        mov edi, dword ptr g_spritePackingPages
        mov ebp, [ecx+16]
        mov eax, ebp
        mov ecx, ebp
        and eax, 0ffff0000h
        and ecx, 0ffffff00h
        test edi, edi
        je release_done
release_page_scan:
        cmp [edi+8], eax
        je release_container_first
        mov edi, [edi+20]
        test edi, edi
        jne release_page_scan
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RELEASE_LOCAL_BYTES
        ret
release_container_first:
        mov ebx, [edi+12]
release_container_scan:
        cmp [ebx+8], ecx
        je release_leaf_first
        mov ebx, [ebx+20]
        test ebx, ebx
        jne release_container_scan
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RELEASE_LOCAL_BYTES
        ret
release_leaf_first:
        mov esi, [ebx+12]
release_leaf_scan:
        cmp [esi+8], ebp
        je release_bucket_first
        mov esi, [esi+20]
        test esi, esi
        jne release_leaf_scan
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RELEASE_LOCAL_BYTES
        ret
release_bucket_first:
        mov dword ptr [esp+RELEASE_PREVIOUS_BUCKET], 0
        mov ebp, dword ptr g_spritePackingBuckets[edx*4]
release_bucket_scan:
        cmp [ebp+4], ebx
        je release_unlink
        mov [esp+RELEASE_PREVIOUS_BUCKET], ebp
        mov ebp, [ebp]
        test ebp, ebp
        jne release_bucket_scan
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RELEASE_LOCAL_BYTES
        ret
release_unlink:
        mov ecx, [esi+20]
        test ecx, ecx
        jne release_leaf_only
        cmp dword ptr [esi+16], 0
        jne release_leaf_only
        mov eax, [ebx+20]
        test eax, eax
        jne release_container_only
        cmp dword ptr [ebx+16], 0
        jne release_container_only
        mov eax, [edi+8]
        push eax
        call Gfx_FreeAlignedBytes
        add esp, RELEASE_WORD
        mov eax, [edi+16]
        lea ecx, [edi+20]
        test eax, eax
        je release_page_head
        mov edx, [ecx]
        mov [eax+20], edx
        jmp release_page_successor
release_page_head:
        mov eax, [ecx]
        mov dword ptr g_spritePackingPages, eax
release_page_successor:
        mov eax, [ecx]
        test eax, eax
        je release_free_page
        mov ecx, [edi+16]
        mov [eax+16], ecx
release_free_page:
        push edi
        call Gfx_FreeBytes
        add esp, RELEASE_WORD
        jmp release_bucket_unlink
release_container_only:
        mov ecx, [ebx+16]
        test ecx, ecx
        je release_container_head
        mov [ecx+20], eax
        jmp release_container_successor
release_container_head:
        mov [edi+12], eax
release_container_successor:
        mov eax, [ebx+20]
        test eax, eax
        je release_bucket_unlink
        mov ecx, [ebx+16]
        mov [eax+16], ecx
release_bucket_unlink:
        cmp dword ptr [esp+RELEASE_PREVIOUS_BUCKET], 0
        je release_bucket_head
        mov ecx, [ebp]
        mov eax, [esp+RELEASE_PREVIOUS_BUCKET]
        mov [eax], ecx
        jmp release_free_bucket
release_bucket_head:
        mov eax, [ebp]
        mov ecx, [esp+RELEASE_DESCRIPTOR]
        mov edx, [ecx+8]
        mov dword ptr g_spritePackingBuckets[edx*4], eax
release_free_bucket:
        push ebp
        call Gfx_FreeBytes
        add esp, RELEASE_WORD
        push ebx
        call Gfx_FreeBytes
        add esp, RELEASE_WORD
        jmp release_free_leaf
release_leaf_only:
        mov eax, [esi+16]
        test eax, eax
        je release_leaf_head
        mov [eax+20], ecx
        jmp release_leaf_successor
release_leaf_head:
        mov [ebx+12], ecx
release_leaf_successor:
        mov eax, [esi+20]
        test eax, eax
        je release_free_leaf
        mov ecx, [esi+16]
        mov [eax+16], ecx
release_free_leaf:
        push esi
        call Gfx_FreeBytes
        add esp, RELEASE_WORD
release_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RELEASE_LOCAL_BYTES
        ret
    }
}

typedef struct GfxPixelCopyFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx, return_address;
    const GfxSpriteDescriptor *source;
    const GfxSpriteDescriptor *destination;
} GfxPixelCopyFrame;
enum { GFX_PIXEL_SOURCE = offsetof(GfxPixelCopyFrame, source) - 16,
       GFX_PIXEL_DEST_AFTER_EBX = offsetof(GfxPixelCopyFrame, destination) - 12 };
typedef char Gfx_PixelCopyFrameLayout[(sizeof(GfxPixelCopyFrame)==28 &&
    offsetof(GfxPixelCopyFrame,saved_ebp)==0 && offsetof(GfxPixelCopyFrame,saved_edi)==4 &&
    offsetof(GfxPixelCopyFrame,saved_esi)==8 && offsetof(GfxPixelCopyFrame,saved_ebx)==12 &&
    offsetof(GfxPixelCopyFrame,return_address)==16 && offsetof(GfxPixelCopyFrame,source)==20 &&
    offsetof(GfxPixelCopyFrame,destination)==24 && sizeof(void *)==4) ? 1 : -1];

/*
 * @original Gfx_CopySpriteDescriptorPixels (IGN_WIN.EXE @ 0x004612A0, geputget.c)
 * @fidelity EXACT
 */

/* Native cached-row/register and fault-state exception after complete-unit C
 * trials; the asserted frame supplies both original argument displacements.
 * See windows_gfx_pixel_frame_matching.md. */
__declspec(naked)
const GfxSpriteDescriptor *Gfx_CopySpriteDescriptorPixels(
    const GfxSpriteDescriptor *source, const GfxSpriteDescriptor *destination) {
    __asm {
        mov eax, [esp+GFX_PIXEL_SOURCE]
        push ebx
        mov ecx, [esp+GFX_PIXEL_DEST_AFTER_EBX]
        push esi
        push edi
        xor esi, esi
        push ebp
        mov edi, [eax+16]
        mov ebp, [ecx+16]
        cmp [eax+8], esi
        jle pixels_done
pixels_row:
        xor edx, edx
        cmp [eax+4], edx
        jle pixels_advance
pixels_column:
        mov bl, [edx+edi]
        mov [edx+ebp], bl
        inc edx
        cmp [eax+4], edx
        jg pixels_column
pixels_advance:
        add edi, [eax+20]
        add ebp, [ecx+20]
        inc esi
        cmp [eax+8], esi
        jg pixels_row
pixels_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
 * @original Gfx_AssignSpritePackingStorage (IGN_WIN.EXE @ 0x00461530, geputget.c)
 * @fidelity EXACT
 */
/* Complete native packing/read/copy schedule after whole-owner C trials;
 * see windows_gfx_packing_assignment_matching.md. The frame is a borrowed
 * layout view and defines no backing storage. */
typedef struct GfxPackingAssignmentFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    GfxSpritePackingNode *node;
    GfxSpritePackingNode *previous;
    GfxSpriteDescriptor snapshot;
    void *return_address;
    GfxSpriteDescriptor *descriptor;
} GfxPackingAssignmentFrame;
enum {
    PACK_LOCAL_BYTES = offsetof(GfxPackingAssignmentFrame, return_address) -
        offsetof(GfxPackingAssignmentFrame, node),
    PACK_DESCRIPTOR_AFTER_TWO_SAVES = offsetof(GfxPackingAssignmentFrame, descriptor) -
        2 * sizeof(uint32_t),
    PACK_NODE = offsetof(GfxPackingAssignmentFrame, node),
    PACK_PREVIOUS = offsetof(GfxPackingAssignmentFrame, previous),
    PACK_SNAPSHOT = offsetof(GfxPackingAssignmentFrame, snapshot),
    PACK_WORD = sizeof(uint32_t),
    PACK_NODE_BYTES = sizeof(GfxSpritePackingNode),
    PACK_NODE_WORDS = sizeof(GfxSpritePackingNode) / sizeof(uint32_t),
    PACK_DESCRIPTOR_WORDS = sizeof(GfxSpriteDescriptor) / sizeof(uint32_t)
};
typedef char Gfx_PackingAssignmentFrameLayout[(
    sizeof(GfxPackingAssignmentFrame)==96 &&
    offsetof(GfxPackingAssignmentFrame,saved_ebp)==0 &&
    offsetof(GfxPackingAssignmentFrame,saved_edi)==4 &&
    offsetof(GfxPackingAssignmentFrame,saved_esi)==8 &&
    offsetof(GfxPackingAssignmentFrame,saved_ebx)==12 &&
    offsetof(GfxPackingAssignmentFrame,node)==16 &&
    offsetof(GfxPackingAssignmentFrame,previous)==20 &&
    offsetof(GfxPackingAssignmentFrame,snapshot)==24 &&
    offsetof(GfxPackingAssignmentFrame,return_address)==88 &&
    offsetof(GfxPackingAssignmentFrame,descriptor)==92 &&
    sizeof(GfxSpriteDescriptor)==64 && sizeof(GfxSpritePackingNode)==24 &&
    sizeof(void *)==4 && sizeof(uint32_t)==4) ? 1 : -1];
__declspec(naked)
void Gfx_AssignSpritePackingStorage(GfxSpriteDescriptor *descriptor) {
    __asm {
        sub esp, PACK_LOCAL_BYTES
        push ebx
        push esi
        mov ebx, [esp+PACK_DESCRIPTOR_AFTER_TWO_SAVES]
        push edi
        push ebp
        cmp dword ptr [ebx+8], 0
        jle pack_done
pack_retry:
        mov edx, [ebx+8]
        cmp edx, 256
        jg pack_done
        mov eax, [ebx+4]
        test eax, eax
        jle pack_done
        cmp eax, 256
        jg pack_done
        mov esi, dword ptr g_spritePackingBuckets[edx*4]
        test esi, esi
        jne pack_bucket
        mov eax, dword ptr g_spritePackingPages
        push eax
        push edx
        jmp pack_add_bucket
pack_scan:
        test esi, esi
        je pack_exhausted
pack_bucket:
        mov ebp, [esi+4]
        mov ecx, [ebx+4]
        mov eax, [ebp+12]
        push eax
        push ecx
        call Gfx_FindSpritePackingGap
        mov [esp+PACK_PREVIOUS+2*PACK_WORD], eax
        add esp, 2*PACK_WORD
        test eax, eax
        jne pack_allocate
        mov esi, [esi]
        jmp pack_scan
pack_allocate:
        cmp dword ptr [esp+PACK_PREVIOUS], -1
        push PACK_NODE_BYTES
        jne pack_interior
        mov esi, offset g_spritePackingTemplate
        call Gfx_AllocBytes
        mov [esp+PACK_NODE+PACK_WORD], eax
        add esp, PACK_WORD
        mov edi, eax
        mov ecx, PACK_NODE_WORDS
        rep movsd
        mov eax, [ebx+4]
        mov ecx, [esp+PACK_NODE]
        mov [ecx+4], eax
        mov eax, [ebp+8]
        add eax, [ecx]
        mov [ecx+8], eax
        mov eax, [ebp+12]
        mov [ecx+20], eax
        test eax, eax
        je pack_prefix_publish
        mov [eax+16], ecx
pack_prefix_publish:
        mov ecx, [esp+PACK_NODE]
        mov [ebp+12], ecx
        jmp pack_snapshot
pack_exhausted:
        mov eax, dword ptr g_spritePackingPages
        mov ecx, [ebx+8]
        push eax
        push ecx
pack_add_bucket:
        call Gfx_AddSpritePackingBucket
        add esp, 2*PACK_WORD
        cmp dword ptr [ebx+8], 0
        jg pack_retry
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PACK_LOCAL_BYTES
        ret
pack_interior:
        mov esi, offset g_spritePackingTemplate
        call Gfx_AllocBytes
        mov [esp+PACK_NODE+PACK_WORD], eax
        add esp, PACK_WORD
        mov edi, eax
        mov ecx, PACK_NODE_WORDS
        rep movsd
        mov eax, [esp+PACK_PREVIOUS]
        mov ecx, [esp+PACK_NODE]
        mov edx, [eax+4]
        mov [ecx], edx
        mov edx, [ebx+4]
        add edx, [eax+4]
        mov [ecx+4], edx
        mov edx, [esp+PACK_PREVIOUS]
        mov eax, [ebp+8]
        add eax, [ecx]
        mov [ecx+8], eax
        mov eax, [edx+20]
        push eax
        push ecx
        push edx
        call Gfx_LinkSpritePackingNode
        add esp, 3*PACK_WORD
pack_snapshot:
        lea edi, [esp+PACK_SNAPSHOT]
        mov esi, ebx
        mov ecx, PACK_DESCRIPTOR_WORDS
        rep movsd
        mov ecx, [esp+PACK_NODE]
        push ebx
        lea edx, [esp+PACK_SNAPSHOT+PACK_WORD]
        mov eax, [ecx+8]
        push edx
        mov [ebx+16], eax
        mov dword ptr [ebx+20], 256
        call Gfx_CopySpriteDescriptorPixels
        add esp, 2*PACK_WORD
pack_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, PACK_LOCAL_BYTES
        ret
    }
}


/* Native saved/local/caller frame; this type allocates no runtime storage. */
typedef struct GfxSpriteCreationFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    const GfxSpriteDescriptor *discarded_source;
    void *return_address;
    GfxSpriteDescriptor *descriptor;
    int32_t image_id;
} GfxSpriteCreationFrame;
enum {
    CREATE_LOCAL_BYTES = sizeof(((GfxSpriteCreationFrame *)0)->discarded_source),
    CREATE_SAVED_BYTES = offsetof(GfxSpriteCreationFrame, discarded_source),
    CREATE_DISCARDED = offsetof(GfxSpriteCreationFrame, discarded_source),
    CREATE_DESCRIPTOR = offsetof(GfxSpriteCreationFrame, descriptor),
    CREATE_ID = offsetof(GfxSpriteCreationFrame, image_id),
    CREATE_WORDS = sizeof(GfxSpriteDescriptor) / sizeof(uint32_t)
};
typedef char GfxSpriteCreationFrameLayout[(sizeof(GfxSpriteCreationFrame)==32 &&
    sizeof(void *)==4 && sizeof(int)==4 && sizeof(uint32_t)==4 &&
    offsetof(GfxSpriteCreationFrame,saved_ebp)==0 &&
    offsetof(GfxSpriteCreationFrame,saved_edi)==4 &&
    offsetof(GfxSpriteCreationFrame,saved_esi)==8 &&
    offsetof(GfxSpriteCreationFrame,saved_ebx)==12 &&
    CREATE_LOCAL_BYTES==4 && CREATE_SAVED_BYTES==16 && CREATE_DISCARDED==16 &&
    offsetof(GfxSpriteCreationFrame,return_address)==20 &&
    CREATE_DESCRIPTOR==24 && CREATE_ID==28 && CREATE_WORDS==16) ? 1 : -1];
/* @original Gfx_CreateSpriteDescriptor (IGN_WIN.EXE @ 0x00461210, geputget.c)
 * @fidelity EXACT
 * Native lookup/REP/frame and fault-state exception: windows_gfx_sprite_creation_matching.md.
 * Preserve the slot-zero rereads and the uninitialized discarded local read. */
__declspec(naked)
void Gfx_CreateSpriteDescriptor(GfxSpriteDescriptor *descriptor, int image_id)
{
    __asm {
        mov ecx, [esp+CREATE_ID-CREATE_SAVED_BYTES-CREATE_LOCAL_BYTES]
        sub esp, CREATE_LOCAL_BYTES
        test ecx, ecx
        push ebx
        push esi
        push edi
        push ebp
        jl sprite_create_invalid
        cmp ecx, dword ptr [g_nativeImageControl+8]
        jge sprite_create_invalid
        mov eax, [g_nativeImageControl+12]
        cmp dword ptr [eax+ecx*4], 0
        jne sprite_create_reload
        xor ecx, ecx
sprite_create_reload:
        mov eax, [g_nativeImageControl+12]
        mov ebp, [eax+ecx*4]
        jmp sprite_create_selected
sprite_create_invalid:
        xor ecx, ecx
        mov ebp, [esp+CREATE_DISCARDED]
sprite_create_selected:
        test ecx, ecx
        jne sprite_create_copy
        mov ebp, offset g_nativeSpriteDefault
sprite_create_copy:
        mov ebx, [esp+CREATE_DESCRIPTOR]
        mov esi, ebp
        mov edi, ebx
        mov ecx, CREATE_WORDS
        rep movsd
        push ebx
        mov eax, [ebp]
        push eax
        call Gfx_CopyAllocatedString
        add esp, 8
        mov eax, [ebx]
        mov [ebx+24], eax
        mov eax, [ebx+8]
        imul eax, dword ptr [ebx+4]
        push eax
        call Gfx_AllocBytes
        add esp, 4
        mov ecx, [ebx+4]
        mov [ebx+16], eax
        mov [ebx+20], ecx
        push ebx
        push ebp
        call Gfx_CopySpriteDescriptorPixels
        add esp, 8
        mov ecx, [ebx+16]
        mov [ebx+28], ecx
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, CREATE_LOCAL_BYTES
        ret
    }
}

/*
 * @original Gfx_FreeSpriteDescriptor (IGN_WIN.EXE @ 0x004614B0, geputget.c)
 * @fidelity EXACT
 */
void Gfx_FreeSpriteDescriptor(GfxSpriteDescriptor *descriptor) {
    Gfx_FreeBytes((void *)descriptor->words[6]);
    Gfx_FreeBytes((void *)descriptor->words[7]);
}

/*
 * @original Gfx_CopySpriteDescriptor (IGN_WIN.EXE @ 0x004612E0, geputget.c)
 * @fidelity EXACT
 */
/* Preserve the established114-byte match in this complete-unit context.
 * C condition variants reverse CMP/Jcc operands; native REP/late ownership
 * stores retain original aliases, faults and DF. See the pixel-frame evidence. */
__declspec(naked)
int Gfx_CopySpriteDescriptor(GfxSpriteDescriptor *descriptor, int image_id) {
    __asm {
        mov eax, [esp+8]
        push esi
        push edi
        test eax, eax
        jne descriptor_check
        mov esi, offset g_nativeSpriteDefault
        mov edi, [esp+12]
        mov ecx, 16
        rep movsd
        pop edi
        pop esi
        ret
descriptor_check:
        jl descriptor_default
        cmp eax, dword ptr [g_nativeImageControl+8]
        jge descriptor_default
        mov ecx, dword ptr [g_nativeImageControl+12]
        mov esi, [ecx+eax*4]
        test esi, esi
        jne descriptor_live
        mov esi, offset g_nativeSpriteDefault
        mov edi, [esp+12]
        mov ecx, 16
        rep movsd
        pop edi
        pop esi
        ret
descriptor_live:
        mov edx, [esp+12]
        mov ecx, 16
        mov edi, edx
        rep movsd
        xor eax, eax
        pop edi
        pop esi
        mov [edx+24], eax
        mov [edx+28], eax
        ret
descriptor_default:
        mov esi, offset g_nativeSpriteDefault
        mov edi, [esp+12]
        mov ecx, 16
        rep movsd
        pop edi
        pop esi
        ret
    }
}

/*
 * @original Gfx_InitSpriteHandles (IGN_WIN.EXE @ 0x0045C7F0, geputget.c)
 * @fidelity EXACT
 */
int Gfx_InitSpriteHandles(void) {
    int handle;

    g_nativeSpriteFreeCursor = g_nativeSpriteFreeList + GFX_SPRITE_HANDLE_COUNT;
    for (handle = 0; handle < GFX_SPRITE_HANDLE_COUNT; ++handle) {
        g_nativeSpriteFreeList[handle] = (GfxSpriteHandle *)&g_nativeSpriteHandles[handle];
        g_nativeSpriteHandles[handle].image_id = 0;
    }
    Gfx_CopySpriteDescriptor((GfxSpriteDescriptor *)&g_nativeSpriteScratch, 0);
    return 1;
}

/* End Windows graphics resource implementation. */

/* Pixel view checks stay with the complete module, outside emitted routines. */
typedef char Gfx_ResourcePixelViewSize[(sizeof(GfxSpritePixelView) == 24) ? 1 : -1];
typedef char Gfx_ResourcePixelWidth[(offsetof(GfxSpritePixelView, width) == 4) ? 1 : -1];
typedef char Gfx_ResourcePixelHeight[(offsetof(GfxSpritePixelView, height) == 8) ? 1 : -1];
typedef char Gfx_ResourcePixelAddress[(offsetof(GfxSpritePixelView, pixels) == 16) ? 1 : -1];
typedef char Gfx_ResourcePixelStride[(offsetof(GfxSpritePixelView, stride) == 20) ? 1 : -1];

extern int __cdecl _open(const char *, int, ...);
extern long __cdecl _filelength(int);
extern int __cdecl _read(int, void *, unsigned int);
extern int __cdecl _close(int);

/* @original Gfx_LoadFileBuffer (IGN_WIN.EXE @ 0x00463580, original source unknown)
 * @fidelity EXACT
 * Prefix is copied in full; at most64 filename bytes are appended. FD0 is
 * rejected without close, and read/close results are intentionally ignored.
 */
uint32_t Gfx_LoadFileBuffer(const char *filename, const char *prefix, void **output)
{
    char path[256];
    int file;
    uint32_t length;
    void *buffer;
    strcpy(path, prefix);
    strncat(path, filename, 64);
    file = _open(path, 0x8000);
    if (file <= 0) return 0;
    length = (uint32_t)_filelength(file);
    buffer = Gfx_AllocBytes(length);
    *output = buffer;
    (void)_read(file, buffer, length);
    (void)_close(file);
    return length;
}

/* Full packed named primitive records are copied by RVA60CB0/60CF0 as19
 * DWORDs plus one byte. Retain the existing37-byte prefix view unchanged. */
#pragma pack(push, 1)
typedef struct GfxNamedPrimitiveDescriptor {
    GfxNamedPrimitiveDefault prefix;
    void *owned_name;
    void *owned_parameters;
    unsigned char opaque_tail[32];
} GfxNamedPrimitiveDescriptor;
#pragma pack(pop)
typedef char Gfx_NamedDefaultStorage77[(sizeof(g_nativeNamedPrimitiveDefault) == 77) ? 1 : -1];
typedef char Gfx_NamedPrefix0[(offsetof(GfxNamedPrimitiveDescriptor, prefix) == 0) ? 1 : -1];
typedef char Gfx_NamedDescriptor77[(sizeof(GfxNamedPrimitiveDescriptor) == 77) ? 1 : -1];
typedef char Gfx_NamedOwnedName37[(offsetof(GfxNamedPrimitiveDescriptor, owned_name) == 37) ? 1 : -1];
typedef char Gfx_NamedOwnedParameters41[(offsetof(GfxNamedPrimitiveDescriptor, owned_parameters) == 41) ? 1 : -1];

/* @original Gfx_FreeNamedPrimitiveDescriptor (IGN_WIN.EXE @ 0x004611B0, original source unknown) */
void Gfx_FreeNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor)
{
    volatile GfxNamedPrimitiveDescriptor *view = descriptor;
    Gfx_FreeBytes(view->owned_name);
    Gfx_FreeBytes(view->owned_parameters);
}

/* @original Gfx_AppendResourceId (IGN_WIN.EXE @ 0x004636B0, original source unknown)
 * The count remains live across allocation/free and every copy iteration.
 * No allocation failure, overflow, negative count or alias checks are added.
 */
/* Preserve the established112-byte live-count/argument schedule across the
 * complete image-operation owner; see windows_gfx_image_operation_matching.md. */
__declspec(naked)
void Gfx_AppendResourceId(uint32_t **records, int32_t *count, uint32_t id)
{
    __asm {
        sub esp, 4
        push ebx
        push esi
        mov esi, [esp+20]
        push edi
        mov edi, [esp+20]
        push ebp
        mov ecx, [esi]
        mov ebp, 50
        mov ebx, [edi]
        mov eax, ecx
        cdq
        idiv ebp
        test edx, edx
        jne image_append_store
        lea eax, [ecx*4+200]
        push eax
        call Gfx_AllocBytes
        mov [esp+20], eax
        add esp, 4
        xor edx, edx
        cmp [esi], edx
        jle image_append_publish
        mov ecx, ebx
image_append_copy:
        mov ebp, [ecx]
        add ecx, 4
        mov [eax], ebp
        add eax, 4
        inc edx
        cmp [esi], edx
        jg image_append_copy
image_append_publish:
        push ebx
        call Gfx_FreeBytes
        mov eax, [esp+20]
        add esp, 4
        mov [edi], eax
image_append_store:
        mov edx, [esi]
        mov ecx, [edi]
        mov eax, [esp+32]
        pop ebp
        pop edi
        mov [ecx+edx*4], eax
        inc dword ptr [esi]
        pop esi
        pop ebx
        add esp, 4
        ret
    }
}

/* @original Gfx_CopyPrimitiveParameters (IGN_WIN.EXE @ 0x00460D70, original source unknown) */
/* Cdecl offsets below include the saved DWORD registers and outgoing argument.
 * Raw EAX interface retained; original C return type unknown.
 * Native scheduling exception: windows_graphics_copy_refinement.md. */
__declspec(naked)
uint32_t Gfx_CopyPrimitiveParameters(const uint32_t *parameters, uint32_t **destination)
{
    __asm {
        push esi
        mov eax, 1
        mov esi, [esp+4+4]
        push edi
        test esi, esi
        je packet_null
        xor edi, edi
        test eax, eax
    packet_scan:
        je packet_allocate
        mov eax, [esi+edi]
        add edi, eax
        cmp eax, 30
        jg packet_invalid
        test eax, eax
        jge packet_scan
    packet_invalid:
        mov ecx, [esp+8+2*4]
        pop edi
        pop esi
        mov dword ptr [ecx], 0
        ret
    packet_allocate:
        add edi, 4
        push edi
        call Gfx_AllocBytes
        mov ecx, [esp+8+3*4]
        add esp, 4
        mov edx, eax
        mov [ecx], eax
        xor eax, eax
        test edi, edi
        jle packet_exit
    packet_byte:
        mov cl, [esi+eax]
        inc eax
        cmp edi, eax
        mov [eax+edx-1], cl
        jg packet_byte
        pop edi
        pop esi
        ret
    packet_null:
        mov ecx, [esp+8+2*4]
        mov dword ptr [ecx], 0
    packet_exit:
        pop edi
        pop esi
        ret
    }
}

/* @original Gfx_CopyNamedPrimitiveDefault (IGN_WIN.EXE @ 0x00460CB0, original source unknown) */
/* Preserve the observed EAX name-pointer result on every normal return;
 * this source interface does not claim the historical C return type. */
const char *Gfx_CopyNamedPrimitiveDefault(GfxNamedPrimitiveDescriptor *descriptor)
{
    volatile GfxNamedPrimitiveDescriptor *view = descriptor;
    uint32_t *volatile *parameters;
    const char *name;
    uint32_t *parameter_copy;

    memcpy(descriptor, (const void *)&g_nativeNamedPrimitiveDefault, sizeof(*descriptor));
    name = view->prefix.name;
    Gfx_CopyAllocatedString(name, (char **)&view->prefix.name);
    parameters = &view->prefix.parameters;
    Gfx_CopyPrimitiveParameters(*parameters, (uint32_t **)parameters);
    name = view->prefix.name;
    /* Preserve both original reads before either owned-pointer store. VC4.2
     * reorders volatile reads without these instruction-free barriers. */
    __asm { }
    parameter_copy = *parameters;
    __asm { }
    view->owned_name = (void *)name;
    /* Preserve native final-store/POP ordering, including write faults.
     * This compiler scheduling boundary emits no instruction. */
    __asm { }
    view->owned_parameters = parameter_copy;
    return name;
}

/* @original Gfx_CopyNamedPrimitiveDescriptor (IGN_WIN.EXE @ 0x00460CF0, original source unknown) */
/* Preserve its complete established117-byte body across growth-owner context;
 * keep live owned-pointer publication, DF and fault order. See
 * windows_gfx_pointer_growth_matching.md. Existing77/33/37/41 assertions remain. */
__declspec(naked)
void Gfx_CopyNamedPrimitiveDescriptor(GfxNamedPrimitiveDescriptor *descriptor, int32_t id)
{
    __asm {
        mov eax, [esp+8]
        push ebx
        push esi
        test eax, eax
        push edi
        jle grow_named_invalid
        cmp dword ptr [g_nativeNamedControl+8], eax
        jle grow_named_invalid
        mov ecx, [g_nativeNamedControl+12]
        mov ebx, [esp+16]
        mov esi, [ecx+eax*4]
        test esi, esi
        jne grow_named_live
        push ebx
        call Gfx_CopyNamedPrimitiveDefault
        add esp, 4
        pop edi
        pop esi
        pop ebx
        ret
grow_named_live:
        mov edi, ebx
        mov ecx, 19
        rep movsd
        movsb
        push ebx
        mov eax, [ebx]
        push eax
        lea esi, [ebx+33]
        call Gfx_CopyAllocatedString
        add esp, 8
        mov eax, [esi]
        push esi
        push eax
        call Gfx_CopyPrimitiveParameters
        add esp, 8
        mov eax, [ebx]
        mov ecx, [esi]
        mov [ebx+37], eax
        pop edi
        mov [ebx+41], ecx
        pop esi
        pop ebx
        ret
grow_named_invalid:
        mov ebx, [esp+16]
        push ebx
        call Gfx_CopyNamedPrimitiveDefault
        add esp, 4
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_HashResourceName (IGN_WIN.EXE @ 0x00463790, original source unknown) */
uint32_t Gfx_HashResourceName(const char *name)
{
    const volatile int8_t *cursor = (const volatile int8_t *)name;
    uint32_t hash = 0;
    uint32_t term;
    int8_t symbol;

    for (;;) {
        symbol = *cursor;
        if (symbol == 0) return hash;
        term = hash;
        term <<= 8;
        term += hash;
        hash = term + (uint32_t)(int32_t)symbol;
        ++cursor;
        symbol = *cursor;
        if (symbol == 0) return hash;
        term = hash;
        term <<= 8;
        term += hash;
        hash = term + (uint32_t)(int32_t)symbol;
        ++cursor;
        symbol = *cursor;
        if (symbol == 0) return hash;
        term = hash;
        term <<= 5;
        term += hash;
        hash = term + (uint32_t)(int32_t)symbol;
        ++cursor;
        ++hash;
    }
}

/* Mutually recursive original insertion/rehash boundaries, all in this unit. */
void Gfx_GrowNamePairs(GfxPairStorageControl *control);
void Gfx_ShrinkNamePairs(GfxPairStorageControl *control);

/* @original Gfx_InsertNamePair (IGN_WIN.EXE @ 0x00463950, original source unknown) */
/* Native captured-mask/probe/publication schedule; see windows_named_resource_registration.md. */
__declspec(naked)
void Gfx_InsertNamePair(uint32_t key, int32_t id, GfxPairStorageControl *control)
{
    __asm {
        mov edx, [esp+12]
        push ebx
        mov ecx, [esp+8]
        push esi
        push edi
        mov esi, [edx+8]
        mov edi, ecx
        mov eax, [edx+12]
        and edi, esi
        cmp dword ptr [eax+edi*8+4], 0
        je pair_insert
        xor ebx, ebx
    pair_insert_probe:
        inc edi
        and edi, esi
        cmp [eax+edi*8+4], ebx
        jne pair_insert_probe
    pair_insert:
        mov [eax+edi*8], ecx
        mov ecx, [edx+12]
        mov eax, [esp+20]
        mov [ecx+edi*8+4], eax
        mov eax, [edx+4]
        inc eax
        mov [edx+4], eax
        add eax, eax
        cmp eax, [edx]
        jle pair_insert_exit
        push edx
        call Gfx_GrowNamePairs
        add esp, 4
    pair_insert_exit:
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_GrowNamePairs (IGN_WIN.EXE @ 0x004639A0, original source unknown) */
/* Native allocation/clear/rehash schedule; see windows_named_resource_registration.md. */
__declspec(naked)
void Gfx_GrowNamePairs(GfxPairStorageControl *control)
{
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, [esp+20]
        mov esi, [ebp+12]
        mov edi, [ebp]
        mov eax, edi
        mov ebx, edi
        shl eax, 4
        push eax
        call malloc
        add esp, 4
        mov ecx, eax
        mov [ebp+12], eax
        test edi, edi
        jle pair_grow_publish
        mov eax, ebx
        xor edx, edx
    pair_grow_clear:
        mov [ecx], edx
        add ecx, 16
        dec eax
        mov [ecx-12], edx
        mov [ecx-8], edx
        mov [ecx-4], edx
        jne pair_grow_clear
    pair_grow_publish:
        shl dword ptr [ebp], 1
        mov eax, [ebp+8]
        add eax, eax
        inc eax
        test edi, edi
        mov [ebp+8], eax
        jle pair_grow_release
        lea edi, [esi+4]
    pair_grow_rehash:
        mov eax, [edi]
        test eax, eax
        je pair_grow_next
        push ebp
        push eax
        mov eax, [edi-4]
        push eax
        call Gfx_InsertNamePair
        add esp, 12
    pair_grow_next:
        add edi, 8
        dec ebx
        jne pair_grow_rehash
    pair_grow_release:
        push esi
        call free
        add esp, 4
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_ShrinkNamePairs (IGN_WIN.EXE @ 0x00463A20, original source unknown) */
void Gfx_ShrinkNamePairs(GfxPairStorageControl *control)
{
    volatile GfxPairStorageControl *view = control;
    uint32_t old_storage;
    uint32_t old_capacity;
    volatile uint32_t *output;
    const volatile uint32_t *entry;
    uint32_t remaining;
    int32_t half;
    uint32_t id;
    uint32_t key;

    old_storage = (uint32_t)view->storage;
    old_capacity = view->opaque_prefix[0];
    /* Keep the allocation-result word through publication before binding the
     * clear cursor. This DWORD is reused for old IDs during reinsertion. */
    id = (uint32_t)malloc((old_capacity & 0x1fffffffu) << 2);
    view->storage = (uint32_t *)id;
    output = (volatile uint32_t *)id;
    half = (int32_t)old_capacity / 2;
    if (half > 0) {
        do {
            output[0] = 0;
            output[1] = 0;
            output += 2;
        } while (--half);
    }
    view->limit = (uint32_t)((int32_t)view->limit / 2);
    view->opaque_prefix[0] = (uint32_t)((int32_t)view->opaque_prefix[0] / 2);
    if ((int32_t)old_capacity > 0) {
        entry = (const volatile uint32_t *)(old_storage + 4u);
        remaining = old_capacity;
        do {
            id = *entry;
            if (id != 0) {
                key = entry[-1];
                Gfx_InsertNamePair(key, (int32_t)id, control);
            }
            entry += 2;
        } while (--remaining);
    }
    free((void *)old_storage);
}

/* @original Gfx_RemoveNamePair (IGN_WIN.EXE @ 0x00463860, original source unknown) */
/* Native signed circular-gap and ordered move schedule; see windows_named_resource_registration.md. */
__declspec(naked)
void Gfx_RemoveNamePair(uint32_t key, int32_t id, GfxPairStorageControl *control)
{
    __asm {
        push ebx
        mov edx, -1
        push esi
        push edi
        mov esi, [esp+24]
        push ebp
        mov edi, [esp+20]
        mov ecx, [esi+12]
        mov esi, [esi+8]
        and edi, esi
        cmp dword ptr [ecx+edi*8+4], 0
        je pair_remove_checked
        mov eax, [esp+24]
        xor ebx, ebx
    pair_remove_probe:
        cmp [ecx+edi*8+4], eax
        je pair_remove_hit
        inc edi
        and edi, esi
        cmp [ecx+edi*8+4], ebx
        jne pair_remove_probe
        jmp pair_remove_checked
    pair_remove_hit:
        mov edx, edi
        lea eax, [ecx+edi*8]
        mov esi, [esp+28]
        mov dword ptr [eax+4], 0
        mov dword ptr [eax], 0
        dec dword ptr [esi+4]
    pair_remove_checked:
        cmp edx, -1
        je pair_remove_shrink
        xor edi, edi
    pair_remove_cluster:
        mov ebx, 1
        mov esi, [esp+28]
        mov ebp, [esi+8]
        lea esi, [edx+1]
        and esi, ebp
        cmp [ecx+esi*8+4], edi
        je pair_remove_cluster_end
    pair_remove_find_end:
        inc esi
        and esi, ebp
        cmp [ecx+esi*8+4], edi
        jne pair_remove_find_end
    pair_remove_cluster_end:
        dec esi
        and esi, ebp
        cmp edx, esi
        je pair_remove_moved
        cmp edx, esi
    pair_remove_candidate:
        mov eax, [ecx+esi*8]
        jle pair_remove_straight
        and eax, ebp
        cmp edx, eax
        jle pair_remove_previous
        cmp esi, eax
        jge pair_remove_previous
        jmp pair_remove_move
    pair_remove_straight:
        and eax, ebp
        cmp eax, edx
        jl pair_remove_move
    pair_remove_previous:
        dec esi
        and esi, ebp
        cmp edx, esi
        jne pair_remove_candidate
        jmp pair_remove_moved
    pair_remove_move:
        mov ebp, [ecx+esi*8+4]
        lea eax, [ecx+esi*8]
        lea edx, [ecx+edx*8]
        mov ebx, [eax]
        mov [edx], ebx
        xor ebx, ebx
        mov [edx+4], ebp
        mov edx, esi
        mov [eax], edi
        mov [eax+4], edi
    pair_remove_moved:
        cmp ebx, 1
        jne pair_remove_cluster
    pair_remove_shrink:
        mov esi, [esp+28]
        mov eax, [esi]
        cmp eax, 16
        jle pair_remove_exit
        mov ecx, [esi+4]
        shl ecx, 3
        cmp ecx, eax
        jge pair_remove_exit
        push esi
        call Gfx_ShrinkNamePairs
        add esp, 4
    pair_remove_exit:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

int32_t Gfx_NamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *, int32_t);

/* Minimal caller-owned resource list/count views. Only offsets4 and16 are
 * consumed here; these views do not claim the callers' complete allocation. */
typedef struct GfxImageResourceListsView {
    uint32_t opaque0;
    uint32_t *named_ids;
    uint32_t opaque8[2];
    uint32_t *image_ids;
} GfxImageResourceListsView;
typedef struct GfxImageResourceCountsView {
    int32_t opaque0;
    int32_t named_count;
    int32_t opaque8[2];
    int32_t image_count;
} GfxImageResourceCountsView;
typedef char Gfx_ImageListsNamed4[(offsetof(GfxImageResourceListsView, named_ids) == 4) ? 1 : -1];
typedef char Gfx_ImageListsImage16[(offsetof(GfxImageResourceListsView, image_ids) == 16) ? 1 : -1];
typedef char Gfx_ImageCountsNamed4[(offsetof(GfxImageResourceCountsView, named_count) == 4) ? 1 : -1];
typedef char Gfx_ImageCountsImage16[(offsetof(GfxImageResourceCountsView, image_count) == 16) ? 1 : -1];

/* @original Gfx_LoadLegacyImageResource (IGN_WIN.EXE @ 0x00463250, original source unknown) */
int32_t Gfx_LoadLegacyImageResource(const char *filename, const char *prefix,
    void *list_state, void *count_state)
{
    uint8_t *volatile file;
    GfxSpriteDescriptor image;
    GfxNamedPrimitiveDescriptor primitive;
    volatile GfxSpriteDescriptor *sprite = &image;
    volatile GfxNamedPrimitiveDescriptor *named = &primitive;
    const volatile uint8_t *bytes;
    const char *name = filename;
    uint32_t *packet;
    uint32_t stride;
    int32_t high, low;
    int32_t image_id, named_id;

    /* The original ignores the result and leaves file indeterminate on an
     * open failure. Do not initialize or add a failure return. */
    (void)Gfx_LoadFileBuffer(name, prefix, (void **)&file);
    Gfx_CopyNamedPrimitiveDescriptor(&primitive, 0);
    Gfx_CreateSpriteDescriptor(&image, 0);
    bytes = file;
    sprite->words[0] = (uint32_t)name;
    high = (int32_t)(int8_t)bytes[7];
    low = (int32_t)(int8_t)bytes[6];
    sprite->words[1] = (uint32_t)(high * 256 + low);
    high = (int32_t)(int8_t)bytes[9];
    low = (int32_t)(int8_t)bytes[8];
    stride = sprite->words[1];
    sprite->words[2] = (uint32_t)(high * 256 + low);
    sprite->words[5] = stride;
    sprite->words[4] = (uint32_t)file + 0x34eu;
    image_id = Gfx_SpriteImageOpNative(&image, 0);
    Gfx_FreeSpriteDescriptor(&image);
    Gfx_FreeBytes(file);
    packet = (uint32_t *)Gfx_AllocBytes(16u);
    named->prefix.parameters = packet;
    named->prefix.name = name;
    *(volatile uint32_t *)packet = 12u;
    ((volatile uint32_t *)named->prefix.parameters)[1] = 1u;
    ((volatile uint32_t *)named->prefix.parameters)[2] = (uint32_t)image_id;
    ((volatile uint32_t *)named->prefix.parameters)[3] = 0;
    named_id = Gfx_NamedPrimitiveOpNative(&primitive, 0);
    Gfx_FreeNamedPrimitiveDescriptor(&primitive);
    Gfx_FreeBytes(named->prefix.parameters);
    Gfx_AppendResourceId(&((GfxImageResourceListsView *)list_state)->named_ids,
        &((GfxImageResourceCountsView *)count_state)->named_count, (uint32_t)named_id);
    Gfx_AppendResourceId(&((GfxImageResourceListsView *)list_state)->image_ids,
        &((GfxImageResourceCountsView *)count_state)->image_count, (uint32_t)image_id);
    return named_id;
}

/* @original Gfx_LoadTgaImageResource (IGN_WIN.EXE @ 0x004633A0, original source unknown) */
int32_t Gfx_LoadTgaImageResource(const char *filename, const char *prefix,
    void *list_state, void *count_state)
{
    uint8_t *file;
    uint32_t id_bytes;
    GfxSpriteDescriptor image;
    GfxNamedPrimitiveDescriptor primitive;
    volatile GfxSpriteDescriptor *sprite = &image;
    volatile GfxNamedPrimitiveDescriptor *named = &primitive;
    const volatile uint8_t *bytes;
    const char *name = filename;
    uint32_t palette_bits, palette_length;
    uint32_t high, low, stride, product;
    uint32_t *packet;
    int32_t image_id, named_id;

    if (Gfx_LoadFileBuffer(name, prefix, (void **)&file) == 0) return 0;
    bytes = file;
    if (bytes[1] != 1 || bytes[16] != 8) {
        Gfx_FreeBytes(file);
        return 0;
    }
    id_bytes = bytes[0];
    palette_bits = bytes[7];
    high = bytes[6];
    low = bytes[5];
    palette_length = (high << 8) + low;
    Gfx_CopyNamedPrimitiveDescriptor(&primitive, 0);
    Gfx_CreateSpriteDescriptor(&image, 0);
    sprite->words[0] = (uint32_t)name;
    high = bytes[13];
    low = bytes[12];
    sprite->words[1] = (high << 8) + low;
    high = bytes[15];
    low = bytes[14];
    stride = sprite->words[1];
    sprite->words[5] = stride;
    product = palette_bits * palette_length;
    sprite->words[2] = (high << 8) + low;
    sprite->words[4] = (uint32_t)file + id_bytes +
        (uint32_t)((int32_t)product / 8) + 18u;
    image_id = Gfx_SpriteImageOpNative(&image, 0);
    Gfx_FreeSpriteDescriptor(&image);
    Gfx_FreeBytes(file);
    packet = (uint32_t *)Gfx_AllocBytes(16u);
    named->prefix.parameters = packet;
    named->prefix.name = name;
    *(volatile uint32_t *)packet = 12u;
    ((volatile uint32_t *)named->prefix.parameters)[1] = 1u;
    ((volatile uint32_t *)named->prefix.parameters)[2] = (uint32_t)image_id;
    ((volatile uint32_t *)named->prefix.parameters)[3] = 0;
    named_id = Gfx_NamedPrimitiveOpNative(&primitive, 0);
    Gfx_FreeNamedPrimitiveDescriptor(&primitive);
    Gfx_FreeBytes(named->prefix.parameters);
    if (list_state != 0) {
        Gfx_AppendResourceId(&((GfxImageResourceListsView *)list_state)->named_ids,
            &((GfxImageResourceCountsView *)count_state)->named_count, (uint32_t)named_id);
        Gfx_AppendResourceId(&((GfxImageResourceListsView *)list_state)->image_ids,
            &((GfxImageResourceCountsView *)count_state)->image_count, (uint32_t)image_id);
    }
    return named_id;
}

/* @original Gfx_InitResourceLists (IGN_WIN.EXE @ 0x00463630, original source unknown) */
void Gfx_InitResourceLists(void *list_state, void *count_state)
{
    void *volatile *lists = (void *volatile *)list_state;
    volatile int32_t *counts = (volatile int32_t *)count_state;
    lists[0] = 0;
    lists[1] = 0;
    lists[2] = 0;
    lists[3] = 0;
    lists[4] = 0;
    counts[0] = 0;
    counts[1] = 0;
    counts[2] = 0;
    counts[3] = 0;
    counts[4] = 0;
}

/* @original Gfx_FreeResourceLists (IGN_WIN.EXE @ 0x00463660, original source unknown) */
void Gfx_FreeResourceLists(void *list_state)
{
    void *volatile *lists = (void *volatile *)list_state;
    Gfx_FreeBytes(lists[0]);
    Gfx_FreeBytes(lists[1]);
    Gfx_FreeBytes(lists[2]);
    Gfx_FreeBytes(lists[3]);
    Gfx_FreeBytes(lists[4]);
    Gfx_FreeBytes(list_state);
}

/* @original Gfx_FindNamePair (IGN_WIN.EXE @ 0x004637E0, original source unknown) */
/* Native two-scan/return schedule; see windows_named_resource_lookup.md.
 * Pair controls/entries retain their asserted16/8-byte views. */
__declspec(naked)
int32_t Gfx_FindNamePair(uint32_t key, GfxPairStorageControl *control,
    uint32_t *found_index)
{
    __asm {
        mov edx, [esp+4]
        push ebx
        push esi
        push edi
        mov esi, [esp+20]
        mov edi, [esi+8]
        mov eax, [esi]
        and edi, edx
        cmp edi, eax
        jge pair_wrap
        lea ecx, [edi*8]
        xor ebx, ebx
        add ecx, [esi+12]
    pair_initial_scan:
        cmp [ecx], edx
        je pair_initial_hit
        cmp [ecx+4], ebx
        je pair_initial_miss
        add ecx, 8
        inc edi
        cmp edi, eax
        jl pair_initial_scan
    pair_wrap:
        xor ecx, ecx
        xor edi, edi
        mov eax, [esi+12]
    pair_wrap_scan:
        cmp [eax], edx
        je pair_wrap_hit
        cmp [eax+4], ecx
        je pair_wrap_miss
        add eax, 8
        inc edi
        jmp pair_wrap_scan
    pair_initial_hit:
        mov eax, [esp+24]
        mov [eax], edi
        mov ecx, [esi+12]
        mov eax, [ecx+edi*8+4]
        pop edi
        pop esi
        pop ebx
        ret
    pair_initial_miss:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
    pair_wrap_hit:
        mov eax, [esp+24]
        mov [eax], edi
        mov ecx, [esi+12]
        mov eax, [ecx+edi*8+4]
        pop edi
        pop esi
        pop ebx
        ret
    pair_wrap_miss:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_FindNamedResource (IGN_WIN.EXE @ 0x00460C80, original source unknown) */
int32_t Gfx_FindNamedResource(const char *name)
{
    uint32_t found_index;
    uint32_t key = Gfx_HashResourceName(name);
    return Gfx_FindNamePair(key, (GfxPairStorageControl *)&g_nativeNamedPairStorage,
        &found_index);
}

/* @original Gfx_AllocTrackedBytes (IGN_WIN.EXE @ 0x0045F4C0, original source unknown) */
/* Native live-control/comparison schedule: windows_graphics_tracked_allocation.md.
 * Existing GfxPointerTable layout: cursor0, previous4, capacity8, records12.
 * Cdecl argument offset includes two saved DWORD registers. */
__declspec(naked)
void *Gfx_AllocTrackedBytes(uint32_t size)
{
    __asm {
        push ebx
        push esi
        mov ebx, [esp+4+2*4]
        push edi
        test ebx, ebx
        jne tracked_nonzero
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        ret
    tracked_nonzero:
        mov esi, dword ptr [g_nativePrimitiveRecordControl+0]
        cmp esi, dword ptr [g_nativePrimitiveRecordControl+8]
        jl tracked_slot
        push offset g_nativePrimitiveRecordControl
        call Gfx_GrowPointerTable
        add esp, 4
        push ebx
        call Gfx_AllocBytes
        add esp, 4
        pop edi
        pop esi
        pop ebx
        ret
    tracked_slot:
        mov eax, dword ptr [g_nativePrimitiveRecordControl+0]
        cmp dword ptr [g_nativePrimitiveRecordControl+4], eax
        jge tracked_allocate
        dec eax
        mov dword ptr [g_nativePrimitiveRecordControl+4], eax
    tracked_allocate:
        lea edi, [esi*4]
        push ebx
        call malloc
        add esp, 4
        mov ecx, dword ptr [g_nativePrimitiveRecordControl+12]
        mov [edi+ecx], eax
        cmp esi, dword ptr [g_nativePrimitiveRecordControl+8]
        jge tracked_publish
        mov eax, dword ptr [g_nativePrimitiveRecordControl+12]
        add eax, edi
    tracked_scan:
        cmp dword ptr [eax], 0
        je tracked_publish
        add eax, 4
        inc esi
        cmp esi, dword ptr [g_nativePrimitiveRecordControl+8]
        jl tracked_scan
    tracked_publish:
        mov eax, dword ptr [g_nativePrimitiveRecordControl+12]
        mov dword ptr [g_nativePrimitiveRecordControl+0], esi
        mov eax, [edi+eax]
        pop edi
        pop esi
        pop ebx
        ret
    }
}

int32_t Gfx_NextOccupiedResourceId(int32_t, const volatile GfxPointerTable *);

/* @original Gfx_NextSecondaryResourceId (IGN_WIN.EXE @ 0x0045F6F0, original source unknown) */
int32_t Gfx_NextSecondaryResourceId(int32_t current)
{
    return Gfx_NextOccupiedResourceId(current, &g_nativeSecondaryControl);
}

/* @original Gfx_NextLineResourceId (IGN_WIN.EXE @ 0x0045F710, original source unknown) */
int32_t Gfx_NextLineResourceId(int32_t current)
{
    return Gfx_NextOccupiedResourceId(current, &g_nativeLineControl);
}

/* @original Gfx_NextNamedResourceId (IGN_WIN.EXE @ 0x0045F730, original source unknown) */
int32_t Gfx_NextNamedResourceId(int32_t current)
{
    return Gfx_NextOccupiedResourceId(current, &g_nativeNamedControl);
}

/* @original Gfx_NextImageResourceId (IGN_WIN.EXE @ 0x0045F750, original source unknown) */
int32_t Gfx_NextImageResourceId(int32_t current)
{
    return Gfx_NextOccupiedResourceId(current, &g_nativeImageControl);
}

/* The original copies24 bytes, then a12-byte aggregate, then two DWORDs.
 * Only the descriptor fields at52..95 have recovered meaning. */
typedef struct GfxSecondaryDescriptorTriple {
    uint32_t words[3];
} GfxSecondaryDescriptorTriple;
typedef struct GfxSecondaryDescriptor {
    uint32_t opaque_prefix[6];
    GfxSecondaryDescriptorTriple opaque24;
    uint32_t opaque36;
    uint32_t opaque40;
} GfxSecondaryDescriptor;
typedef struct GfxSecondaryRecord {
    unsigned char opaque_prefix[52];
    GfxSecondaryDescriptor descriptor;
} GfxSecondaryRecord;
typedef char Gfx_SecondaryDescriptor44[(sizeof(GfxSecondaryDescriptor) == 44) ? 1 : -1];
typedef char Gfx_SecondaryTriple12[(sizeof(GfxSecondaryDescriptorTriple) == 12) ? 1 : -1];
typedef char Gfx_SecondaryAggregate24[(offsetof(GfxSecondaryDescriptor, opaque24) == 24) ? 1 : -1];
typedef char Gfx_SecondaryScalar36[(offsetof(GfxSecondaryDescriptor, opaque36) == 36) ? 1 : -1];
typedef char Gfx_SecondaryScalar40[(offsetof(GfxSecondaryDescriptor, opaque40) == 40) ? 1 : -1];
typedef char Gfx_SecondaryRecord96[(sizeof(GfxSecondaryRecord) == 96) ? 1 : -1];
typedef char Gfx_SecondaryRecordDescriptor52[(offsetof(GfxSecondaryRecord, descriptor) == 52) ? 1 : -1];

int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *descriptor, int32_t id);

/* @original Gfx_StoreSecondaryResourceDescriptor (IGN_WIN.EXE @ 0x0045F8D0, original source unknown) */
void Gfx_StoreSecondaryResourceDescriptor(GfxSecondaryRecord *record,
    const GfxSecondaryDescriptor *input)
{
    volatile GfxSecondaryRecord *output = record;
    memcpy((void *)output->descriptor.opaque_prefix, input->opaque_prefix, 24u);
    memcpy((void *)&output->descriptor.opaque24, (const void *)&input->opaque24, sizeof(GfxSecondaryDescriptorTriple));
    output->descriptor.opaque36 = input->opaque36;
    output->descriptor.opaque40 = input->opaque40;
}

/* @original Gfx_SecondaryResourceOpNative (IGN_WIN.EXE @ 0x0045F7B0, original source unknown) */
/* Preserve the native slot accesses and three return paths. See the complete
 * graphics owner C trials in the secondary resource evidence. */
__declspec(naked)
int32_t Gfx_SecondaryResourceOpNative(const GfxSecondaryDescriptor *descriptor, int32_t id)
{
    enum {
        GfxSecondaryArgumentOffset = 4 * sizeof(uint32_t),
        GfxSecondaryCapacity = offsetof(GfxPointerTable, capacity),
        GfxSecondaryRecords = offsetof(GfxPointerTable, records),
        GfxSecondaryRecordSize = sizeof(GfxSecondaryRecord)
    };
    __asm {
        push ebx
        push esi
        mov esi, dword ptr [esp + GfxSecondaryArgumentOffset]
        push edi
        mov edi, dword ptr [esp + GfxSecondaryArgumentOffset]
        push ebp

select_operation:
        test edi, edi
        je short release_record
        test esi, esi
        jne check_existing_id
        mov eax, dword ptr [g_nativeSecondaryControl]
        cmp dword ptr [g_nativeSecondaryControl + GfxSecondaryCapacity], eax
        jg short find_next_free
        push offset g_nativeSecondaryControl
        call Gfx_GrowPointerTable
        add esp, 4
        jmp short select_operation

release_record:
        test esi, esi
        jle short return_after_release
        cmp esi, dword ptr [g_nativeSecondaryControl + GfxSecondaryCapacity]
        jge short return_after_release
        mov eax, dword ptr [g_nativeSecondaryControl + GfxSecondaryRecords]
        mov ecx, dword ptr [eax + esi*4]
        push ecx
        call Gfx_FreeBytes
        add esp, 4
        mov ecx, dword ptr [g_nativeSecondaryControl + GfxSecondaryRecords]
        mov dword ptr [ecx + esi*4], 0
        cmp esi, dword ptr [g_nativeSecondaryControl]
        jge short return_after_release
        mov dword ptr [g_nativeSecondaryControl], esi

return_after_release:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret

find_next_free:
        mov esi, dword ptr [g_nativeSecondaryControl]
        lea eax, [esi + 1]
        cmp eax, dword ptr [g_nativeSecondaryControl + GfxSecondaryCapacity]
        jge short publish_cursor
        lea ecx, [eax*4]
        add ecx, dword ptr [g_nativeSecondaryControl + GfxSecondaryRecords]

scan_slots:
        cmp dword ptr [ecx], 0
        je short publish_cursor
        add ecx, 4
        inc eax
        cmp eax, dword ptr [g_nativeSecondaryControl + GfxSecondaryCapacity]
        jl short scan_slots

publish_cursor:
        mov dword ptr [g_nativeSecondaryControl], eax
        jmp short ensure_record

check_existing_id:
        /* Consume the sign flag from the ID test before reading capacity. */
        jl short return_invalid_id
        cmp esi, dword ptr [g_nativeSecondaryControl + GfxSecondaryCapacity]
        jge short return_invalid_id

ensure_record:
        lea ebx, [esi*4]
        mov ebp, dword ptr [g_nativeSecondaryControl + GfxSecondaryRecords]
        add ebp, ebx
        cmp dword ptr [ebp], 0
        jne short store_descriptor
        push GfxSecondaryRecordSize
        call Gfx_AllocBytes
        add esp, 4
        mov dword ptr [ebp], eax

store_descriptor:
        /* Reread the published table after allocation. */
        push edi
        mov eax, dword ptr [g_nativeSecondaryControl + GfxSecondaryRecords]
        mov ecx, dword ptr [ebx + eax]
        push ecx
        call Gfx_StoreSecondaryResourceDescriptor
        add esp, 8
        mov eax, esi
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret

return_invalid_id:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_LoadSecondaryResourceDescriptor (IGN_WIN.EXE @ 0x0045F910, original source unknown) */
void Gfx_LoadSecondaryResourceDescriptor(GfxSecondaryDescriptor *output,
    const GfxSecondaryRecord *record)
{
    volatile GfxSecondaryDescriptor *view = output;
    const volatile GfxSecondaryRecord *input = record;
    memcpy((void *)view->opaque_prefix, (const void *)input->descriptor.opaque_prefix, 24u);
    memcpy((void *)&view->opaque24, (const void *)&input->descriptor.opaque24, sizeof(GfxSecondaryDescriptorTriple));
    view->opaque36 = input->descriptor.opaque36;
    view->opaque40 = input->descriptor.opaque40;
}

/* @original Gfx_CopySecondaryResourceDescriptor (IGN_WIN.EXE @ 0x0045F690, original source unknown) */
/* Signed capacity test precedes the nonpositive-ID test; copy eleven DWORDs
 * for invalid IDs or null records. Preserve the existing capacity8/records12.
 * C and definition-order evidence: windows_secondary_selector_c_recovery.md. */
void Gfx_CopySecondaryResourceDescriptor(GfxSecondaryDescriptor *output, int32_t id)
{
    const GfxSecondaryRecord *record;
    if (id >= g_nativeSecondaryControl.capacity || id <= 0) {
        memcpy(output, (const void *)g_nativeSecondaryDefaultWords, 44u);
        return;
    }
    record = ((const GfxSecondaryRecord *volatile *)g_nativeSecondaryControl.records)[id];
    if (record == 0) {
        memcpy(output, (const void *)g_nativeSecondaryDefaultWords, 44u);
        return;
    }
    Gfx_LoadSecondaryResourceDescriptor(output, record);
}


/* Minimum60-byte view consumed by these constructors/releases; surrounding
 * caller allocation and the two opaque DWORDs have no inferred semantics. */
typedef struct GfxPrimitiveDescriptorView {
    void *name;
    uint32_t scalar_bits;
    uint32_t flags;
    void *owned_name;
    void *owned_parameters;
    void *owned_auxiliary[6];
    uint32_t opaque44[2];
    uint32_t kind;
    void *parameters;
} GfxPrimitiveDescriptorView;
typedef struct GfxPrimitiveKind1Parameters {
    uint32_t count0;
    void *storage4;
    void *storage8;
    uint32_t count12;
    void *storage16;
    void *storage20;
    void *storage24;
    void *storage28;
    uint32_t opaque32;
} GfxPrimitiveKind1Parameters;
#pragma pack(push, 1)
typedef struct GfxPrimitiveKind4Parameters {
    uint32_t words[9];
    uint8_t flag36;
    uint32_t opaque37;
    uint32_t opaque41;
} GfxPrimitiveKind4Parameters;
#pragma pack(pop)
typedef char Gfx_PrimitiveView60[(sizeof(GfxPrimitiveDescriptorView) == 60) ? 1 : -1];
typedef char Gfx_PrimitiveOwnedName12[(offsetof(GfxPrimitiveDescriptorView, owned_name) == 12) ? 1 : -1];
typedef char Gfx_PrimitiveOwnedParameters16[(offsetof(GfxPrimitiveDescriptorView, owned_parameters) == 16) ? 1 : -1];
typedef char Gfx_PrimitiveOwnedAuxiliary20[(offsetof(GfxPrimitiveDescriptorView, owned_auxiliary) == 20) ? 1 : -1];
typedef char Gfx_PrimitiveKind52[(offsetof(GfxPrimitiveDescriptorView, kind) == 52) ? 1 : -1];
typedef char Gfx_PrimitiveParameters56[(offsetof(GfxPrimitiveDescriptorView, parameters) == 56) ? 1 : -1];
typedef char Gfx_Kind1Parameters36[(sizeof(GfxPrimitiveKind1Parameters) == 36) ? 1 : -1];
typedef char Gfx_Kind1Count12[(offsetof(GfxPrimitiveKind1Parameters, count12) == 12) ? 1 : -1];
typedef char Gfx_Kind1Storage16[(offsetof(GfxPrimitiveKind1Parameters, storage16) == 16) ? 1 : -1];
typedef char Gfx_Kind1Storage28[(offsetof(GfxPrimitiveKind1Parameters, storage28) == 28) ? 1 : -1];
typedef char Gfx_Kind4Parameters45[(sizeof(GfxPrimitiveKind4Parameters) == 45) ? 1 : -1];
typedef char Gfx_Kind4Flag36[(offsetof(GfxPrimitiveKind4Parameters, flag36) == 36) ? 1 : -1];
typedef char Gfx_Kind4Word37[(offsetof(GfxPrimitiveKind4Parameters, opaque37) == 37) ? 1 : -1];
typedef char Gfx_Kind4Word41[(offsetof(GfxPrimitiveKind4Parameters, opaque41) == 41) ? 1 : -1];

/* @original Gfx_InitPrimitiveKind1 (IGN_WIN.EXE @ 0x0045FA60, original source unknown) */
void Gfx_InitPrimitiveKind1(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile uint32_t *parameters;
    void *name;
    view->name = 0;
    view->scalar_bits = 0x3f800000u;
    view->kind = 1;
    view->flags = 0;
    parameters = (volatile uint32_t *)Gfx_AllocBytes(36u);
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    parameters[3] = 0;
    parameters[4] = 0;
    parameters[5] = 0;
    parameters[6] = 0;
    parameters[7] = 0;
    parameters[8] = 0;
    name = view->name;
    view->parameters = (void *)parameters;
    view->owned_name = name;
    view->owned_parameters = view->parameters;
    view->owned_auxiliary[0] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage4;
    view->owned_auxiliary[1] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage8;
    view->owned_auxiliary[2] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage16;
    view->owned_auxiliary[3] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage20;
    view->owned_auxiliary[4] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage24;
    view->owned_auxiliary[5] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage28;
}

/* @original Gfx_InitPrimitiveKind3 (IGN_WIN.EXE @ 0x0045FBE0, original source unknown) */
void Gfx_InitPrimitiveKind3(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile uint32_t *parameters;
    void *name;
    view->scalar_bits = 0x3f800000u;
    view->flags = 0;
    view->kind = 3;
    view->name = 0;
    parameters = (volatile uint32_t *)Gfx_AllocBytes(36u);
    parameters[0] = 0;
    parameters[1] = 256;
    parameters[2] = 256;
    parameters[3] = 256;
    parameters[4] = 0;
    parameters[7] = 0x42c80000u;
    parameters[8] = 0;
    name = view->name;
    view->parameters = (void *)parameters;
    view->owned_name = name;
    view->owned_parameters = view->parameters;
}

/* @original Gfx_InitPrimitiveKind4 (IGN_WIN.EXE @ 0x0045FC50, original source unknown) */
void Gfx_InitPrimitiveKind4(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile GfxPrimitiveKind4Parameters *parameters;
    void *name;
    view->name = 0;
    view->scalar_bits = 0x3f800000u;
    view->kind = 4;
    view->flags = 0;
    parameters = (volatile GfxPrimitiveKind4Parameters *)Gfx_AllocBytes(45u);
    parameters->words[0] = 0;
    parameters->words[1] = 0;
    parameters->words[2] = 0;
    parameters->words[3] = 0;
    parameters->words[4] = 0;
    parameters->words[5] = 0;
    parameters->words[6] = 0;
    parameters->words[7] = 0;
    parameters->words[8] = 0;
    parameters->flag36 = 0;
    parameters->opaque37 = 0;
    parameters->opaque41 = 0;
    name = view->name;
    view->parameters = (void *)parameters;
    view->owned_name = name;
    view->owned_parameters = view->parameters;
}

/* @original Gfx_InitPrimitiveKind5 (IGN_WIN.EXE @ 0x0045FCB0, original source unknown) */
void Gfx_InitPrimitiveKind5(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile uint32_t *parameters;
    void *name;
    view->name = 0;
    view->scalar_bits = 0x3f800000u;
    view->kind = 5;
    view->flags = 0;
    parameters = (volatile uint32_t *)Gfx_AllocBytes(20u);
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    parameters[3] = 0;
    parameters[4] = 0;
    name = view->name;
    view->parameters = (void *)parameters;
    view->owned_name = name;
    view->owned_parameters = view->parameters;
    view->owned_auxiliary[0] = (void *)((volatile uint32_t *)view->parameters)[4];
}

/* @original Gfx_InitPrimitiveKind1Capacity (IGN_WIN.EXE @ 0x0045FD00, original source unknown) */
/* The volatile argument read retains the original pre-save fault schedule.
 * See windows_gfx_capacity_matching.md; no local allocation guard is added. */
void Gfx_InitPrimitiveKind1Capacity(GfxPrimitiveDescriptorView *volatile descriptor, int32_t count)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile GfxPrimitiveKind1Parameters *parameters;
    volatile uint32_t *cursor;
    int32_t index = 0;
    void *name;
    view->name = 0;
    view->scalar_bits = 0x3f800000u;
    view->kind = 1;
    view->flags = 0;
    parameters = (volatile GfxPrimitiveKind1Parameters *)Gfx_AllocBytes(36u);
    parameters->count0 = (uint32_t)count;
    parameters->storage4 = Gfx_AllocBytes((uint32_t)count * 12u);
    parameters->storage8 = Gfx_AllocBytes(parameters->count0 << 3);
    parameters->count12 = (uint32_t)count;
    parameters->storage16 = Gfx_AllocBytes((uint32_t)count << 4);
    parameters->storage20 = Gfx_AllocBytes(parameters->count12 << 4);
    parameters->storage24 = Gfx_AllocBytes(parameters->count12 << 3);
    parameters->storage28 = Gfx_AllocBytes(parameters->count12 << 2);
    parameters->opaque32 = 0;
    cursor = (volatile uint32_t *)parameters->storage16;
    while ((int32_t)parameters->count12 > (int32_t)index) {
        cursor[0] = 3;
        cursor += 4;
        ++index;
        cursor[-3] = 0;
        cursor[-2] = 0;
        cursor[-1] = 0;
    }
    cursor = (volatile uint32_t *)parameters->storage28;
    index = 0;
    while ((int32_t)parameters->count12 > (int32_t)index) {
        *cursor = 0;
        ++cursor;
        ++index;
    }
    name = view->name;
    view->parameters = (void *)parameters;
    view->owned_name = name;
    view->owned_parameters = view->parameters;
    view->owned_auxiliary[0] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage4;
    view->owned_auxiliary[1] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage8;
    view->owned_auxiliary[2] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage16;
    view->owned_auxiliary[3] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage20;
    view->owned_auxiliary[4] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage24;
    view->owned_auxiliary[5] = ((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage28;
}

/* @original Gfx_FreePrimitiveOwnedFields (IGN_WIN.EXE @ 0x00460000, original source unknown) */
void Gfx_FreePrimitiveOwnedFields(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    void *volatile *cursor;
    uint32_t kind;
    int32_t remaining;
    Gfx_FreeBytes(view->owned_name);
    Gfx_FreeBytes(view->owned_parameters);
    kind = view->kind;
    switch (kind) {
    case 1:
        cursor = view->owned_auxiliary;
        remaining = 6;
        do {
            void *pointer = *cursor;
            ++cursor;
            Gfx_FreeBytes(pointer);
            --remaining;
        } while (remaining != 0);
        return;
    case 5:
        Gfx_FreeBytes(view->owned_auxiliary[0]);
        return;
    default:
        return;
    }
}

/* @original Gfx_FreePrimitiveCurrentFields (IGN_WIN.EXE @ 0x00460060, original source unknown) */
void Gfx_FreePrimitiveCurrentFields(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    Gfx_FreeBytes(view->name);
    switch (view->kind) {
    case 1:
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage4);
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage8);
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage16);
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage20);
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage24);
        Gfx_FreeBytes(((volatile GfxPrimitiveKind1Parameters *)view->parameters)->storage28);
        Gfx_FreeBytes(view->parameters);
        return;
    case 2:
        Gfx_FreeBytes(view->parameters);
        return;
    case 3:
        Gfx_FreeBytes(view->parameters);
        return;
    case 4:
        Gfx_FreeBytes(view->parameters);
        return;
    case 5:
        Gfx_FreeBytes((void *)((volatile uint32_t *)view->parameters)[3]);
        Gfx_FreeBytes(view->parameters);
        return;
    }
}

extern const float g_primitiveProjectionTwoF32;
extern const double g_primitiveProjectionPiF64;
extern const double g_primitiveProjectionInv360F64;
extern const double g_primitiveProjectionTwoF64;
extern double __cdecl tan(double value);
#pragma intrinsic(tan)
typedef struct GfxPrimitiveKind2Parameters {
    float angle0;
    float angle4;
    uint32_t opaque8;
    uint32_t opaque12;
    uint32_t opaque16;
    uint32_t width20;
    uint32_t height24;
    uint32_t opaque28;
    uint32_t opaque32;
    uint32_t opaque36;
    float scale40;
    float scale44;
    int32_t center48;
    int32_t center52;
    void *links56;
} GfxPrimitiveKind2Parameters;
typedef char Gfx_Kind2Parameters60[(sizeof(GfxPrimitiveKind2Parameters) == 60) ? 1 : -1];
typedef char Gfx_Kind2Width20[(offsetof(GfxPrimitiveKind2Parameters, width20) == 20) ? 1 : -1];
typedef char Gfx_Kind2Scale40[(offsetof(GfxPrimitiveKind2Parameters, scale40) == 40) ? 1 : -1];
typedef char Gfx_Kind2Center48[(offsetof(GfxPrimitiveKind2Parameters, center48) == 48) ? 1 : -1];
typedef char Gfx_Kind2Links56[(offsetof(GfxPrimitiveKind2Parameters, links56) == 56) ? 1 : -1];

/* @original Gfx_InitPrimitiveKind2 (IGN_WIN.EXE @ 0x0045FAF0, original source unknown) */
void Gfx_InitPrimitiveKind2(GfxPrimitiveDescriptorView *descriptor)
{
    volatile GfxPrimitiveDescriptorView *view = descriptor;
    volatile GfxPrimitiveKind2Parameters *parameters;
    int32_t extent;
    double tangent;
    view->name = 0;
    view->scalar_bits = 0x3f800000u;
    view->kind = 2;
    view->flags = 0;
    parameters = (volatile GfxPrimitiveKind2Parameters *)Gfx_AllocBytes(60u);
    parameters->angle0 = 45.0f;
    parameters->angle4 = 45.0f;
    parameters->opaque12 = 0x43a00000u;
    parameters->opaque8 = 0x43700000u;
    parameters->width20 = 640;
    parameters->height24 = 480;
    parameters->opaque28 = 0;
    parameters->opaque32 = 0;
    parameters->opaque36 = 0;
    parameters->links56 = 0;
    view->parameters = (void *)parameters;
    tangent = parameters->angle4 * g_primitiveProjectionTwoF32;
    tangent *= g_primitiveProjectionPiF64;
    tangent *= g_primitiveProjectionInv360F64;
    tangent = tan(tangent);
    extent = (int32_t)(parameters->height24 << 8);
    parameters->scale40 = (float)(extent / (tangent * g_primitiveProjectionTwoF64));
    tangent = parameters->angle0 * g_primitiveProjectionTwoF32;
    tangent *= g_primitiveProjectionPiF64;
    tangent *= g_primitiveProjectionInv360F64;
    tangent = tan(tangent);
    extent = (int32_t)(parameters->width20 << 8);
    parameters->scale44 = (float)(extent / (tangent * g_primitiveProjectionTwoF64));
    parameters->center48 = (int32_t)(parameters->width20 << 8) / 2;
    parameters->center52 = (int32_t)(parameters->height24 << 8) / 2;
    view->owned_name = view->name;
    view->owned_parameters = view->parameters;
}

/* Borrowed prefix and entry views; no storage or total chain capacity inferred. */
typedef struct GfxChainNodePrefix {
    uint32_t bytes, opaque4;
    const void *next;
} GfxChainNodePrefix;
typedef struct GfxChainCopyEntry {
    void *return_address;
    const void *source;
    void *destination;
} GfxChainCopyEntry;
enum {
    ChainCopySourceAfterTwoSaves = offsetof(GfxChainCopyEntry, source) + 2*sizeof(uint32_t),
    ChainCopyDestinationAfterThreeSaves = offsetof(GfxChainCopyEntry, destination) + 3*sizeof(uint32_t),
    ChainCopyNodeLength = offsetof(GfxChainNodePrefix, bytes),
    ChainCopyNodeNext = offsetof(GfxChainNodePrefix, next)
};
typedef char GfxChainCopyLayouts[(sizeof(GfxChainNodePrefix)==12 &&
    ChainCopyNodeLength==0 && ChainCopyNodeNext==8 &&
    sizeof(GfxChainCopyEntry)==12 && ChainCopySourceAfterTwoSaves==12 &&
    ChainCopyDestinationAfterThreeSaves==20)?1:-1];
/* @original Gfx_CopyParameterChainSlots (IGN_WIN.EXE @ 0x004606D0, original source unknown)
 * Native byte-result/publication/exit scheduling exception; see windows_primitive_copy_matching.md.
 */
__declspec(naked)
void Gfx_CopyParameterChainSlots(const void *source, void *destination)
{
    __asm {
        push ebx
        push esi
        mov esi, [esp+ChainCopySourceAfterTwoSaves]
        push edi
        mov edi, [esp+ChainCopyDestinationAfterThreeSaves]
        test esi, esi
        je chain_copy_null
    chain_copy_node:
        mov ebx, [esi+ChainCopyNodeLength]
        push ebx
        call Gfx_AllocBytes
        add esp, 4
        mov ecx, eax
        xor edx, edx
        mov [edi], eax
        test ebx, ebx
        jle chain_copy_next
    chain_copy_byte:
        mov al, [edx+esi]
        inc edx
        cmp edx, ebx
        mov [ecx+edx-1], al
        jl chain_copy_byte
    chain_copy_next:
        add edi, 8
        mov esi, [esi+ChainCopyNodeNext]
        test esi, esi
        jne chain_copy_node
        mov dword ptr [edi], 0
        pop edi
        pop esi
        pop ebx
        ret
    chain_copy_null:
        mov dword ptr [edi], 0
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_CopyPrimitiveKind3Parameters (IGN_WIN.EXE @ 0x004603E0, original source unknown) */
void Gfx_CopyPrimitiveKind3Parameters(const void *source, void **destination)
{
    const uint32_t *input = (const uint32_t *)source;
    void *volatile *output = destination;
    void *allocation;
    const void *links;
    if (input != 0) {
        allocation = Gfx_AllocBytes(36u);
        *output = allocation;
        memcpy(allocation, (const void *)input, 36u);
        allocation = *output;
        links = (const void *)input[8];
        Gfx_CopyParameterChainSlots(links, (unsigned char *)allocation + 32u);
        return;
    }
    *output = 0;
}

/* @original Gfx_CopyPrimitiveKind4Parameters (IGN_WIN.EXE @ 0x00460430, original source unknown) */
void Gfx_CopyPrimitiveKind4Parameters(const GfxPrimitiveKind4Parameters *source,
    GfxPrimitiveKind4Parameters **destination)
{
    const GfxPrimitiveKind4Parameters *input = source;
    GfxPrimitiveKind4Parameters *volatile *output = destination;
    void *allocation;
    const void *links;
    if (input != 0) {
        allocation = Gfx_AllocBytes(45u);
        *output = (GfxPrimitiveKind4Parameters *)allocation;
        memcpy(allocation, (const void *)input, 45u);
        allocation = *output;
        links = (const void *)input->opaque41;
        Gfx_CopyParameterChainSlots(links, (unsigned char *)allocation + 41u);
        return;
    }
    *output = 0;
}

/* @original Gfx_CopyPrimitiveKind2Parameters (IGN_WIN.EXE @ 0x00460300, original source unknown) */
void Gfx_CopyPrimitiveKind2Parameters(const GfxPrimitiveKind2Parameters *source,
    GfxPrimitiveKind2Parameters **destination)
{
    const volatile GfxPrimitiveKind2Parameters *input = source;
    GfxPrimitiveKind2Parameters *volatile *output = destination;
    volatile GfxPrimitiveKind2Parameters *parameters;
    void *allocation;
    int32_t extent;
    double tangent;
    if (input != 0) {
        allocation = Gfx_AllocBytes(60u);
        *output = (GfxPrimitiveKind2Parameters *)allocation;
        memcpy(allocation, (const void *)input, 60u);
        parameters = *output;
        tangent = parameters->angle4 * g_primitiveProjectionTwoF32;
        tangent *= g_primitiveProjectionPiF64;
        tangent *= g_primitiveProjectionInv360F64;
        tangent = tan(tangent);
        extent = (int32_t)(parameters->height24 << 8);
        parameters->scale40 = (float)(extent / (tangent * g_primitiveProjectionTwoF64));
        tangent = parameters->angle0 * g_primitiveProjectionTwoF32;
        tangent *= g_primitiveProjectionPiF64;
        tangent *= g_primitiveProjectionInv360F64;
        tangent = tan(tangent);
        extent = (int32_t)(parameters->width20 << 8);
        parameters->scale44 = (float)(extent / (tangent * g_primitiveProjectionTwoF64));
        parameters->center48 = (int32_t)(parameters->width20 << 8) / 2;
        parameters->center52 = (int32_t)(parameters->height24 << 8) / 2;
        Gfx_CopyParameterChainSlots(input->links56, (unsigned char *)*output + 56u);
        return;
    }
    *output = 0;
}

/* @original Gfx_CopyPrimitiveKind1Parameters (IGN_WIN.EXE @ 0x004604D0, original source unknown) */
__declspec(naked)
void Gfx_CopyPrimitiveKind1Parameters(const GfxPrimitiveKind1Parameters *source,
    GfxPrimitiveKind1Parameters **destination)
{
/* Original eight-byte count/iteration frame,not extra storage or padding.
 * Full-TU C variants remain different; see windows_primitive_kind1_copy_matching.md. */
typedef struct GfxKind1CopyFrame {
    uint32_t record_count;
    uint32_t iteration;
} GfxKind1CopyFrame;
typedef char GfxKind1CopyFrame8[(sizeof(GfxKind1CopyFrame)==8 && offsetof(GfxKind1CopyFrame,record_count)==0 && offsetof(GfxKind1CopyFrame,iteration)==4)?1:-1];
enum {
    K1_WORD = sizeof(uint32_t),
    K1_SAVED = 4 * sizeof(uint32_t),
    K1_FRAME = sizeof(GfxKind1CopyFrame),
    K1_RECORDS = K1_SAVED + offsetof(GfxKind1CopyFrame,record_count),
    K1_ITERATION = K1_SAVED + offsetof(GfxKind1CopyFrame,iteration),
    K1_INPUT = K1_FRAME + K1_SAVED + sizeof(uint32_t),
    K1_OUTPUT = K1_INPUT + sizeof(uint32_t),
    K1_PARAMETER_BYTES = sizeof(GfxPrimitiveKind1Parameters),
    K1_PARAMETER_WORDS = sizeof(GfxPrimitiveKind1Parameters)/sizeof(uint32_t),
    K1_VERTEX = offsetof(GfxPrimitiveKind1Parameters,storage4),
    K1_VERTEX_AUX = offsetof(GfxPrimitiveKind1Parameters,storage8),
    K1_COUNT = offsetof(GfxPrimitiveKind1Parameters,count12),
    K1_PACKED = offsetof(GfxPrimitiveKind1Parameters,storage16),
    K1_PAIRS = offsetof(GfxPrimitiveKind1Parameters,storage20),
    K1_PAIR_AUX = offsetof(GfxPrimitiveKind1Parameters,storage24),
    K1_IDS = offsetof(GfxPrimitiveKind1Parameters,storage28),
    K1_LINKS = offsetof(GfxPrimitiveKind1Parameters,opaque32)
};
    __asm {
        sub esp, K1_FRAME
        push ebx
        push esi
        mov ebx, [esp+K1_INPUT-2*K1_WORD]
        push edi
        push ebp
        test ebx, ebx
        je k1_missing
        push K1_PARAMETER_BYTES
        mov esi, ebx
        call Gfx_AllocBytes
        mov ebp, [esp+K1_OUTPUT+K1_WORD]
        add esp, K1_WORD
        mov edi, eax
        mov ecx, K1_PARAMETER_WORDS
        mov [ebp], eax
        rep movsd
        cmp dword ptr [ebx+K1_VERTEX], 0
        mov esi, [ebx]
        je k1_vertices_done
        lea eax, [esi+esi*2]
        shl eax, 2
        push eax
        call Gfx_AllocBytes
        add esp, K1_WORD
        mov ecx, [ebp]
        test esi, esi
        mov [ecx+K1_VERTEX], eax
        jle k1_vertices_done
        xor edx, edx
k1_vertex:
        mov eax, [ebx+K1_VERTEX]
        mov ecx, [ebp]
        add eax, edx
        mov ecx, [ecx+K1_VERTEX]
        add ecx, edx
        mov edi, [eax]
        add edx, 3*K1_WORD
        dec esi
        mov [ecx], edi
        mov edi, [eax+K1_WORD]
        mov [ecx+K1_WORD], edi
        mov eax, [eax+2*K1_WORD]
        mov [ecx+2*K1_WORD], eax
        jne k1_vertex
k1_vertices_done:
        cmp dword ptr [ebx+K1_VERTEX_AUX], 0
        je k1_count_records
        mov eax, [ebp]
        mov dword ptr [eax+K1_VERTEX_AUX], 0
k1_count_records:
        mov eax, [ebx+K1_COUNT]
        mov [esp+K1_RECORDS], eax
        mov eax, [ebx+K1_PACKED]
        test eax, eax
        je k1_packed_done
        xor esi, esi
        cmp [esp+K1_RECORDS], esi
        jle k1_allocate_packed
        mov ecx, [esp+K1_RECORDS]
k1_measure_record:
        add esi, [eax+esi*K1_WORD]
        inc esi
        dec ecx
        jne k1_measure_record
k1_allocate_packed:
        lea eax, [esi*K1_WORD]
        push eax
        call Gfx_AllocBytes
        add esp, K1_WORD
        mov ecx, [ebp]
        test esi, esi
        mov [ecx+K1_PACKED], eax
        jle k1_packed_copied
        xor ecx, ecx
        mov [esp+K1_ITERATION], esi
k1_copy_packed:
        mov eax, [ebx+K1_PACKED]
        mov edi, [ebp]
        mov edx, [eax+ecx]
        mov eax, [edi+K1_PACKED]
        add ecx, K1_WORD
        dec dword ptr [esp+K1_ITERATION]
        mov [eax+ecx-K1_WORD], edx
        jne k1_copy_packed
k1_packed_copied:
        xor edi, edi
        cmp [ebx+K1_PAIRS], edi
        je k1_packed_done
        mov eax, esi
        sub eax, [ebx+K1_COUNT]
        shl eax, 3
        push eax
        call Gfx_AllocBytes
        mov ecx, [ebp]
        mov [esp+K1_ITERATION+K1_WORD], edi
        add esp, K1_WORD
        mov [ecx+K1_PAIRS], eax
        mov eax, esi
        sub eax, [ebx+K1_COUNT]
        test eax, eax
        jle k1_packed_done
k1_copy_pair:
        mov eax, [ebx+K1_PAIRS]
        mov ecx, [ebp]
        mov edx, [ecx+K1_PAIRS]
        mov eax, [eax+edi]
        add edi, 2*K1_WORD
        inc dword ptr [esp+K1_ITERATION]
        mov [edx+edi-2*K1_WORD], eax
        mov edx, [ebp]
        mov ecx, [ebx+K1_PAIRS]
        mov eax, [edx+K1_PAIRS]
        mov ecx, [ecx+edi-K1_WORD]
        mov [eax+edi-K1_WORD], ecx
        mov eax, esi
        sub eax, [ebx+K1_COUNT]
        cmp eax, [esp+K1_ITERATION]
        jg k1_copy_pair
k1_packed_done:
        cmp dword ptr [ebx+K1_PAIR_AUX], 0
        je k1_choose_ids
        mov eax, [ebp]
        mov dword ptr [eax+K1_PAIR_AUX], 0
k1_choose_ids:
        cmp dword ptr [ebx+K1_IDS], 0
        mov eax, [esp+K1_RECORDS]
        je k1_zero_ids
        shl eax, 2
        push eax
        call Gfx_AllocBytes
        add esp, K1_WORD
        mov ecx, [ebp]
        cmp dword ptr [esp+K1_RECORDS], 0
        mov [ecx+K1_IDS], eax
        jle k1_ids_done
        xor ecx, ecx
        mov edx, [esp+K1_RECORDS]
k1_copy_id:
        mov eax, [ebx+K1_IDS]
        mov edi, [ebp]
        mov esi, [eax+ecx]
        mov eax, [edi+K1_IDS]
        add ecx, K1_WORD
        dec edx
        mov [eax+ecx-K1_WORD], esi
        jne k1_copy_id
        jmp k1_ids_done
k1_zero_ids:
        shl eax, 2
        push eax
        call Gfx_AllocBytes
        add esp, K1_WORD
        mov ecx, [ebp]
        cmp dword ptr [esp+K1_RECORDS], 0
        mov [ecx+K1_IDS], eax
        jle k1_ids_done
        xor edx, edx
        mov ecx, [esp+K1_RECORDS]
k1_clear_id:
        mov eax, [ebp]
        add edx, K1_WORD
        dec ecx
        mov esi, [eax+K1_IDS]
        mov dword ptr [esi+edx-K1_WORD], 0
        jne k1_clear_id
k1_ids_done:
        mov eax, [ebp]
        mov ecx, [ebx+K1_LINKS]
        add eax, K1_LINKS
        push eax
        push ecx
        call Gfx_CopyParameterChainSlots
        add esp, 2*K1_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, K1_FRAME
        ret
k1_missing:
        mov ebp, [esp+K1_OUTPUT]
        mov dword ptr [ebp], 0
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, K1_FRAME
        ret
    }
}

/* @original Gfx_CopyPrimitiveDescriptor (IGN_WIN.EXE @ 0x0045FE30, original source unknown) */
void Gfx_CopyPrimitiveDescriptor(GfxPrimitiveDescriptorView *descriptor, int32_t id)
{
    volatile GfxPrimitiveDescriptorView *output = descriptor;
    volatile GfxPrimitiveDescriptorView *source;
    uint32_t ownership_index;
    uint32_t records;
    /* Preserve the native memory-first CMP when the pinned compiler otherwise
     * commutes it after kind1 frame recovery. Entry ID is still in EAX here;
     * the complete dispatcher match protects that register contract. */
    if (id > 7) {
        __asm {
            cmp dword ptr [g_nativeLineControl+GROW_CAPACITY], eax
            jg descriptor_id_in_range
        }
        id = 0;
    }
descriptor_id_in_range:
    if (id < 0) id = 0;
    if (id >= 0 && id <= 7) {
        switch (id) {
        case 0: Gfx_InitPrimitiveKind1(descriptor); return;
        case 1: Gfx_InitPrimitiveKind2(descriptor); return;
        case 2: Gfx_InitPrimitiveKind3(descriptor); return;
        case 3: Gfx_InitPrimitiveKind4(descriptor); return;
        case 4: Gfx_InitPrimitiveKind5(descriptor); return;
        case 5: Gfx_InitPrimitiveKind1Capacity(descriptor, 100); return;
        case 6: Gfx_InitPrimitiveKind1Capacity(descriptor, 10000); return;
        case 7: Gfx_InitPrimitiveKind1Capacity(descriptor, 100000); return;
        }
    } else {
        records = (uint32_t)g_nativeLineControl.records;
        source = ((GfxPrimitiveDescriptorView *volatile *)records)[(uint32_t)id];
        memcpy(descriptor, (const void *)source, 60u);
        Gfx_CopyAllocatedString((const char *)source->name, (char **)&output->name);
        output->owned_name = output->name;
        ownership_index = 1;
        if (source->kind == 1) {
            Gfx_CopyPrimitiveKind1Parameters((const GfxPrimitiveKind1Parameters *)source->parameters,
                (GfxPrimitiveKind1Parameters **)&output->parameters);
            output->owned_parameters = output->parameters;
            output->owned_auxiliary[0] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage4;
            output->owned_auxiliary[1] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage8;
            output->owned_auxiliary[2] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage16;
            output->owned_auxiliary[3] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage20;
            output->owned_auxiliary[4] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage24;
            output->owned_auxiliary[5] = ((volatile GfxPrimitiveKind1Parameters *)output->parameters)->storage28;
            ownership_index = 8;
        }
        if (source->kind == 2) {
            Gfx_CopyPrimitiveKind2Parameters((const GfxPrimitiveKind2Parameters *)source->parameters,
                (GfxPrimitiveKind2Parameters **)&output->parameters);
            ++ownership_index;
            *(void *volatile *)((unsigned char *)descriptor + ownership_index * 4u + 8u) = output->parameters;
        }
        if (source->kind == 3) {
            /* Original writes the cloned pointer back to the source descriptor. */
            Gfx_CopyPrimitiveKind3Parameters(source->parameters, (void **)&source->parameters);
            *(void *volatile *)((unsigned char *)descriptor + ownership_index++ * 4u + 12u) = output->parameters;
        }
        if (source->kind == 4) {
            Gfx_CopyPrimitiveKind4Parameters((const GfxPrimitiveKind4Parameters *)source->parameters,
                (GfxPrimitiveKind4Parameters **)&output->parameters);
            *(void *volatile *)((unsigned char *)descriptor + ownership_index * 4u + 12u) = output->parameters;
        }
    }
}

const float g_primitiveProjectionTwoF32 = 2.0f;
const double g_primitiveProjectionPiF64 = 3.141596;
const double g_primitiveProjectionInv360F64 = 1.0 / 360.0;
const double g_primitiveProjectionTwoF64 = 2.0;

/* @original Gfx_ClearSecondarySlotNative (IGN_WIN.EXE @ 0x0045F950, original source unknown) */
/* Native leaking growth/old-selection clearing schedule;see
 * windows_primitive_kind1_copy_matching.md.
 * The new table is deliberately never published and the old base is retained. */
__declspec(naked)
void Gfx_ClearSecondarySlotNative(int32_t scan)
{
    enum {
        SC_WORD = sizeof(uint32_t),
        SC_ARGUMENT_BEFORE_EDI = 3 * sizeof(uint32_t),
        SC_CURSOR = offsetof(GfxPointerTable,opaque_prefix)+sizeof(uint32_t),
        SC_CAPACITY = offsetof(GfxPointerTable,capacity),
        SC_RECORDS = offsetof(GfxPointerTable,records),
        SC_INCREMENT = 1000,
        SC_GROW_BYTES = 1000 * sizeof(uint32_t)
    };
    __asm {
        push ebx
        push esi
        mov esi, [esp+SC_ARGUMENT_BEFORE_EDI]
        push edi
        test esi, esi
        je sc_clear
        mov esi, dword ptr [g_nativeSecondaryControl+SC_CURSOR]
        mov ecx, esi
        cmp esi, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        jge sc_check_end
        lea eax, [esi*SC_WORD]
        add eax, dword ptr [g_nativeSecondaryControl+SC_RECORDS]
sc_scan:
        cmp dword ptr [eax], 0
        je sc_found
        add eax, SC_WORD
        inc ecx
        cmp ecx, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        jl sc_scan
        jmp sc_check_end
sc_found:
        mov dword ptr [g_nativeSecondaryControl+SC_CURSOR], ecx
sc_check_end:
        cmp ecx, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        jne sc_clear
        mov eax, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        xor ebx, ebx
        xor edi, edi
        lea ecx, [eax*SC_WORD+SC_GROW_BYTES]
        push ecx
        call Gfx_AllocBytes
        add esp, SC_WORD
        cmp dword ptr [g_nativeSecondaryControl+SC_CAPACITY], ebx
        jle sc_zero_tail
        mov edx, eax
sc_copy:
        mov ecx, dword ptr [g_nativeSecondaryControl+SC_RECORDS]
        add ebx, SC_WORD
        add edx, SC_WORD
        inc edi
        mov ecx, [ecx+ebx-SC_WORD]
        mov [edx-SC_WORD], ecx
        cmp edi, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        jl sc_copy
sc_zero_tail:
        mov edx, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        lea ecx, [edx+SC_INCREMENT]
        cmp ecx, edx
        jle sc_publish_count
        lea eax, [eax+edx*SC_WORD]
sc_zero:
        mov dword ptr [eax], 0
        add eax, SC_WORD
        inc edx
        mov ecx, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        add ecx, SC_INCREMENT
        cmp ecx, edx
        jg sc_zero
sc_publish_count:
        mov eax, dword ptr [g_nativeSecondaryControl+SC_CAPACITY]
        add dword ptr [g_nativeSecondaryControl+SC_CAPACITY], SC_INCREMENT
        mov dword ptr [g_nativeSecondaryControl+SC_CURSOR], eax
sc_clear:
        mov eax, dword ptr [g_nativeSecondaryControl+SC_RECORDS]
        mov eax, [eax+esi*SC_WORD]
        test eax, eax
        je sc_store
        push eax
        call Gfx_FreeBytes
        add esp, SC_WORD
sc_store:
        mov eax, dword ptr [g_nativeSecondaryControl+SC_RECORDS]
        pop edi
        mov dword ptr [eax+esi*SC_WORD], 0
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_PrimitiveResourceOpNative (IGN_WIN.EXE @ 0x00460150, original source unknown) */
/* Native register/live-table/fault schedule after complete-owner C trials
 * remain398..404 bytes versus419. See windows_primitive_resource_operation_matching.md.
 * No frame or new storage: offsets derive from existing checked native views. */
enum {
    PRO_WORD = sizeof(uint32_t),
    PRO_SAVED = 4 * sizeof(uint32_t),
    PRO_DESCRIPTOR = PRO_SAVED + sizeof(uint32_t),
    PRO_ID = PRO_DESCRIPTOR + sizeof(uint32_t),
    PRO_CURSOR = offsetof(GfxPointerTable,opaque_prefix),
    PRO_CAPACITY = offsetof(GfxPointerTable,capacity),
    PRO_RECORDS = offsetof(GfxPointerTable,records),
    PRO_DESCRIPTOR_BYTES = sizeof(GfxPrimitiveDescriptorView),
    PRO_DESCRIPTOR_WORDS = sizeof(GfxPrimitiveDescriptorView)/sizeof(uint32_t),
    PRO_KIND = offsetof(GfxPrimitiveDescriptorView,kind),
    PRO_PARAMETERS = offsetof(GfxPrimitiveDescriptorView,parameters)
};
__declspec(naked)
int32_t Gfx_PrimitiveResourceOpNative(const GfxPrimitiveDescriptorView *descriptor, int32_t id)
{
    __asm {
        push ebx
        push esi
        mov ebx, [esp+PRO_ID-2*PRO_WORD]
        push edi
        push ebp
pro_retry:
        cmp dword ptr [esp+PRO_DESCRIPTOR], 0
        je pro_remove
        test ebx, ebx
        jne pro_validate
        mov eax, dword ptr [g_nativeLineControl+PRO_CURSOR]
        cmp dword ptr [g_nativeLineControl+PRO_CAPACITY], eax
        jg pro_select
        push OFFSET g_nativeLineControl
        xor ebx, ebx
        call Gfx_GrowPointerTable
        add esp, PRO_WORD
        jmp pro_retry
pro_remove:
        cmp ebx, 7
        jle pro_removed
        cmp ebx, dword ptr [g_nativeLineControl+PRO_CAPACITY]
        jge pro_removed
        mov eax, dword ptr [g_nativeLineControl+PRO_RECORDS]
        mov eax, [eax+ebx*PRO_WORD]
        test eax, eax
        je pro_remove_allocation
        push eax
        call Gfx_FreePrimitiveCurrentFields
        add esp, PRO_WORD
pro_remove_allocation:
        mov eax, dword ptr [g_nativeLineControl+PRO_RECORDS]
        mov ecx, [eax+ebx*PRO_WORD]
        push ecx
        call Gfx_FreeBytes
        add esp, PRO_WORD
        mov ecx, dword ptr [g_nativeLineControl+PRO_RECORDS]
        mov dword ptr [ecx+ebx*PRO_WORD], 0
        cmp ebx, dword ptr [g_nativeLineControl+PRO_CURSOR]
        jge pro_removed
        mov dword ptr [g_nativeLineControl+PRO_CURSOR], ebx
pro_removed:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
pro_select:
        mov ebx, dword ptr [g_nativeLineControl+PRO_CURSOR]
        lea ecx, [ebx+1]
        cmp ecx, dword ptr [g_nativeLineControl+PRO_CAPACITY]
        jge pro_cursor_ready
        lea eax, [ecx*PRO_WORD]
        add eax, dword ptr [g_nativeLineControl+PRO_RECORDS]
pro_scan:
        cmp dword ptr [eax], 0
        je pro_cursor_ready
        add eax, PRO_WORD
        inc ecx
        cmp ecx, dword ptr [g_nativeLineControl+PRO_CAPACITY]
        jl pro_scan
pro_cursor_ready:
        mov dword ptr [g_nativeLineControl+PRO_CURSOR], ecx
        jmp pro_publish
pro_validate:
        jl pro_invalid
        cmp ebx, dword ptr [g_nativeLineControl+PRO_CAPACITY]
        jge pro_invalid
pro_publish:
        lea esi, [ebx*PRO_WORD]
        mov eax, dword ptr [g_nativeLineControl+PRO_RECORDS]
        mov eax, [esi+eax]
        test eax, eax
        je pro_ensure_record
        push eax
        call Gfx_FreePrimitiveCurrentFields
        add esp, PRO_WORD
pro_ensure_record:
        mov edi, dword ptr [g_nativeLineControl+PRO_RECORDS]
        add edi, esi
        cmp dword ptr [edi], 0
        jne pro_copy
        push PRO_DESCRIPTOR_BYTES
        call Gfx_AllocBytes
        add esp, PRO_WORD
        mov [edi], eax
pro_copy:
        mov eax, dword ptr [g_nativeLineControl+PRO_RECORDS]
        mov ecx, PRO_DESCRIPTOR_WORDS
        mov ebp, [esi+eax]
        mov esi, [esp+PRO_DESCRIPTOR]
        mov edi, ebp
        push ebp
        rep movsd
        mov ecx, [esp+PRO_DESCRIPTOR+PRO_WORD]
        mov eax, [ecx]
        push eax
        call Gfx_CopyAllocatedString
        add esp, 2*PRO_WORD
        cmp dword ptr [ebp+PRO_KIND], 1
        jne pro_kind2
        lea eax, [ebp+PRO_PARAMETERS]
        mov ecx, [esp+PRO_DESCRIPTOR]
        push eax
        mov edx, [ecx+PRO_PARAMETERS]
        push edx
        call Gfx_CopyPrimitiveKind1Parameters
        add esp, 2*PRO_WORD
pro_kind2:
        cmp dword ptr [ebp+PRO_KIND], 2
        jne pro_kind3
        lea eax, [ebp+PRO_PARAMETERS]
        mov ecx, [esp+PRO_DESCRIPTOR]
        push eax
        mov edx, [ecx+PRO_PARAMETERS]
        push edx
        call Gfx_CopyPrimitiveKind2Parameters
        add esp, 2*PRO_WORD
pro_kind3:
        cmp dword ptr [ebp+PRO_KIND], 3
        jne pro_kind4
        lea eax, [ebp+PRO_PARAMETERS]
        mov ecx, [esp+PRO_DESCRIPTOR]
        push eax
        mov edx, [ecx+PRO_PARAMETERS]
        push edx
        call Gfx_CopyPrimitiveKind3Parameters
        add esp, 2*PRO_WORD
pro_kind4:
        cmp dword ptr [ebp+PRO_KIND], 4
        jne pro_return
        add ebp, PRO_PARAMETERS
        mov eax, [esp+PRO_DESCRIPTOR]
        push ebp
        mov ecx, [eax+PRO_PARAMETERS]
        push ecx
        call Gfx_CopyPrimitiveKind4Parameters
        add esp, 2*PRO_WORD
pro_return:
        mov eax, ebx
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
pro_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_FreePrimitiveBytes (IGN_WIN.EXE @ 0x00460720, original source unknown) */
void Gfx_FreePrimitiveBytes(void *allocation)
{
    if (allocation != 0) Gfx_FreeBytes(allocation);
}

/* Borrowed record prefix, not a storage owner or payload-capacity claim. */
typedef struct GfxKeyedRecordHeader {
    uint32_t key;
    struct GfxKeyedRecordHeader *next;
    uint32_t unconsumed;
} GfxKeyedRecordHeader;
typedef char Gfx_KeyedRecordKey0[(offsetof(GfxKeyedRecordHeader, key) == 0) ? 1 : -1];
typedef char Gfx_KeyedRecordNext4[(offsetof(GfxKeyedRecordHeader, next) == 4) ? 1 : -1];
typedef char Gfx_KeyedRecordPrefix12[(sizeof(GfxKeyedRecordHeader) == 12) ? 1 : -1];

/* @original sub_00463760 (IGN_WIN.EXE @ 0x00463760, original source unknown)
 * @fidelity EXACT
 * The first record starts four bytes into storage; later links point directly
 * to records. Preserve wrapped addresses, including storage == 0xFFFFFFFC.
 */
void *sub_00463760(void *storage, uint32_t key)
{
    GfxKeyedRecordHeader *entry;
    if (storage == 0) return 0;
    entry = (GfxKeyedRecordHeader *)((uint32_t)storage + 4u);
    while (entry != 0) {
        if (entry->key == key) return (void *)((uint32_t)entry + 12u);
        entry = entry->next;
    }
    return 0;
}

/* @original sub_00463730 (IGN_WIN.EXE @ 0x00463730, original source unknown)
 * @fidelity EXACT
 * A hit returns its payload; a miss publishes/returns the allocation base.
 * The allocation remains uninitialized, and size + 12 wraps without checks.
 */
void *sub_00463730(uint32_t key, void **storage, uint32_t size)
{
    void *result = sub_00463760(*storage, key);
    if (result == 0) {
        result = Gfx_AllocBytes(size + 12u);
        *storage = result;
    }
    return result;
}

typedef char Gfx_PackingReleaseFrameLayout[(
    sizeof(GfxPackingReleaseFrame)==28 &&
    offsetof(GfxPackingReleaseFrame,saved_ebp)==0 &&
    offsetof(GfxPackingReleaseFrame,saved_edi)==4 &&
    offsetof(GfxPackingReleaseFrame,saved_esi)==8 &&
    offsetof(GfxPackingReleaseFrame,saved_ebx)==12 &&
    offsetof(GfxPackingReleaseFrame,previous_bucket)==16 &&
    offsetof(GfxPackingReleaseFrame,return_address)==20 &&
    offsetof(GfxPackingReleaseFrame,descriptor)==24 &&
    sizeof(void *)==4 && sizeof(uint32_t)==4) ? 1 : -1];


/* @original Gfx_ConvertRgb24To565 (IGN_WIN.EXE @ 0x00463C60, original source unknown)
 * Byte pitches advance rows independently; nonpositive width still advances both
 * row pointers. Do not add pitch, overlap, alignment or format checks. */
/* Complete-owner C forms emit103..105 bytes and change the read/register/row
 * schedule. Symbolic native exception: windows_resource_color_helpers.md. */
__declspec(naked)
void Gfx_ConvertRgb24To565(const uint8_t *source, int32_t width, int32_t height,
    int32_t source_pitch, uint8_t *destination, int32_t destination_pitch)
{
    enum {
        RGB_WORD = sizeof(uint32_t),
        RGB_SAVED = 4 * RGB_WORD,
        RGB_SOURCE = RGB_SAVED + RGB_WORD,
        RGB_WIDTH = RGB_SOURCE + RGB_WORD,
        RGB_HEIGHT = RGB_WIDTH + RGB_WORD,
        RGB_SOURCE_PITCH = RGB_HEIGHT + RGB_WORD,
        RGB_DESTINATION = RGB_SOURCE_PITCH + RGB_WORD,
        RGB_DESTINATION_PITCH = RGB_DESTINATION + RGB_WORD
    };
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, [esp+RGB_HEIGHT]
        test ebp, ebp
        jle rgb565_done
        mov eax, [esp+RGB_SOURCE]
rgb565_row:
        mov edi, eax
        mov esi, [esp+RGB_DESTINATION]
        cmp dword ptr [esp+RGB_WIDTH], 0
        jle rgb565_next_row
        mov ecx, [esp+RGB_WIDTH]
rgb565_pixel:
        xor dx, dx
        add esi, 2
        xor bx, bx
        mov dl, [edi]
        and dx, 0f8h
        mov bl, [edi+1]
        shl dx, 5
        add edi, 3
        and bx, 0fch
        add dx, bx
        mov bl, [edi-1]
        shr bl, 3
        dec ecx
        movzx bx, bl
        lea edx, [ebx+edx*8]
        mov [esi-2], dx
        jne rgb565_pixel
rgb565_next_row:
        add eax, [esp+RGB_SOURCE_PITCH]
        mov ecx, [esp+RGB_DESTINATION_PITCH]
        add [esp+RGB_DESTINATION], ecx
        dec ebp
        jne rgb565_row
rgb565_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}


/* Only the observed [-299,299] square entries; not an allocation bound. */
extern int32_t g_resourceSquareSpan[599];
int32_t *volatile g_resourceSquareTable = 0; /* VA004BACEC, initialized zero */
void Gfx_InitResourceSquares(void);
int32_t Gfx_FindNearestResourceColor(const int32_t *target_rgb, const uint8_t *palette, uint8_t *output_slot);

/* @original Gfx_BuildResourceColorCube (IGN_WIN.EXE @ 0x00463B00, original source unknown) */
void Gfx_BuildResourceColorCube(const uint8_t *palette, uint8_t *output)
{
    int32_t red, rgb[3], green, blue;
    Gfx_InitResourceSquares();
    for (red = 0; red < 256; red += 8) {
        rgb[0] = red;
        for (green = 0; green < 256; green += 8) {
            rgb[1] = green;
            for (blue = 0; blue < 256; blue += 8) {
                rgb[2] = blue;
                *output = (uint8_t)Gfx_FindNearestResourceColor(rgb, palette, output);
                ++output;
            }
        }
    }
}

/* @original Gfx_InitResourceSquares (IGN_WIN.EXE @ 0x00463B70, original source unknown) */
/* Complete-owner C mirror forms retain different registers/encodings;
 * symbolic live-root/readback exception: windows_resource_palette_helpers.md. */
__declspec(naked)
void Gfx_InitResourceSquares(void)
{
    enum { RESOURCE_SQUARE_CENTER = 299 * sizeof(int32_t) };
    __asm {
        push esi
        mov eax, offset g_resourceSquareSpan + RESOURCE_SQUARE_CENTER
        cmp g_resourceSquareTable, eax
        je resource_squares_done
        xor edx, edx
        mov g_resourceSquareTable, eax
resource_squares_next:
        lea esi, [edx*4]
        mov eax, edx
        imul eax, edx
        mov ecx, g_resourceSquareTable
        inc edx
        mov [ecx+esi], eax
        mov ecx, g_resourceSquareTable
        mov eax, [ecx+esi]
        sub ecx, esi
        cmp edx, 300
        mov [ecx], eax
        jl resource_squares_next
resource_squares_done:
        pop esi
        ret
    }
}

/* @original Gfx_FindNearestResourceColor (IGN_WIN.EXE @ 0x00463BC0, original source unknown) */
/* Preserve all three signed comparisons and the uninitialized fallback read
 * from the word later reused for the palette cursor. The third argument is
 * passed by the cube builder but is never consumed. See the palette evidence. */
__declspec(naked)
int32_t Gfx_FindNearestResourceColor(const int32_t *target_rgb,
    const uint8_t *palette, uint8_t *output_slot)
{
    typedef struct GfxResourceNearestFrame {
        const uint8_t *palette_cursor;
        int32_t best_distance;
        int32_t index;
    } GfxResourceNearestFrame;
    typedef char ResourceNearestFrameLayout[(sizeof(GfxResourceNearestFrame)==12 &&
        offsetof(GfxResourceNearestFrame,palette_cursor)==0 &&
        offsetof(GfxResourceNearestFrame,best_distance)==4 &&
        offsetof(GfxResourceNearestFrame,index)==8) ? 1 : -1];
    enum {
        RN_WORD = sizeof(uint32_t),
        RN_FRAME = sizeof(GfxResourceNearestFrame),
        RN_SAVED = 4 * RN_WORD,
        RN_CURSOR = RN_SAVED + offsetof(GfxResourceNearestFrame,palette_cursor),
        RN_BEST = RN_SAVED + offsetof(GfxResourceNearestFrame,best_distance),
        RN_INDEX = RN_SAVED + offsetof(GfxResourceNearestFrame,index),
        RN_TARGET = RN_SAVED + RN_FRAME + RN_WORD,
        RN_PALETTE = RN_TARGET + RN_WORD
    };
    __asm {
        sub esp, RN_FRAME
        mov dword ptr [esp+RN_BEST-RN_SAVED], 7f000000h
        mov edx, [esp+RN_TARGET-RN_SAVED]
        push ebx
        mov eax, [esp+RN_CURSOR-RN_SAVED+RN_WORD]
        push esi
        push edi
        xor esi, esi
        mov [esp+RN_INDEX-RN_WORD], esi
        push ebp
resource_nearest_next:
        mov ecx, [esp+RN_PALETTE]
        mov ebx, [edx]
        add ecx, esi
        mov ebp, g_resourceSquareTable
        mov [esp+RN_CURSOR], ecx
        xor ecx, ecx
        mov edi, [esp+RN_CURSOR]
        mov cl, [edi]
        sub ebx, ecx
        mov ebx, [ebp+ebx*4]
        cmp ebx, [esp+RN_BEST]
        jge resource_nearest_continue
        mov ebp, [edx+RN_WORD]
        xor ecx, ecx
        mov cl, [edi+1]
        mov edi, g_resourceSquareTable
        sub ebp, ecx
        add ebx, [edi+ebp*4]
        cmp ebx, [esp+RN_BEST]
        jge resource_nearest_continue
        mov edi, [esp+RN_CURSOR]
        mov ebp, [edx+2*RN_WORD]
        xor ecx, ecx
        mov cl, [edi+2]
        mov edi, g_resourceSquareTable
        sub ebp, ecx
        add ebx, [edi+ebp*4]
        cmp ebx, [esp+RN_BEST]
        jge resource_nearest_continue
        mov eax, [esp+RN_INDEX]
        mov [esp+RN_BEST], ebx
resource_nearest_continue:
        add esi, 3
        inc dword ptr [esp+RN_INDEX]
        cmp dword ptr [esp+RN_INDEX], 256
        jl resource_nearest_next
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RN_FRAME
        ret
    }
}


/* Native queue views share the canonical resource scratch span,including
 * existing resource/audio/lightmap aliases. Incomplete arrays imply no capacity. */
typedef struct GfxResourceDrawLink {
    struct GfxResourceDrawLink *next;
    int32_t word_index;
} GfxResourceDrawLink;
typedef char GfxResourceDrawLinkLayout[(sizeof(GfxResourceDrawLink)==8 &&
    offsetof(GfxResourceDrawLink,next)==0 &&
    offsetof(GfxResourceDrawLink,word_index)==4) ? 1 : -1];
extern volatile GfxResourceDrawLink g_resourceDrawSentinel;
extern GfxResourceDrawLink *volatile g_resourceDrawBuckets[1024];
extern volatile uint32_t g_resourceDrawCount;
extern uint32_t *volatile g_resourceDrawVertexCursor;
extern uint32_t *volatile g_resourceDrawNodeCursor;
extern volatile uint32_t g_resourceDrawState;
extern uint32_t g_resourceDrawVertexBase[];
extern uint32_t g_resourceDrawNodeBase[];
extern uint32_t g_resourceDrawStream[];
extern volatile uint32_t g_resourceDrawPacketWords[];

/* @original Gfx_ResourceDrawNoop (IGN_WIN.EXE @ 0x0045F020, original source unknown)
 * The complete original is a single RET; no missing behavior is stubbed. */
void Gfx_ResourceDrawNoop(void)
{
}

/* @original Gfx_ResetResourceDrawQueue (IGN_WIN.EXE @ 0x0045F390, original source unknown) */
void Gfx_ResetResourceDrawQueue(void)
{
    int i;
    g_resourceDrawSentinel.next = 0;
    g_resourceDrawSentinel.word_index = 0;
    for (i = 0; i < 1024; ++i)
        g_resourceDrawBuckets[i] = (GfxResourceDrawLink *)&g_resourceDrawSentinel;
    g_resourceDrawCount = 0;
    g_resourceDrawVertexCursor = g_resourceDrawVertexBase;
    g_resourceDrawNodeCursor = g_resourceDrawNodeBase;
    g_resourceDrawState = 0;
}

/* @original Gfx_FlushResourceDrawQueue (IGN_WIN.EXE @ 0x0045F3E0, original source unknown) */
/* Whole-owner C variants emit165..170 bytes and change saved registers and
 * live-copy scheduling; symbolic exception: windows_resource_draw_queue.md. */
__declspec(naked)
void Gfx_FlushResourceDrawQueue(void)
{
    typedef struct GfxResourceDrawFrame {
        uint32_t saved_edi;
        uint32_t saved_esi;
        uint32_t *coordinate;
        uint32_t *stream;
        uint32_t opaque8;
        uint32_t opaque12;
        uint32_t coordinate_words[10];
    } GfxResourceDrawFrame;
    typedef char ResourceDrawFrameLayout[(sizeof(GfxResourceDrawFrame)==64 &&
        offsetof(GfxResourceDrawFrame,coordinate)==8 &&
        offsetof(GfxResourceDrawFrame,stream)==12 &&
        offsetof(GfxResourceDrawFrame,opaque8)==16 &&
        offsetof(GfxResourceDrawFrame,opaque12)==20 &&
        offsetof(GfxResourceDrawFrame,coordinate_words)==24) ? 1 : -1];
    enum {
        RQ_WORD = sizeof(uint32_t),
        RQ_SAVED = 2 * RQ_WORD,
        RQ_LOCAL = sizeof(GfxResourceDrawFrame) - RQ_SAVED,
        RQ_COORDINATE = offsetof(GfxResourceDrawFrame,coordinate),
        RQ_STREAM = offsetof(GfxResourceDrawFrame,stream),
        RQ_ZERO8 = offsetof(GfxResourceDrawFrame,opaque8),
        RQ_ZERO12 = offsetof(GfxResourceDrawFrame,opaque12),
        RQ_COORDINATES = offsetof(GfxResourceDrawFrame,coordinate_words),
        RQ_LAST_BUCKET = sizeof(g_resourceDrawBuckets) - RQ_WORD,
        RQ_NEXT = offsetof(GfxResourceDrawLink,next),
        RQ_INDEX = offsetof(GfxResourceDrawLink,word_index)
    };
    __asm {
        sub esp, RQ_LOCAL
        lea eax, [esp+RQ_COORDINATES-RQ_SAVED]
        push esi
        push edi
        xor esi, esi
        mov [esp+RQ_COORDINATE], eax
        mov [esp+RQ_ZERO8], esi
        mov edx, offset g_resourceDrawBuckets + RQ_LAST_BUCKET
        mov [esp+RQ_ZERO12], esi
        mov dword ptr [esp+RQ_STREAM], offset g_resourceDrawStream
        mov [esp+RQ_COORDINATES], esi
resource_draw_bucket:
        mov ecx, [edx]
        cmp dword ptr [ecx+RQ_NEXT], 0
        je resource_draw_previous
        lea edi, [g_resourceDrawStream+esi*4]
resource_draw_link:
        mov eax, [ecx+RQ_INDEX]
        add edi, 4*RQ_WORD
        add esi, 4
        mov eax, [g_resourceDrawPacketWords+eax*4]
        mov [edi-4*RQ_WORD], eax
        mov eax, [ecx+RQ_INDEX]
        mov eax, [g_resourceDrawPacketWords+eax*4+RQ_WORD]
        mov [edi-3*RQ_WORD], eax
        mov eax, [ecx+RQ_INDEX]
        mov eax, [g_resourceDrawPacketWords+eax*4+2*RQ_WORD]
        mov [edi-2*RQ_WORD], eax
        mov eax, [ecx+RQ_INDEX]
        mov eax, [g_resourceDrawPacketWords+eax*4+3*RQ_WORD]
        mov [edi-RQ_WORD], eax
        mov ecx, [ecx+RQ_NEXT]
        cmp dword ptr [ecx+RQ_NEXT], 0
        jne resource_draw_link
resource_draw_previous:
        sub edx, RQ_WORD
        cmp edx, offset g_resourceDrawBuckets
        jae resource_draw_bucket
        mov dword ptr [g_resourceDrawStream+esi*4], 0
        inc esi
        cmp esi, 2
        jle resource_draw_done
        lea eax, [esp+RQ_COORDINATE]
        push eax
        call Gfx_DrawListDispatch
        add esp, RQ_WORD
resource_draw_done:
        pop edi
        pop esi
        add esp, RQ_LOCAL
        ret
    }
}


/* Shared screen projection constants from the math3d numeric contribution. */
extern const volatile float g_math3dLightmapScale;
extern const volatile float g_resourceProjectCenterX;
extern const volatile float g_resourceProjectCenterY;
typedef struct GfxResourceVector3f { float x, y, z; } GfxResourceVector3f;
typedef struct GfxResourceVector3d { double x, y, z; } GfxResourceVector3d;
typedef struct GfxResourceMatrix3f { float value[9]; } GfxResourceMatrix3f;
typedef char GfxResourceProjectionTypes[(sizeof(GfxResourceVector3f)==12 &&
    sizeof(GfxResourceVector3d)==24 && sizeof(GfxResourceMatrix3f)==36 &&
    offsetof(GfxResourceVector3d,y)==8 &&
    offsetof(GfxResourceVector3d,z)==16) ? 1 : -1];

/* @original Gfx_ProjectResourceVertices (IGN_WIN.EXE @ 0x0045EEA0, original source unknown) */
/* Seventeen whole-owner C forms change native x87 lifetime,copy/publication
 * order and frame/register schedule. Preserve the real ST(0) ftol interface;
 * see windows_resource_projection.md. */
extern __int64 __cdecl _ftol(void);
__declspec(naked)
void Gfx_ProjectResourceVertices(const GfxPrimitiveKind1Parameters *vertices,
    const GfxPrimitiveKind2Parameters *projection,
    const GfxResourceMatrix3f *matrix, void *unused_output,
    float translate_x, float translate_y, float translate_z)
{
    typedef struct GfxResourceProjectionFrame {
        uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
        float x_scale, y_scale;
        int32_t center_y;
        uint32_t return_address;
        const GfxPrimitiveKind1Parameters *vertices;
        const GfxPrimitiveKind2Parameters *projection;
        const GfxResourceMatrix3f *matrix;
        void *unused_output;
        float translate_x, translate_y, translate_z;
    } GfxResourceProjectionFrame;
    typedef char ResourceProjectionFrameLayout[(sizeof(GfxResourceProjectionFrame)==60 &&
        offsetof(GfxResourceProjectionFrame,x_scale)==16 &&
        offsetof(GfxResourceProjectionFrame,y_scale)==20 &&
        offsetof(GfxResourceProjectionFrame,center_y)==24 &&
        offsetof(GfxResourceProjectionFrame,return_address)==28 &&
        offsetof(GfxResourceProjectionFrame,vertices)==32 &&
        offsetof(GfxResourceProjectionFrame,matrix)==40 &&
        offsetof(GfxResourceProjectionFrame,translate_x)==48) ? 1 : -1];
    enum {
        RP_WORD = sizeof(uint32_t),
        RP_SAVED = 4*RP_WORD,
        RP_RETURN = offsetof(GfxResourceProjectionFrame,return_address),
        RP_LOCAL = RP_RETURN-RP_SAVED,
        RP_XSCALE = offsetof(GfxResourceProjectionFrame,x_scale),
        RP_YSCALE = offsetof(GfxResourceProjectionFrame,y_scale),
        RP_CENTERY = offsetof(GfxResourceProjectionFrame,center_y),
        RP_VERTICES = offsetof(GfxResourceProjectionFrame,vertices),
        RP_PROJECTION = offsetof(GfxResourceProjectionFrame,projection),
        RP_MATRIX = offsetof(GfxResourceProjectionFrame,matrix),
        RP_TX = offsetof(GfxResourceProjectionFrame,translate_x),
        RP_TY = offsetof(GfxResourceProjectionFrame,translate_y),
        RP_TZ = offsetof(GfxResourceProjectionFrame,translate_z),
        RP_SCALE44 = offsetof(GfxPrimitiveKind2Parameters,scale44),
        RP_SCALE40 = offsetof(GfxPrimitiveKind2Parameters,scale40),
        RP_CENTER48 = offsetof(GfxPrimitiveKind2Parameters,center48),
        RP_CENTER52 = offsetof(GfxPrimitiveKind2Parameters,center52),
        RP_STORAGE = offsetof(GfxPrimitiveKind1Parameters,storage4),
        RP_COUNT = offsetof(GfxPrimitiveKind1Parameters,count0),
        RP_VERTEX = sizeof(GfxResourceVector3f)
    };
    __asm {
        mov ecx, [esp+RP_PROJECTION-RP_RETURN]
        sub esp, RP_LOCAL
        push ebx
        mov eax, [ecx+RP_CENTER52]
        push esi
        mov edx, [ecx+RP_SCALE44]
        push edi
        mov esi, [ecx+RP_CENTER48]
        push ebp
        mov ecx, [ecx+RP_SCALE40]
        mov [esp+RP_CENTERY], eax
        mov [esp+RP_XSCALE], edx
        mov eax, [esp+RP_VERTICES]
        mov [esp+RP_YSCALE], ecx
        mov ebx, [eax+RP_STORAGE]
        mov ebp, [eax+RP_COUNT]
        test ebp, ebp
        jle resource_project_done
        fld dword ptr [esp+RP_TX]
        fld dword ptr [esp+RP_TY]
        fld dword ptr [esp+RP_TZ]
        mov edi, [esp+RP_MATRIX]
resource_project_vertex:
        fld dword ptr [ebx]
        fmul dword ptr [edi]
        fld dword ptr [ebx+8]
        fmul dword ptr [edi+24]
        add ebx, RP_VERTEX
        faddp st(1), st(0)
        fld dword ptr [ebx-8]
        fmul dword ptr [edi+12]
        faddp st(1), st(0)
        fadd st(0), st(3)
        fld dword ptr [ebx-12]
        fmul dword ptr [edi+4]
        fld dword ptr [ebx-4]
        fmul dword ptr [edi+28]
        faddp st(1), st(0)
        fld dword ptr [ebx-8]
        fmul dword ptr [edi+16]
        faddp st(1), st(0)
        fadd st(0), st(3)
        fld dword ptr [ebx-12]
        fmul dword ptr [edi+8]
        fld dword ptr [ebx-8]
        fmul dword ptr [edi+20]
        faddp st(1), st(0)
        fld dword ptr [ebx-4]
        fmul dword ptr [edi+32]
        faddp st(1), st(0)
        fadd st(0), st(3)
        fxch st(2)
        fmul dword ptr [esp+RP_XSCALE]
        fdiv st(0), st(2)
        call _ftol
        fmul dword ptr [esp+RP_YSCALE]
        add eax, esi
        mov ecx, g_resourceDrawNodeCursor
        fdiv st(0), st(1)
        mov [ecx], eax
        add g_resourceDrawNodeCursor, RP_WORD
        call _ftol
        mov ecx, [esp+RP_CENTERY]
        add ecx, eax
        mov eax, g_resourceDrawNodeCursor
        mov [eax], ecx
        add g_resourceDrawNodeCursor, RP_WORD
        call _ftol
        mov ecx, g_resourceDrawNodeCursor
        mov [ecx], eax
        add g_resourceDrawNodeCursor, RP_WORD
        dec ebp
        jne resource_project_vertex
        fstp st(0)
        fstp st(0)
        fstp st(0)
resource_project_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, RP_LOCAL
        ret
    }
}

/* @original Gfx_ProjectResourcePoint (IGN_WIN.EXE @ 0x0045EFA0, original source unknown) */
void Gfx_ProjectResourcePoint(const GfxResourceVector3d *point,
    const GfxResourceMatrix3f *matrix, GfxResourceVector3d *output,
    const GfxResourceVector3d *translation)
{
    const volatile GfxResourceVector3d *input = point;
    const volatile GfxResourceMatrix3f *rotation = matrix;
    const volatile GfxResourceVector3d *offset = translation;
    volatile GfxResourceVector3d *result = output;
    double x, y, z;
    float matrix_x;
    y = rotation->value[7] * input->z;
    y += rotation->value[1] * input->x;
    y += rotation->value[4] * input->y;
    y += offset->y;
    z = rotation->value[5] * input->y;
    z += rotation->value[2] * input->x;
    z += rotation->value[8] * input->z;
    z += offset->z;
    x = rotation->value[3] * input->y;
    x += rotation->value[6] * input->z;
    matrix_x = rotation->value[0];
    x += matrix_x * input->x;
    x += offset->x;
    x *= g_math3dLightmapScale;
    x /= z;
    result->x = x + g_resourceProjectCenterX;
    y *= g_math3dLightmapScale;
    y /= z;
    result->y = y + g_resourceProjectCenterY;
    result->z = z;
}


extern const volatile double g_resourceRotationScale;
/* @original Gfx_BuildResourceRotation (IGN_WIN.EXE @ 0x0045EA20, original source unknown) */
void Gfx_BuildResourceRotation(GfxResourceMatrix3f *output,
    uint32_t phase_x, uint32_t phase_y, uint32_t phase_z)
{
    volatile GfxResourceMatrix3f *result = output;
    double cz, cx, sx, cy, sy, sy_sx;
    /* Observed binary32 intermediates: SY*CX at +0, SZ at +4. */
    volatile float sz;
    float sy_cx;
    cx = (double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        (((phase_x + 0x40000000u) & 0xfff3ffffu) >> 18)) * g_resourceRotationScale;
    sx = (double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        ((phase_x & 0xfff3ffffu) >> 18)) * g_resourceRotationScale;
    cy = (double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        (((phase_y + 0x40000000u) & 0xfff3ffffu) >> 18)) * g_resourceRotationScale;
    sy = (double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        ((phase_y & 0xfff3ffffu) >> 18)) * g_resourceRotationScale;
    cz = (double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        (((phase_z + 0x40000000u) & 0xfff3ffffu) >> 18)) * g_resourceRotationScale;
    sz = (float)((double)*(const int32_t *)((unsigned char *)g_nativeSineTable +
        ((phase_z & 0xfff3ffffu) >> 18)) * g_resourceRotationScale);
    result->value[0] = (float)(cy * cx);
    result->value[1] = (float)-(cy * sx);
    result->value[2] = (float)sy;
    sy_cx = (float)(sy * cx);
    { double v = sx * cz; v += sy_cx * sz; result->value[3] = (float)v; }
    sy_sx = sy * sx;
    { double v = cx * cz; v -= sz * sy_sx; result->value[4] = (float)v; }
    result->value[5] = (float)-(sz * cy);
    result->value[6] = (float)(sx * sz - sy_cx * cz);
    { double v = sy_sx * cz; v += sz * cx; result->value[7] = (float)v; }
    result->value[8] = (float)(cz * cy);
}


/* @original Gfx_TickNamedPrimitivePrefix (IGN_WIN.EXE @ 0x00460AF0, original source unknown) */
void Gfx_TickNamedPrimitivePrefix(uint32_t unused_word)
{
    uint32_t id = 0;
    volatile GfxNamedPrimitiveDescriptor *record;

    (void)unused_word;
    if (*(const volatile uint32_t *)g_nativePrimitiveControl.records == 0) {
        do {
            record = (volatile GfxNamedPrimitiveDescriptor *)
                ((const volatile uint32_t *)g_nativeNamedControl.records)[id];
            --record->prefix.opaque4;
            record = (volatile GfxNamedPrimitiveDescriptor *)
                ((const volatile uint32_t *)g_nativeNamedControl.records)[id];
            if (record->prefix.opaque8 == 1 && record->prefix.opaque4 == 0) {
                Gfx_NamedPrimitiveOpNative(0, (int32_t)id);
            }
            ++id;
        } while (((const volatile uint32_t *)g_nativePrimitiveControl.records)[id] == 0);
    }
}

/* Private ABI view: four saved registers,return,and two original arguments. */
typedef struct GfxNamedStemFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx, return_address;
    GfxNamedPrimitiveDescriptor *output;
    const char *name;
} GfxNamedStemFrame;
enum {
    NS_WORD = sizeof(uint32_t),
    NS_OUTPUT = offsetof(GfxNamedStemFrame, output),
    NS_NAME = offsetof(GfxNamedStemFrame, name),
    NS_CAPACITY = offsetof(GfxPointerTable, capacity),
    NS_RECORDS = offsetof(GfxPointerTable, records),
    NS_STEM_LIMIT = 256
};
typedef char Gfx_NamedStemFrameLayout[(sizeof(GfxNamedStemFrame)==28 &&
    NS_WORD==4 && NS_OUTPUT==20 && NS_NAME==24 &&
    NS_CAPACITY==8 && NS_RECORDS==12 &&
    offsetof(GfxNamedPrimitiveDefault,name)==0) ? 1 : -1];

/* @original Gfx_CopyNamedPrimitiveByStem (IGN_WIN.EXE @ 0x00460BE0, original source unknown)
 * Complete-owner C forms retain153/155 bytes instead of154. Preserve the native
 * EBP-based compare,live count/record reloads and repeated real descriptor copies.
 * See windows_resource_named_selection.md for the assembly exception.
 */
__declspec(naked)
void Gfx_CopyNamedPrimitiveByStem(GfxNamedPrimitiveDescriptor *output, const char *name)
{
    __asm {
        push ebx
        push esi
        mov esi, [esp+NS_NAME-2*NS_WORD]
        push edi
        push ebp
        test esi, esi
        jne short stem_length_start
        mov eax, [esp+NS_OUTPUT]
        push eax
        call Gfx_CopyNamedPrimitiveDefault
        add esp, NS_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
stem_length_start:
        xor edi, edi
stem_length_loop:
        mov al, [esi+edi]
        test al, al
        je short stem_length_done
        cmp al, '.'
        je short stem_length_done
        inc edi
        cmp edi, NS_STEM_LIMIT
        jl short stem_length_loop
stem_length_done:
        test edi, edi
        jne short stem_records_start
        mov eax, [esp+NS_OUTPUT]
        push eax
        call Gfx_CopyNamedPrimitiveDefault
        add esp, NS_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
stem_records_start:
        xor ebx, ebx
        cmp dword ptr [g_nativeNamedControl+NS_CAPACITY], ebx
        jle short stem_done
stem_record_loop:
        mov eax, dword ptr [g_nativeNamedControl+NS_RECORDS]
        xor edx, edx
        test edi, edi
        mov ecx, [eax+ebx*NS_WORD]
        jle short stem_compare_done
        mov ebp, [ecx]
stem_compare_loop:
        mov al, [esi+edx]
        cmp [ebp+edx], al
        jne short stem_compare_done
        inc edx
        cmp edx, edi
        jl short stem_compare_loop
stem_compare_done:
        cmp edx, edi
        jne short stem_next
        mov eax, [ecx]
        cmp byte ptr [eax+edx], 0
        jne short stem_next
        mov eax, [esp+NS_OUTPUT]
        push ebx
        push eax
        call Gfx_CopyNamedPrimitiveDescriptor
        add esp, 2*NS_WORD
stem_next:
        inc ebx
        cmp dword ptr [g_nativeNamedControl+NS_CAPACITY], ebx
        jg short stem_record_loop
stem_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/* @original Gfx_ResourceZero61510 (IGN_WIN.EXE @ 0x00461510, original source unknown) */
int32_t Gfx_ResourceZero61510(void) { return 0; }

/* @original Gfx_ResourceNoop61520 (IGN_WIN.EXE @ 0x00461520, original source unknown) */
void Gfx_ResourceNoop61520(void) { }


/* Observed native frame: two saves and one uninitialized DWORD gate. */
typedef struct GfxNameListFormatFrame {
    uint32_t saved_edi, saved_esi, gate, return_address;
    char *output;
    int32_t id;
} GfxNameListFormatFrame;
enum {
    NF_WORD = sizeof(uint32_t),
    NF_GATE = offsetof(GfxNameListFormatFrame, gate),
    NF_OUTPUT = offsetof(GfxNameListFormatFrame, output),
    NF_ID = offsetof(GfxNameListFormatFrame, id),
    NF_CAPACITY = offsetof(GfxPointerTable, capacity),
    NF_RECORDS = offsetof(GfxPointerTable, records),
    NF_TEXT_LIMIT = 255
};
typedef char Gfx_NameListFormatFrameLayout[(sizeof(GfxNameListFormatFrame)==24 &&
    NF_WORD==4 && NF_GATE==8 && NF_OUTPUT==16 && NF_ID==20 &&
    NF_CAPACITY==8 && NF_RECORDS==12 &&
    offsetof(GfxNamedPrimitiveDefault,name)==0) ? 1 : -1];

/* @original Gfx_FormatPrimitiveNameList (IGN_WIN.EXE @ 0x004607D0, original source unknown)
 * Complete-owner C forms emit140..143 rather than137 bytes. Native scratch gate,
 * live roots,shared input/output cursor and separator overflow are intentional.
 * See windows_resource_manager.md for the documented assembly exception.
 */
__declspec(naked)
void Gfx_FormatPrimitiveNameList(char *output, int32_t id)
{
    __asm {
        mov eax, [esp+NF_ID-3*NF_WORD]
        sub esp, NF_WORD
        cmp dword ptr [g_nativePrimitiveControl+NF_CAPACITY], eax
        push esi
        push edi
        jle short format_empty
        test eax, eax
        jle short format_empty
        mov ecx, dword ptr [g_nativePrimitiveControl+NF_RECORDS]
        cmp dword ptr [esp+NF_GATE], 0
        mov esi, [ecx+eax*NF_WORD]
        jne short format_nonempty
        mov ecx, [esp+NF_OUTPUT]
        pop edi
        pop esi
        mov byte ptr [ecx], 0
        add esp, NF_WORD
        ret
format_nonempty:
        xor edi, edi
        mov ecx, [esp+NF_OUTPUT]
        mov byte ptr [ecx], 0
format_component:
        mov eax, [esi]
        mov edx, dword ptr [g_nativeNamedControl+NF_RECORDS]
        cmp edi, NF_TEXT_LIMIT
        mov eax, [edx+eax*NF_WORD]
        mov eax, [eax]
        jge short format_component_done
format_copy:
        mov dl, [eax+edi]
        test dl, dl
        je short format_component_done
        mov [ecx+edi], dl
        inc edi
        cmp edi, NF_TEXT_LIMIT
        jl short format_copy
format_component_done:
        add esi, NF_WORD
        cmp dword ptr [esi], 0
        je short format_terminate
        mov byte ptr [ecx+edi], '.'
        inc edi
        jmp short format_component
format_terminate:
        mov byte ptr [ecx+edi], 0
        pop edi
        pop esi
        add esp, NF_WORD
        ret
format_empty:
        mov ecx, [esp+NF_OUTPUT]
        pop edi
        pop esi
        mov byte ptr [ecx], 0
        add esp, NF_WORD
        ret
    }
}


typedef struct GfxLegacyNamedFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    uint32_t index, found, return_address;
    const GfxNamedPrimitiveDescriptor *descriptor;
    int32_t id;
} GfxLegacyNamedFrame;
enum {
    LN_WORD = sizeof(uint32_t),
    LN_LOCAL_BYTES = 2*sizeof(uint32_t),
    LN_INDEX = offsetof(GfxLegacyNamedFrame,index),
    LN_FOUND = offsetof(GfxLegacyNamedFrame,found),
    LN_DESCRIPTOR = offsetof(GfxLegacyNamedFrame,descriptor),
    LN_ID = offsetof(GfxLegacyNamedFrame,id),
    LN_CURSOR = offsetof(GfxPointerTable,opaque_prefix),
    LN_CAPACITY = offsetof(GfxPointerTable,capacity),
    LN_RECORDS = offsetof(GfxPointerTable,records),
    LN_PARAMETERS = offsetof(GfxNamedPrimitiveDescriptor,prefix) +
        offsetof(GfxNamedPrimitiveDefault,parameters),
    LN_DESCRIPTOR_BYTES = sizeof(GfxNamedPrimitiveDescriptor),
    LN_DESCRIPTOR_WORDS = sizeof(GfxNamedPrimitiveDescriptor)/sizeof(uint32_t),
    LN_NAME_LIMIT = 128
};
typedef char Gfx_LegacyNamedFrameLayout[(sizeof(GfxLegacyNamedFrame)==36 &&
    LN_WORD==4 && LN_LOCAL_BYTES==8 && LN_INDEX==16 && LN_FOUND==20 &&
    LN_DESCRIPTOR==28 && LN_ID==32 && LN_CURSOR==0 && LN_CAPACITY==8 &&
    LN_RECORDS==12 && LN_PARAMETERS==33 && LN_DESCRIPTOR_BYTES==77 &&
    LN_DESCRIPTOR_WORDS==19 && offsetof(GfxNamedPrimitiveDefault,name)==0) ? 1 : -1];

/* @original Gfx_LegacyNamedPrimitiveOpNative (IGN_WIN.EXE @ 0x00460F90, original source unknown)
 * Complete-owner C forms retain different extents/schedules. Preserve original
 * first-live lookup,disjunctive removal validation,root clear and real delegation.
 * See windows_resource_legacy_named.md for the symbolic assembly exception.
 */
__declspec(naked)
int32_t Gfx_LegacyNamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *descriptor, int32_t id)
{
    __asm {
        sub esp, LN_LOCAL_BYTES
        push ebx
        push esi
        mov esi, [esp+LN_DESCRIPTOR-2*LN_WORD]
        push edi
        push ebp
        test esi, esi
        jne short legacy_nonnull
        cmp dword ptr [esp+LN_ID], 0
        jg short legacy_remove
        mov ecx, [esp+LN_ID]
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], ecx
        jle short legacy_zero
legacy_remove:
        mov eax, dword ptr [g_nativeNamedControl+LN_RECORDS]
        mov ecx, [esp+LN_ID]
        mov esi, [eax+ecx*LN_WORD]
        mov eax, [esi]
        push eax
        call Gfx_FreeBytes
        add esp, LN_WORD
        mov eax, [esi+LN_PARAMETERS]
        push eax
        call Gfx_FreeBytes
        mov eax, dword ptr [g_nativeNamedControl+LN_RECORDS]
        mov ecx, [esp+LN_ID+LN_WORD]
        add esp, LN_WORD
        mov esi, [eax+ecx*LN_WORD]
        push esi
        call Gfx_FreeBytes
        mov ecx, [esp+LN_ID+LN_WORD]
        add esp, LN_WORD
        mov dword ptr [g_nativeNamedControl+LN_RECORDS], 0
        cmp dword ptr [g_nativeNamedControl+LN_CURSOR], ecx
        jle short legacy_zero
        mov dword ptr [g_nativeNamedControl+LN_CURSOR], ecx
legacy_zero:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LN_LOCAL_BYTES
        ret
legacy_nonnull:
        cmp dword ptr [esp+LN_ID], 0
        jne legacy_validate
        mov eax, dword ptr [g_nativeNamedControl+LN_CURSOR]
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], eax
        jg short legacy_name_start
        push offset g_nativeNamedControl
        call Gfx_GrowPointerTable
        mov ecx, [esp+LN_ID+LN_WORD]
        add esp, LN_WORD
        push ecx
        push esi
        call Gfx_NamedPrimitiveOpNative
        add esp, 2*LN_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LN_LOCAL_BYTES
        ret
legacy_name_start:
        mov edx, [esi]
        xor edi, edi
        mov [esp+LN_FOUND], edi
        test edx, edx
        je short legacy_choose
legacy_length:
        cmp byte ptr [edx+edi], 0
        je short legacy_length_done
        inc edi
        cmp edi, LN_NAME_LIMIT
        jl short legacy_length
legacy_length_done:
        test edi, edi
        je short legacy_choose
        mov dword ptr [esp+LN_INDEX], 0
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], 0
        jle short legacy_choose
        mov ecx, dword ptr [g_nativeNamedControl+LN_RECORDS]
legacy_lookup:
        mov eax, [ecx]
        test eax, eax
        je short legacy_lookup_next
        mov ebp, [eax]
        test ebp, ebp
        je short legacy_lookup_next
        xor ebx, ebx
        test edi, edi
        jle short legacy_lookup_test
legacy_compare:
        mov al, [edx+ebx]
        cmp [ebx+ebp], al
        jne short legacy_compare_done
        inc ebx
        cmp ebx, edi
        jl short legacy_compare
legacy_compare_done:
        test edi, edi
legacy_lookup_test:
        jne short legacy_found
legacy_lookup_next:
        add ecx, LN_WORD
        inc dword ptr [esp+LN_INDEX]
        mov eax, [esp+LN_INDEX]
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], eax
        jg short legacy_lookup
        jmp short legacy_choose
legacy_found:
        mov dword ptr [esp+LN_FOUND], 1
        mov eax, [esp+LN_INDEX]
        mov [esp+LN_ID], eax
legacy_choose:
        cmp dword ptr [esp+LN_FOUND], 0
        jne short legacy_commit
        mov ecx, dword ptr [g_nativeNamedControl+LN_CURSOR]
        mov [esp+LN_ID], ecx
        lea eax, [ecx+1]
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], eax
        jle short legacy_cursor
        lea ecx, [eax*LN_WORD]
        add ecx, dword ptr [g_nativeNamedControl+LN_RECORDS]
legacy_scan:
        cmp dword ptr [ecx], 0
        je short legacy_cursor
        add ecx, LN_WORD
        inc eax
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], eax
        jg short legacy_scan
legacy_cursor:
        mov dword ptr [g_nativeNamedControl+LN_CURSOR], eax
        jmp short legacy_commit
legacy_validate:
        jl legacy_invalid
        mov ecx, [esp+LN_ID]
        cmp dword ptr [g_nativeNamedControl+LN_CAPACITY], ecx
        jle legacy_invalid
legacy_commit:
        mov eax, dword ptr [g_nativeNamedControl+LN_RECORDS]
        mov ecx, [esp+LN_ID]
        lea ebx, [eax+ecx*LN_WORD]
        mov edi, [ebx]
        test edi, edi
        jne short legacy_replace
        push LN_DESCRIPTOR_BYTES
        call Gfx_AllocBytes
        add esp, LN_WORD
        mov [ebx], eax
        jmp short legacy_copy
legacy_replace:
        mov eax, [edi]
        push eax
        call Gfx_FreeBytes
        add esp, LN_WORD
        mov dword ptr [edi], 0
        mov eax, [edi+LN_PARAMETERS]
        push eax
        call Gfx_FreeBytes
        mov dword ptr [edi+LN_PARAMETERS], 0
        add esp, LN_WORD
legacy_copy:
        mov eax, dword ptr [g_nativeNamedControl+LN_RECORDS]
        mov ecx, [esp+LN_ID]
        mov ebx, [eax+ecx*LN_WORD]
        mov ecx, LN_DESCRIPTOR_WORDS
        mov edi, ebx
        push ebx
        rep movsd
        movsb
        mov eax, [ebx]
        add ebx, LN_PARAMETERS
        push eax
        call Gfx_CopyAllocatedString
        add esp, 2*LN_WORD
        mov eax, [ebx]
        push ebx
        push eax
        call Gfx_CopyPrimitiveParameters
        mov eax, [esp+LN_ID+2*LN_WORD]
        add esp, 2*LN_WORD
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LN_LOCAL_BYTES
        ret
legacy_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, LN_LOCAL_BYTES
        ret
    }
}

typedef struct GfxNamedOperationFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx, return_address;
    const GfxNamedPrimitiveDescriptor *descriptor;
    int32_t id;
} GfxNamedOperationFrame;
enum {
    NPO_WORD = sizeof(uint32_t),
    NPO_DESCRIPTOR = offsetof(GfxNamedOperationFrame,descriptor),
    NPO_ID = offsetof(GfxNamedOperationFrame,id),
    NPO_CURSOR = offsetof(GfxPointerTable,opaque_prefix),
    NPO_CAPACITY = offsetof(GfxPointerTable,capacity),
    NPO_RECORDS = offsetof(GfxPointerTable,records),
    NPO_PARAMETERS = offsetof(GfxNamedPrimitiveDescriptor,prefix) +
        offsetof(GfxNamedPrimitiveDefault,parameters),
    NPO_BYTES = sizeof(GfxNamedPrimitiveDescriptor),
    NPO_WORDS = sizeof(GfxNamedPrimitiveDescriptor)/sizeof(uint32_t)
};
typedef char Gfx_NamedOperationFrameLayout[(sizeof(GfxNamedOperationFrame)==28 &&
    NPO_WORD==4 && NPO_DESCRIPTOR==20 && NPO_ID==24 && NPO_CURSOR==0 &&
    NPO_CAPACITY==8 && NPO_RECORDS==12 && NPO_PARAMETERS==33 &&
    NPO_BYTES==77 && NPO_WORDS==19 &&
    offsetof(GfxNamedPrimitiveDefault,name)==0) ? 1 : -1];

/* @original Gfx_NamedPrimitiveOpNative (IGN_WIN.EXE @ 0x00460DE0, original source unknown)
 * Complete-owner C forms remain405..449 bytes versus419. Preserve captured slot,
 * live root reloads,real hash/pair calls,77-byte REP copy and publication order.
 * See windows_named_primitive_operation_match.md for the assembly exception.
 */
__declspec(naked)
int32_t Gfx_NamedPrimitiveOpNative(const GfxNamedPrimitiveDescriptor *descriptor, int32_t id)
{
    __asm {
        push ebx
        push esi
        mov esi, [esp+NPO_DESCRIPTOR-2*NPO_WORD]
        push edi
        mov ebx, [esp+NPO_ID-NPO_WORD]
        push ebp
npo_retry:
        test esi, esi
        je short npo_remove
        test ebx, ebx
        jne npo_validate
        mov eax, dword ptr [g_nativeNamedControl+NPO_CURSOR]
        cmp dword ptr [g_nativeNamedControl+NPO_CAPACITY], eax
        jg npo_select
        push offset g_nativeNamedControl
        call Gfx_GrowPointerTable
        add esp, NPO_WORD
        jmp short npo_retry
npo_remove:
        test ebx, ebx
        jle short npo_zero
        cmp dword ptr [g_nativeNamedControl+NPO_CAPACITY], ebx
        jle short npo_zero
        mov eax, dword ptr [g_nativeNamedControl+NPO_RECORDS]
        mov esi, [eax+ebx*NPO_WORD]
        test esi, esi
        je short npo_remove_record
        mov eax, [esi]
        push eax
        call Gfx_HashResourceName
        add esp, NPO_WORD
        push offset g_nativeNamedPairStorage
        push ebx
        push eax
        call Gfx_RemoveNamePair
        add esp, 3*NPO_WORD
        mov eax, [esi]
        push eax
        call Gfx_FreeBytes
        add esp, NPO_WORD
        mov eax, [esi+NPO_PARAMETERS]
        push eax
        call Gfx_FreeBytes
        add esp, NPO_WORD
npo_remove_record:
        mov eax, dword ptr [g_nativeNamedControl+NPO_RECORDS]
        mov ecx, [eax+ebx*NPO_WORD]
        push ecx
        call Gfx_FreeBytes
        add esp, NPO_WORD
        mov ecx, dword ptr [g_nativeNamedControl+NPO_RECORDS]
        mov dword ptr [ecx+ebx*NPO_WORD], 0
        cmp dword ptr [g_nativeNamedControl+NPO_CURSOR], ebx
        jle short npo_zero
        mov dword ptr [g_nativeNamedControl+NPO_CURSOR], ebx
npo_zero:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
npo_select:
        mov ebx, dword ptr [g_nativeNamedControl+NPO_CURSOR]
        lea eax, [ebx+1]
        cmp dword ptr [g_nativeNamedControl+NPO_CAPACITY], eax
        jle short npo_publish_cursor
        lea ecx, [eax*NPO_WORD]
        add ecx, dword ptr [g_nativeNamedControl+NPO_RECORDS]
npo_scan:
        cmp dword ptr [ecx], 0
        je short npo_publish_cursor
        add ecx, NPO_WORD
        inc eax
        cmp dword ptr [g_nativeNamedControl+NPO_CAPACITY], eax
        jg short npo_scan
npo_publish_cursor:
        mov dword ptr [g_nativeNamedControl+NPO_CURSOR], eax
        jmp short npo_commit
npo_validate:
        jl npo_invalid
        cmp dword ptr [g_nativeNamedControl+NPO_CAPACITY], ebx
        jle npo_invalid
npo_commit:
        mov eax, dword ptr [g_nativeNamedControl+NPO_RECORDS]
        lea ebp, [eax+ebx*NPO_WORD]
        mov edi, [ebp]
        test edi, edi
        jne short npo_replace
        push NPO_BYTES
        call Gfx_AllocBytes
        add esp, NPO_WORD
        mov [ebp], eax
        jmp short npo_copy
npo_replace:
        mov eax, [edi]
        push eax
        call Gfx_HashResourceName
        add esp, NPO_WORD
        push offset g_nativeNamedPairStorage
        push ebx
        push eax
        call Gfx_RemoveNamePair
        add esp, 3*NPO_WORD
        mov eax, [edi]
        push eax
        call Gfx_FreeBytes
        add esp, NPO_WORD
        mov eax, [edi+NPO_PARAMETERS]
        push eax
        call Gfx_FreeBytes
        add esp, NPO_WORD
npo_copy:
        mov eax, dword ptr [g_nativeNamedControl+NPO_RECORDS]
        mov ecx, NPO_WORDS
        mov ebp, [eax+ebx*NPO_WORD]
        mov edi, ebp
        push ebp
        rep movsd
        movsb
        mov ecx, [ebp]
        push ecx
        call Gfx_CopyAllocatedString
        add esp, 2*NPO_WORD
        mov eax, [ebp]
        push eax
        call Gfx_HashResourceName
        add esp, NPO_WORD
        add ebp, NPO_PARAMETERS
        push offset g_nativeNamedPairStorage
        push ebx
        push eax
        call Gfx_InsertNamePair
        add esp, 3*NPO_WORD
        mov eax, [ebp]
        push ebp
        push eax
        call Gfx_CopyPrimitiveParameters
        add esp, 2*NPO_WORD
        mov eax, ebx
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
npo_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

typedef struct GfxNameListLocals {
    uint32_t count;
    GfxNamedPrimitiveDescriptor descriptor;
    unsigned char alignment[3];
    uint32_t ids[100];
} GfxNameListLocals;
typedef struct GfxNameListFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    GfxNameListLocals local;
    uint32_t return_address;
    char *names;
    int32_t id;
} GfxNameListFrame;
enum {
    NL_WORD = sizeof(uint32_t),
    NL_LOCAL_BYTES = sizeof(GfxNameListLocals),
    NL_COUNT = offsetof(GfxNameListFrame,local)+offsetof(GfxNameListLocals,count),
    NL_DESCRIPTOR = offsetof(GfxNameListFrame,local)+offsetof(GfxNameListLocals,descriptor),
    NL_IDS = offsetof(GfxNameListFrame,local)+offsetof(GfxNameListLocals,ids),
    NL_NAMES = offsetof(GfxNameListFrame,names),
    NL_ID = offsetof(GfxNameListFrame,id),
    NL_CURSOR = offsetof(GfxPointerTable,opaque_prefix),
    NL_CAPACITY = offsetof(GfxPointerTable,capacity),
    NL_RECORDS = offsetof(GfxPointerTable,records),
    NL_USES = offsetof(GfxNamedPrimitiveDescriptor,prefix)+offsetof(GfxNamedPrimitiveDefault,opaque4)
};
typedef char Gfx_NameListFrameLayout[(sizeof(GfxNameListFrame)==512 &&
    NL_WORD==4 && NL_LOCAL_BYTES==484 && NL_COUNT==16 && NL_DESCRIPTOR==20 &&
    NL_IDS==100 && NL_NAMES==504 && NL_ID==508 && NL_CURSOR==0 &&
    NL_CAPACITY==8 && NL_RECORDS==12 && NL_USES==4 &&
    sizeof(GfxNamedPrimitiveDescriptor)==77 &&
    offsetof(GfxNamedPrimitiveDefault,name)==0) ? 1 : -1];

/* @original Gfx_PrimitiveNameListOpNative (IGN_WIN.EXE @ 0x00460860, original source unknown)
 * Native stack/control/publication exception after six C forms590..617.
 * UNFINISHED:645 versus646; initial stack-zero store omits a zero displacement.
 * Keep unchecked stack-list growth, prefix-match bug, restored separator before
 * the real named call, live roots and actual free/default/copy dependencies.
 * See windows_primitive_name_list.md; no synthetic opcode bytes or padding.
 */
__declspec(naked)
int32_t Gfx_PrimitiveNameListOpNative(char *names, int32_t id)
{
    __asm {
        sub esp, NL_LOCAL_BYTES
        mov dword ptr [esp], 0
        push ebx
        push esi
        mov esi, [esp+NL_NAMES-2*NL_WORD]
        push edi
        push ebp
nl_retry:
        test esi, esi
        je short nl_remove
        cmp dword ptr [esp+NL_ID], 0
        jne nl_validate
        mov eax, dword ptr [g_nativePrimitiveControl+NL_CURSOR]
        cmp dword ptr [g_nativePrimitiveControl+NL_CAPACITY], eax
        jg short nl_select
        push offset g_nativePrimitiveControl
        call Gfx_GrowPointerTable
        mov dword ptr [esp+NL_ID+NL_WORD], 0
        add esp, NL_WORD
        jmp short nl_retry
nl_remove:
        cmp dword ptr [esp+NL_ID], 0
        jl short nl_zero
        mov ecx, [esp+NL_ID]
        cmp dword ptr [g_nativePrimitiveControl+NL_CAPACITY], ecx
        jle short nl_zero
        mov eax, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov edx, [eax+ecx*NL_WORD]
        push edx
        call Gfx_FreeBytes
        mov edx, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov ecx, [esp+NL_ID+NL_WORD]
        add esp, NL_WORD
        mov dword ptr [edx+ecx*NL_WORD], 0
        cmp dword ptr [g_nativePrimitiveControl+NL_CURSOR], ecx
        jle short nl_zero
        mov dword ptr [g_nativePrimitiveControl+NL_CURSOR], ecx
nl_zero:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, NL_LOCAL_BYTES
        ret
nl_select:
        mov ecx, dword ptr [g_nativePrimitiveControl+NL_CURSOR]
        mov [esp+NL_ID], ecx
        inc ecx
        cmp dword ptr [g_nativePrimitiveControl+NL_CAPACITY], ecx
        jle short nl_cursor
        lea eax, [ecx*NL_WORD]
        add eax, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
nl_scan_slots:
        cmp dword ptr [eax], 0
        je short nl_cursor
        add eax, NL_WORD
        inc ecx
        cmp dword ptr [g_nativePrimitiveControl+NL_CAPACITY], ecx
        jg short nl_scan_slots
nl_cursor:
        mov dword ptr [g_nativePrimitiveControl+NL_CURSOR], ecx
        jmp short nl_selected
nl_validate:
        jl nl_invalid
        mov ecx, [esp+NL_ID]
        cmp dword ptr [g_nativePrimitiveControl+NL_CAPACITY], ecx
        jle nl_invalid
nl_selected:
        test esi, esi
        jne nl_component
        mov eax, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov ecx, [esp+NL_ID]
        mov edx, [eax+ecx*NL_WORD]
        push edx
        call Gfx_FreeBytes
        mov edx, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov ecx, [esp+NL_ID+NL_WORD]
        add esp, NL_WORD
        mov dword ptr [edx+ecx*NL_WORD], 0
        jmp nl_return
nl_found:
        mov eax, [esp+NL_COUNT]
        mov edx, dword ptr [g_nativeNamedControl+NL_RECORDS]
        inc dword ptr [esp+NL_COUNT]
        mov ebx, [edx+ecx*NL_WORD]
        mov [esp+eax*NL_WORD+NL_IDS], ecx
        inc dword ptr [ebx+NL_USES]
nl_after_search:
        cmp dword ptr [g_nativeNamedControl+NL_CAPACITY], ecx
nl_maybe_create:
        jne short nl_next
        lea eax, [esp+NL_DESCRIPTOR]
        push 0
        push eax
        call Gfx_CopyNamedPrimitiveDescriptor
        inc dword ptr [esp+NL_DESCRIPTOR+NL_USES+2*NL_WORD]
        add esp, 2*NL_WORD
        lea eax, [esi+edi]
        push 0
        lea edx, [esp+NL_DESCRIPTOR+NL_WORD]
        mov cl, [eax]
        push edx
        mov byte ptr [eax], 0
        mov [esp+NL_DESCRIPTOR+2*NL_WORD], esi
        mov [eax], cl
        call Gfx_NamedPrimitiveOpNative
        lea ecx, [esp+NL_DESCRIPTOR+2*NL_WORD]
        add esp, 2*NL_WORD
        mov ebx, eax
        push ecx
        call Gfx_FreeNamedPrimitiveDescriptor
        mov eax, [esp+NL_COUNT+NL_WORD]
        add esp, NL_WORD
        mov [esp+eax*NL_WORD+NL_IDS], ebx
        inc dword ptr [esp+NL_COUNT]
nl_next:
        add esi, edi
        cmp byte ptr [esi], 0
        je short nl_allocate
        inc esi
nl_component:
        xor edi, edi
        cmp byte ptr [esi], 0
        je short nl_search
nl_length:
        cmp byte ptr [esi+edi], '.'
        je short nl_search
        inc edi
        cmp byte ptr [esi+edi], 0
        jne short nl_length
nl_search:
        xor ecx, ecx
        cmp dword ptr [g_nativeNamedControl+NL_CAPACITY], ecx
        jle short nl_maybe_create
        mov ebx, dword ptr [g_nativeNamedControl+NL_RECORDS]
nl_search_record:
        mov eax, [ebx]
        test eax, eax
        je short nl_search_next
        mov ebp, [eax]
        test ebp, ebp
        je short nl_search_next
        xor edx, edx
        test edi, edi
        jle short nl_name_end
nl_compare:
        mov al, [ebp+edx]
        cmp [esi+edx], al
        jne short nl_name_end
        inc edx
        cmp edi, edx
        jg short nl_compare
nl_name_end:
        cmp byte ptr [ebp+edx], 0
        je nl_found
nl_search_next:
        add ebx, NL_WORD
        inc ecx
        cmp dword ptr [g_nativeNamedControl+NL_CAPACITY], ecx
        jg short nl_search_record
        jmp nl_after_search
nl_allocate:
        mov eax, [esp+NL_COUNT]
        lea ecx, [eax*NL_WORD+NL_WORD]
        push ecx
        call Gfx_AllocBytes
        add esp, NL_WORD
        mov ebx, eax
        xor eax, eax
        cmp [esp+NL_COUNT], eax
        jle short nl_terminate
        mov eax, [esp+NL_COUNT]
        lea esi, [esp+NL_IDS]
        mov edi, ebx
        mov ecx, eax
        rep movsd
nl_terminate:
        mov ecx, [esp+NL_ID]
        mov dword ptr [ebx+eax*NL_WORD], 0
        mov eax, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov edx, [eax+ecx*NL_WORD]
        push edx
        call Gfx_FreeBytes
        mov edx, dword ptr [g_nativePrimitiveControl+NL_RECORDS]
        mov ecx, [esp+NL_ID+NL_WORD]
        add esp, NL_WORD
        mov [edx+ecx*NL_WORD], ebx
nl_return:
        mov eax, [esp+NL_ID]
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, NL_LOCAL_BYTES
        ret
nl_invalid:
        xor eax, eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, NL_LOCAL_BYTES
        ret
    }
}

/* @original sub_00463720 (IGN_WIN.EXE @ 0x00463720, original source unknown)
 * @fidelity EXACT
 * The FPO record lists two argument words. The entry returns immediately.
 */
void __cdecl sub_00463720(uint32_t arg0, uint32_t arg1)
{
}

/* The mesh loader passes separate five-word list and count records. */
typedef struct GfxMeshSecondaryLists {
    uint32_t other[2];
    uint32_t *secondary_ids;
    uint32_t *source_ids;
} GfxMeshSecondaryLists;

typedef struct GfxMeshSecondaryCounts {
    int32_t other[2];
    int32_t secondary_count;
} GfxMeshSecondaryCounts;

typedef char Gfx_MeshSecondaryOffsets[(
    offsetof(GfxMeshSecondaryLists, secondary_ids) == 8 &&
    offsetof(GfxMeshSecondaryLists, source_ids) == 12 &&
    offsetof(GfxMeshSecondaryCounts, secondary_count) == 8 &&
    sizeof(double) == 8) ? 1 : -1];

/* @original Gfx_TransformMeshSecondaryResources (IGN_WIN.EXE @ 0x00461D60, original source unknown)
 * @fidelity EXACT
 */
__declspec(naked)
void Gfx_TransformMeshSecondaryResources(GfxMeshSecondaryLists *lists,
    GfxMeshSecondaryCounts *counts, const double *position,
    const GfxSecondaryDescriptorTriple *offset)
{
    /* The original uses one 44-byte descriptor and one saved count pointer.
     * Stack offsets below account for each outgoing cdecl argument.
     * See windows_mesh_secondary_resources.md for the C compiler trial.
     */
    __asm {
        mov eax, [esp + 4]
        sub esp, 48
        cmp dword ptr [esp + 60], 0
        push ebx
        push esi
        push edi
        mov esi, [eax + 8]
        push ebp
        mov ebx, [eax + 12]
        je mesh_done
        test esi, esi
        jne mesh_existing
        test ebx, ebx
        je mesh_terminate
        cmp dword ptr [ebx], 0
        je mesh_terminate
        mov eax, [esp + 72]
        mov ebp, [esp + 80]
        add eax, 8
        mov [esp + 16], eax
    mesh_create:
        lea eax, [esp + 20]
        push 0
        push eax
        add ebx, 4
        call Gfx_CopySecondaryResourceDescriptor
        lea ecx, [esp + 52]
        lea edi, [esp + 28]
        add esp, 8
        mov eax, [ebx - 4]
        mov edx, [ebp + 4]
        mov esi, [ebp + 8]
        mov [esp + 56], eax
        push 0
        mov eax, [ebp]
        mov [ecx], eax
        mov [ecx + 4], edx
        mov [ecx + 8], esi
        mov esi, [esp + 80]
        mov ecx, 6
        rep movsd
        lea eax, [esp + 24]
        push eax
        call Gfx_SecondaryResourceOpNative
        add esp, 8
        push eax
        mov eax, [esp + 20]
        push eax
        mov eax, [esp + 76]
        add eax, 8
        push eax
        call Gfx_AppendResourceId
        add esp, 12
        cmp dword ptr [ebx], 0
        jne mesh_create
    mesh_terminate:
        mov eax, [esp + 72]
        push 0
        add eax, 8
        push eax
        mov eax, [esp + 76]
        add eax, 8
        push eax
        call Gfx_AppendResourceId
        add esp, 12
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 48
        ret
    mesh_existing:
        cmp dword ptr [esi], 0
        je mesh_done
        mov ebp, [esp + 80]
    mesh_update:
        mov eax, [esi]
        lea ecx, [esp + 20]
        push eax
        add esi, 4
        push ecx
        call Gfx_CopySecondaryResourceDescriptor
        add esp, 8
        mov ecx, [ebp]
        mov edx, [ebp + 4]
        mov eax, [ebp + 8]
        add [esp + 44], ecx
        add [esp + 48], edx
        mov ecx, [esp + 76]
        lea edx, [esp + 20]
        add [esp + 52], eax
        fld qword ptr [ecx]
        fadd qword ptr [esp + 20]
        fstp qword ptr [esp + 20]
        fld qword ptr [ecx + 8]
        fadd qword ptr [esp + 28]
        fstp qword ptr [esp + 28]
        fld qword ptr [ecx + 16]
        fadd qword ptr [esp + 36]
        fstp qword ptr [esp + 36]
        mov eax, [esi - 4]
        push eax
        push edx
        call Gfx_SecondaryResourceOpNative
        add esp, 8
        cmp dword ptr [esi], 0
        jne mesh_update
    mesh_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, 48
        ret
    }
}


/* The fourteen binary32 slots are reused between the three matrix rows. */
typedef struct GfxCombinedRotationFrame {
    float scratch, cos_bx, sin_bx, cos_by, row_product, sin_az;
    float cos_bz, sin_bz, sin_by, a11, b20, b10, b21, b11;
    void *return_address;
    GfxResourceMatrix3f *output;
    uint32_t ax, ay, az, bx, by, bz;
} GfxCombinedRotationFrame;
enum {
    CR_SCRATCH = offsetof(GfxCombinedRotationFrame, scratch),
    CR_COS_BX = offsetof(GfxCombinedRotationFrame, cos_bx),
    CR_SIN_BX = offsetof(GfxCombinedRotationFrame, sin_bx),
    CR_COS_BY = offsetof(GfxCombinedRotationFrame, cos_by),
    CR_ROW_PRODUCT = offsetof(GfxCombinedRotationFrame, row_product),
    CR_SIN_AZ = offsetof(GfxCombinedRotationFrame, sin_az),
    CR_COS_BZ = offsetof(GfxCombinedRotationFrame, cos_bz),
    CR_SIN_BZ = offsetof(GfxCombinedRotationFrame, sin_bz),
    CR_SIN_BY = offsetof(GfxCombinedRotationFrame, sin_by),
    CR_A11 = offsetof(GfxCombinedRotationFrame, a11),
    CR_B20 = offsetof(GfxCombinedRotationFrame, b20),
    CR_B10 = offsetof(GfxCombinedRotationFrame, b10),
    CR_B21 = offsetof(GfxCombinedRotationFrame, b21),
    CR_B11 = offsetof(GfxCombinedRotationFrame, b11),
    CR_LOCALS = offsetof(GfxCombinedRotationFrame, return_address),
    CR_OUTPUT = offsetof(GfxCombinedRotationFrame, output),
    CR_AX = offsetof(GfxCombinedRotationFrame, ax),
    CR_AY = offsetof(GfxCombinedRotationFrame, ay),
    CR_AZ = offsetof(GfxCombinedRotationFrame, az),
    CR_BX = offsetof(GfxCombinedRotationFrame, bx),
    CR_BY = offsetof(GfxCombinedRotationFrame, by),
    CR_BZ = offsetof(GfxCombinedRotationFrame, bz),
    CR_ENTRY_AX = CR_AX - CR_LOCALS
};
typedef char GfxCombinedRotationLayoutCheck[(CR_LOCALS == 56 && CR_ENTRY_AX == 8 &&
    CR_OUTPUT == 60 && CR_BZ == 84 && sizeof(GfxCombinedRotationFrame) == 88) ? 1 : -1];

#define CR_PHASE_INDICES() \
    __asm lea eax, [ecx + 40000000h] \
    __asm and ecx, 0fff3ffffh \
    __asm shr ecx, 18 \
    __asm and eax, 0fff3ffffh \
    __asm shr eax, 18

#define CR_LOAD_COS() \
    __asm fild dword ptr [g_nativeSineTable + eax] \
    __asm fmul qword ptr [g_resourceRotationScale]

#define CR_LOAD_SIN(next_phase) \
    __asm fild dword ptr [g_nativeSineTable + ecx] \
    __asm mov ecx, [esp + next_phase] \
    __asm fmul qword ptr [g_resourceRotationScale]

/* @original Gfx_BuildCombinedResourceRotation (IGN_WIN.EXE @ 0x0045EB40, original source unknown)
 * x87 stack lifetimes, rounded spills and ordered matrix stores are documented
 * in windows_resource_combined_rotation.md. */
__declspec(naked)
void Gfx_BuildCombinedResourceRotation(GfxResourceMatrix3f *output,
    uint32_t ax, uint32_t ay, uint32_t az, uint32_t bx, uint32_t by, uint32_t bz)
{
    __asm mov ecx, [esp + CR_ENTRY_AX]
    __asm sub esp, CR_LOCALS
    CR_PHASE_INDICES()
    CR_LOAD_COS()
    CR_LOAD_SIN(CR_AY)
    CR_PHASE_INDICES()
    CR_LOAD_COS()
    CR_LOAD_SIN(CR_AZ)
    CR_PHASE_INDICES()
    CR_LOAD_COS()
    CR_LOAD_SIN(CR_BX)
    /* Keep the first five samples live across the second set of angles. */
    CR_PHASE_INDICES()
    __asm fstp dword ptr [esp + CR_SIN_AZ]
    CR_LOAD_COS()
    __asm fstp dword ptr [esp + CR_COS_BX]
    CR_LOAD_SIN(CR_BY)
    CR_PHASE_INDICES()
    __asm fstp dword ptr [esp + CR_SIN_BX]
    CR_LOAD_COS()
    __asm fstp dword ptr [esp + CR_COS_BY]
    CR_LOAD_SIN(CR_BZ)
    CR_PHASE_INDICES()
    __asm fstp dword ptr [esp + CR_SIN_BY]
    CR_LOAD_COS()
    __asm fstp dword ptr [esp + CR_COS_BZ]
    __asm {
        fild dword ptr [g_nativeSineTable + ecx]
        fmul qword ptr [g_resourceRotationScale]
        /* First row. Store rounded sin(bz) but use ST(0) for the first product. */
        fst dword ptr [esp + CR_SIN_BZ]
        fmul dword ptr [esp + CR_SIN_BY]
        fmul dword ptr [esp + CR_COS_BX]
        fld dword ptr [esp + CR_COS_BZ]
        fmul dword ptr [esp + CR_SIN_BX]
        faddp st(1), st
        fstp dword ptr [esp + CR_B10]
        fld dword ptr [esp + CR_COS_BZ]
        fmul dword ptr [esp + CR_SIN_BY]
        fstp dword ptr [esp + CR_SCRATCH]
        fld dword ptr [esp + CR_SIN_BX]
        fmul dword ptr [esp + CR_SIN_BZ]
        fld dword ptr [esp + CR_COS_BX]
        fmul dword ptr [esp + CR_SCRATCH]
        fsubp st(1), st
        fstp dword ptr [esp + CR_B20]
        fld dword ptr [esp + CR_COS_BY]
        fmul dword ptr [esp + CR_COS_BX]
        fmul st, st(5)
        fld dword ptr [esp + CR_B10]
        fmul st, st(5)
        mov eax, dword ptr [esp + CR_OUTPUT]
        fsubp st(1), st
        fmul st, st(3)
        fld dword ptr [esp + CR_B20]
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [eax]
        fld dword ptr [esp + CR_SIN_BX]
        fmul dword ptr [esp + CR_SCRATCH]
        fld dword ptr [esp + CR_COS_BX]
        fmul dword ptr [esp + CR_SIN_BZ]
        faddp st(1), st
        fstp dword ptr [esp + CR_B21]
        fld dword ptr [esp + CR_SIN_BY]
        fmul dword ptr [esp + CR_SIN_BX]
        fmul dword ptr [esp + CR_SIN_BZ]
        fld dword ptr [esp + CR_COS_BZ]
        fmul dword ptr [esp + CR_COS_BX]
        fsubrp st(1), st
        fstp dword ptr [esp + CR_B11]
        fld dword ptr [esp + CR_COS_BY]
        fmul dword ptr [esp + CR_SIN_BX]
        fmul st, st(5)
        fld dword ptr [esp + CR_B11]
        fmul st, st(5)
        faddp st(1), st
        fmul st, st(3)
        fld dword ptr [esp + CR_B21]
        fmul st, st(3)
        fsubrp st(1), st
        fstp dword ptr [eax + 4]
        fld st(2)
        fmul st, st(4)
        fmul dword ptr [esp + CR_SIN_BZ]
        fld dword ptr [esp + CR_COS_BZ]
        fmul st, st(3)
        faddp st(1), st
        fmul dword ptr [esp + CR_COS_BY]
        fld dword ptr [esp + CR_SIN_BY]
        fmul st, st(4)
        fmul st, st(6)
        faddp st(1), st
        fstp dword ptr [eax + 8]

        /* Second row. The scratch slot successively holds sin(az)*sin(ay) and A12. */
        fld dword ptr [esp + CR_SIN_AZ]
        fmul st, st(2)
        fstp dword ptr [esp + CR_SCRATCH]
        fld st(0)
        fmul st, st(5)
        fld dword ptr [esp + CR_SCRATCH]
        fmul st, st(5)
        fsubp st(1), st
        fstp dword ptr [esp + CR_A11]
        fld st(0)
        fmul st, st(4)
        fld dword ptr [esp + CR_SCRATCH]
        fmul st, st(6)
        faddp st(1), st
        fst dword ptr [esp + CR_SCRATCH]
        fmul dword ptr [esp + CR_COS_BY]
        fstp dword ptr [esp + CR_ROW_PRODUCT]
        fld dword ptr [esp + CR_SIN_AZ]
        fmul st, st(3)
        fmul dword ptr [esp + CR_B20]
        fld dword ptr [esp + CR_COS_BX]
        fmul dword ptr [esp + CR_ROW_PRODUCT]
        fsubrp st(1), st
        fld dword ptr [esp + CR_A11]
        fmul dword ptr [esp + CR_B10]
        faddp st(1), st
        fstp dword ptr [eax + 12]
        fld dword ptr [esp + CR_SIN_AZ]
        fmul st, st(3)
        fmul dword ptr [esp + CR_B21]
        fld dword ptr [esp + CR_A11]
        fmul dword ptr [esp + CR_B11]
        fsubrp st(1), st
        fld dword ptr [esp + CR_SIN_BX]
        fmul dword ptr [esp + CR_ROW_PRODUCT]
        fsubp st(1), st
        fstp dword ptr [eax + 16]
        fld dword ptr [esp + CR_COS_BZ]
        fmul dword ptr [esp + CR_SIN_AZ]
        fmul st, st(3)
        fld dword ptr [esp + CR_A11]
        fmul dword ptr [esp + CR_SIN_BZ]
        faddp st(1), st
        fmul dword ptr [esp + CR_COS_BY]
        fld dword ptr [esp + CR_SIN_BY]
        fmul dword ptr [esp + CR_SCRATCH]
        fsubrp st(1), st
        fstp dword ptr [eax + 20]

        /* Third row. Retain the unrounded A22 until the final column. */
        fld st(0)
        fmul st, st(2)
        fstp dword ptr [esp + CR_SCRATCH]
        fld dword ptr [esp + CR_SIN_AZ]
        fmul st, st(5)
        fld dword ptr [esp + CR_SCRATCH]
        fmul st, st(5)
        faddp st(1), st
        fstp dword ptr [esp + CR_ROW_PRODUCT]
        fxch st(3)
        fmul dword ptr [esp + CR_SIN_AZ]
        fld dword ptr [esp + CR_SCRATCH]
        fmul st, st(5)
        fsubp st(1), st
        fld dword ptr [esp + CR_COS_BY]
        fmul st, st(1)
        fstp dword ptr [esp + CR_SCRATCH]
        fld st(3)
        fmul st, st(3)
        fmul dword ptr [esp + CR_B20]
        fld dword ptr [esp + CR_COS_BX]
        fmul dword ptr [esp + CR_SCRATCH]
        faddp st(1), st
        fld dword ptr [esp + CR_ROW_PRODUCT]
        fmul dword ptr [esp + CR_B10]
        faddp st(1), st
        fstp dword ptr [eax + 24]
        fld st(3)
        fmul st, st(3)
        fmul dword ptr [esp + CR_B21]
        fld dword ptr [esp + CR_SIN_BX]
        fmul dword ptr [esp + CR_SCRATCH]
        fsubp st(1), st
        fld dword ptr [esp + CR_ROW_PRODUCT]
        fmul dword ptr [esp + CR_B11]
        faddp st(1), st
        fstp dword ptr [eax + 28]
        fxch st(3)
        fmul dword ptr [esp + CR_COS_BZ]
        fmul st, st(2)
        fld dword ptr [esp + CR_ROW_PRODUCT]
        fmul dword ptr [esp + CR_SIN_BZ]
        fsubp st(1), st
        fmul dword ptr [esp + CR_COS_BY]
        fld dword ptr [esp + CR_SIN_BY]
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [eax + 32]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        add esp, CR_LOCALS
        ret
    }
}
#undef CR_LOAD_SIN
#undef CR_LOAD_COS
#undef CR_PHASE_INDICES


typedef struct GfxProjectedPoint { int32_t x, y, z; } GfxProjectedPoint;
typedef struct GfxTriangleQueueFrame {
    uint32_t ebp, edi, esi, ebx;
    uint32_t scratch, first, second, face_offset, point_b, id_offset;
    int32_t remaining;
    GfxSpriteDescriptor sprite;
    GfxNamedPrimitiveDescriptor material;
    uint8_t padding[3];
    void *return_address;
    GfxPrimitiveKind1Parameters *mesh;
    uint32_t unused_args[2];
    GfxProjectedPoint *points;
} GfxTriangleQueueFrame;
enum {
    TQ_SCRATCH = offsetof(GfxTriangleQueueFrame, scratch),
    TQ_FIRST = offsetof(GfxTriangleQueueFrame, first),
    TQ_SECOND = offsetof(GfxTriangleQueueFrame, second),
    TQ_FACE_OFFSET = offsetof(GfxTriangleQueueFrame, face_offset),
    TQ_POINT_B = offsetof(GfxTriangleQueueFrame, point_b),
    TQ_ID_OFFSET = offsetof(GfxTriangleQueueFrame, id_offset),
    TQ_REMAINING = offsetof(GfxTriangleQueueFrame, remaining),
    TQ_SPRITE = offsetof(GfxTriangleQueueFrame, sprite),
    TQ_MATERIAL = offsetof(GfxTriangleQueueFrame, material),
    TQ_RETURN_ADDRESS = offsetof(GfxTriangleQueueFrame, return_address),
    TQ_MESH = offsetof(GfxTriangleQueueFrame, mesh),
    TQ_POINTS = offsetof(GfxTriangleQueueFrame, points),
    TQ_FACE_COUNT = offsetof(GfxPrimitiveKind1Parameters, count12),
    TQ_FACES = offsetof(GfxPrimitiveKind1Parameters, storage16),
    TQ_UVS = offsetof(GfxPrimitiveKind1Parameters, storage20),
    TQ_MATERIAL_IDS = offsetof(GfxPrimitiveKind1Parameters, storage28),
    TQ_LOCAL_SIZE = TQ_RETURN_ADDRESS - 16,
    TQ_PARAMS = TQ_MATERIAL + offsetof(GfxNamedPrimitiveDefault, parameters),
    TQ_WIDTH = TQ_SPRITE + sizeof(uint32_t),
    TQ_HEIGHT = TQ_WIDTH + sizeof(uint32_t),
    TQ_COLOR = TQ_SPRITE + 4 * sizeof(uint32_t),
    TQ_LINKS = 17 * sizeof(GfxResourceDrawLink *)
};
typedef char GfxTriangleQueueLayoutCheck[(sizeof(GfxProjectedPoint) == 12 && TQ_LOCAL_SIZE == 172 && TQ_PARAMS == 141 &&
    TQ_POINTS == 204 && TQ_LINKS == 68 && sizeof(GfxTriangleQueueFrame) == 208) ? 1 : -1];
extern const volatile float g_resourceUvScale;

#define TQ_TEXTURE_COORD(uv_offset, dimension, color_part, dst_offset) \
    __asm mov edx, [esi + TQ_UVS] \
    __asm fld dword ptr [edx + ebx + uv_offset] \
    __asm fimul dword ptr [esp + dimension] \
    __asm fmul dword ptr [g_resourceUvScale] \
    __asm call _ftol \
    __asm add eax, [esp + color_part] \
    __asm mov ecx, [g_resourceDrawVertexCursor] \
    __asm mov [ecx + dst_offset], eax

/* @original Gfx_QueueProjectedResourceTriangles (IGN_WIN.EXE @ 0x0045F030, original source unknown)
 * See windows_resource_triangle_queue.md for the queue aliases, signed culling
 * rules and x87 texture conversion order. */
__declspec(naked)
void Gfx_QueueProjectedResourceTriangles(GfxPrimitiveKind1Parameters *mesh,
    uint32_t unused_projection, uint32_t unused_argument, GfxProjectedPoint *points)
{
    __asm {
        sub esp, TQ_LOCAL_SIZE
        push ebx
        push esi
        mov esi, dword ptr [esp + TQ_MESH - 8]
        push edi
        push ebp
        xor edi, edi
        mov eax, dword ptr [esi + TQ_FACE_COUNT]
        test eax, eax
        jle queue_done
        xor ebx, ebx
        mov dword ptr [esp + TQ_ID_OFFSET], edi
        mov dword ptr [esp + TQ_FACE_OFFSET], edi
        mov dword ptr [esp + TQ_REMAINING], eax
        mov edi, dword ptr [esp + TQ_POINTS]
    queue_face:
        /* Compare the two wrapped cross products after shifting screen X/Y. */
        mov edx, dword ptr [esi + TQ_FACES]
        add edx, dword ptr [esp + TQ_FACE_OFFSET]
        mov eax, dword ptr [edx+4]
        lea ebp, [eax+eax*2]
        mov eax, dword ptr [edx+8]
        lea ecx, [edi+ebp*4]
        lea ebp, [eax+eax*2]
        mov dword ptr [esp + TQ_FIRST], ecx
        mov eax, dword ptr [edi+ebp*4+4]
        sar eax, 3
        lea ecx, [edi+ebp*4]
        mov ebp, dword ptr [esp + TQ_FIRST]
        mov dword ptr [esp + TQ_POINT_B], ecx
        mov ecx, dword ptr [edx+12]
        mov dword ptr [esp + TQ_SCRATCH], eax
        lea edx, [ecx+ecx*2]
        mov ecx, dword ptr [esp + TQ_POINT_B]
        lea eax, [edi+edx*4]
        mov ecx, dword ptr [ecx]
        sar ecx, 3
        mov edx, dword ptr [ebp+4]
        sar edx, 3
        mov ebp, dword ptr [eax+4]
        sar ebp, 3
        sub edx, dword ptr [esp + TQ_SCRATCH]
        sub ebp, dword ptr [esp + TQ_SCRATCH]
        mov dword ptr [esp + TQ_SECOND], ecx
        mov ecx, dword ptr [eax]
        sar ecx, 3
        sub ecx, dword ptr [esp + TQ_SECOND]
        imul edx, ecx
        mov ecx, dword ptr [esp + TQ_FIRST]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + TQ_SCRATCH], ecx
        mov ecx, dword ptr [esp + TQ_SECOND]
        sar dword ptr [esp + TQ_SCRATCH], 3
        sub dword ptr [esp + TQ_SCRATCH], ecx
        imul ebp, dword ptr [esp + TQ_SCRATCH]
        cmp edx, ebp
        jg queue_next_face
        mov ecx, dword ptr [esp + TQ_FIRST]
        cmp dword ptr [ecx+8], 0
        jle queue_next_face
        mov ecx, dword ptr [esp + TQ_POINT_B]
        cmp dword ptr [ecx+8], 0
        jle queue_next_face
        cmp dword ptr [eax+8], 0
        jle queue_next_face
        mov ecx, dword ptr [esi + TQ_MATERIAL_IDS]
        test ecx, ecx
        je queue_next_face
        mov eax, dword ptr [esp + TQ_ID_OFFSET]
        lea edx, [esp + TQ_MATERIAL]
        mov ecx, dword ptr [eax+ecx*1]
        push ecx
        push edx
        call Gfx_CopyNamedPrimitiveDescriptor
        add esp, 8
        cmp dword ptr [esp + TQ_PARAMS], 0
        je queue_free_material
        mov eax, dword ptr [esp + TQ_PARAMS]
        cmp dword ptr [eax+4], 1
        jne queue_free_material
        mov edx, dword ptr [g_resourceDrawCount]
        mov ebp, dword ptr [esi + TQ_FACES]
        shl edx, 2
        mov ecx, dword ptr [esp + TQ_FACE_OFFSET]
        mov eax, dword ptr [ebp+ecx*1+4]
        lea ebp, [eax+eax*2]
        lea ecx, [edi+ebp*4]
        mov ebp, dword ptr [esp + TQ_FACE_OFFSET]
        mov dword ptr [g_resourceDrawPacketWords+edx], ecx
        mov eax, dword ptr [esi + TQ_FACES]
        mov ecx, dword ptr [eax+ebp*1+8]
        lea eax, [ecx+ecx*2]
        mov ecx, dword ptr [esp + TQ_FACE_OFFSET]
        lea ebp, [edi+eax*4]
        mov dword ptr [g_resourceDrawPacketWords+4+edx], ebp
        mov eax, dword ptr [esi + TQ_FACES]
        mov ebp, dword ptr [eax+ecx*1+12]
        lea eax, [ebp+ebp*2+0]
        mov ebp, dword ptr [esp + TQ_FACE_OFFSET]
        lea ecx, [edi+eax*4]
        mov dword ptr [g_resourceDrawPacketWords+8+edx], ecx
        mov eax, dword ptr [esi + TQ_FACES]
        add eax, ebp
        mov dword ptr [esp + TQ_SCRATCH], eax
        mov ecx, dword ptr [eax+8]
        lea ebp, [ecx+ecx*2]
        mov ecx, dword ptr [edi+ebp*4+8]
        mov ebp, dword ptr [eax+4]
        lea eax, [ebp+ebp*2+0]
        mov ebp, dword ptr [esp + TQ_SCRATCH]
        add ecx, dword ptr [edi+eax*4+8]
        mov eax, dword ptr [ebp+12]
        lea ebp, [eax+eax*2]
        add ecx, dword ptr [edi+ebp*4+8]
        sar ecx, 7
        test ecx, 0fffffe00h
        je queue_bucket
        test ecx, ecx
        mov ecx, 0
        jl queue_bucket
        mov ecx, 03ffh
    queue_bucket:
        /* Links begin at bucket word 17 inside this shared scratch storage. */
        mov eax, [g_resourceDrawState]
        mov ebp, dword ptr [g_resourceDrawBuckets+ecx*4]
        shl eax, 3
        inc dword ptr [g_resourceDrawState]
        mov dword ptr [g_resourceDrawBuckets+TQ_LINKS+eax], ebp
        mov ebp, dword ptr [g_resourceDrawCount]
        add dword ptr [g_resourceDrawCount], 4
        mov dword ptr [g_resourceDrawBuckets+TQ_LINKS+4+eax], ebp
        add eax, offset g_resourceDrawBuckets+TQ_LINKS
        mov dword ptr [g_resourceDrawBuckets+ecx*4], eax
        mov ecx, dword ptr [g_resourceDrawVertexCursor]
        mov dword ptr [g_resourceDrawPacketWords+12+edx], ecx
        mov edx, dword ptr [esp + TQ_PARAMS]
        lea ecx, [esp + TQ_SPRITE]
        mov eax, dword ptr [edx+8]
        push eax
        push ecx
        call Gfx_CopySpriteDescriptor
        mov ecx, dword ptr [esp + TQ_COLOR + 8]
        add esp, 8
        mov eax, ecx
        and eax, 0ff00h
        mov dword ptr [esp + TQ_FIRST], eax
        mov eax, ecx
        and eax, 255
        and ecx, 0ffff0000h
        shl eax, 8
        mov dword ptr [esp + TQ_SECOND], eax
        mov eax, [g_resourceDrawVertexCursor]
        mov dword ptr [eax], ecx
        mov eax, [g_resourceDrawVertexCursor]
        mov dword ptr [eax+4], 0
        mov ecx, dword ptr [esi + TQ_UVS]
        fld dword ptr [ecx+ebx*1]
        fimul dword ptr [esp + TQ_WIDTH]
        fmul dword ptr [g_resourceUvScale]
        call _ftol
        add eax, dword ptr [esp + TQ_SECOND]
        mov ecx, dword ptr [g_resourceDrawVertexCursor]
        mov dword ptr [ecx+8], eax
    }
    TQ_TEXTURE_COORD(4, TQ_HEIGHT, TQ_FIRST, 12)
    TQ_TEXTURE_COORD(8, TQ_WIDTH, TQ_SECOND, 16)
    TQ_TEXTURE_COORD(12, TQ_HEIGHT, TQ_FIRST, 20)
    TQ_TEXTURE_COORD(16, TQ_WIDTH, TQ_SECOND, 24)
    TQ_TEXTURE_COORD(20, TQ_HEIGHT, TQ_FIRST, 28)
    __asm {
        add dword ptr [g_resourceDrawVertexCursor], 32
    queue_free_material:
        lea eax, [esp + TQ_MATERIAL]
        push eax
        call Gfx_FreeNamedPrimitiveDescriptor
        add esp, 4
    queue_next_face:
        add dword ptr [esp + TQ_ID_OFFSET], 4
        add dword ptr [esp + TQ_FACE_OFFSET], 16
        add ebx, 24
        dec dword ptr [esp + TQ_REMAINING]
        jne queue_face
    queue_done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, TQ_LOCAL_SIZE
        ret
    }
}
#undef TQ_TEXTURE_COORD


typedef struct GfxInstanceDrawFrame {
    uint32_t saved_esi, negative_x, negative_y, negative_z;
    float translation_z, translation_y, translation_x;
    GfxResourceMatrix3f rotation;
    GfxPrimitiveDescriptorView surface, projection;
    void *return_address;
    GfxSecondaryRecord object;
    GfxSecondaryDescriptor camera;
    uint32_t draw_argument;
} GfxInstanceDrawFrame;
enum {
    ID_NEGATIVE_X = offsetof(GfxInstanceDrawFrame, negative_x),
    ID_NEGATIVE_Y = offsetof(GfxInstanceDrawFrame, negative_y),
    ID_NEGATIVE_Z = offsetof(GfxInstanceDrawFrame, negative_z),
    ID_TRANSLATION_Z = offsetof(GfxInstanceDrawFrame, translation_z),
    ID_TRANSLATION_Y = offsetof(GfxInstanceDrawFrame, translation_y),
    ID_TRANSLATION_X = offsetof(GfxInstanceDrawFrame, translation_x),
    ID_ROTATION = offsetof(GfxInstanceDrawFrame, rotation),
    ID_SURFACE = offsetof(GfxInstanceDrawFrame, surface),
    ID_PROJECTION = offsetof(GfxInstanceDrawFrame, projection),
    ID_RETURN_ADDRESS = offsetof(GfxInstanceDrawFrame, return_address),
    ID_OBJECT = offsetof(GfxInstanceDrawFrame, object),
    ID_CAMERA = offsetof(GfxInstanceDrawFrame, camera),
    ID_DRAW_ARGUMENT = offsetof(GfxInstanceDrawFrame, draw_argument),
    ID_LOCAL_SIZE = ID_RETURN_ADDRESS - sizeof(uint32_t),
    ID_OBJECT_POSITION = ID_OBJECT + offsetof(GfxSecondaryRecord, descriptor),
    ID_CAMERA_POSITION = ID_CAMERA,
    ID_OBJECT_PHASES = ID_OBJECT_POSITION + offsetof(GfxSecondaryDescriptor, opaque24),
    ID_CAMERA_PHASES = ID_CAMERA_POSITION + offsetof(GfxSecondaryDescriptor, opaque24),
    ID_OBJECT_PRIMITIVE = ID_OBJECT_POSITION + offsetof(GfxSecondaryDescriptor, opaque36),
    ID_CAMERA_PRIMITIVE = ID_CAMERA_POSITION + offsetof(GfxSecondaryDescriptor, opaque36),
    ID_SURFACE_KIND = ID_SURFACE + offsetof(GfxPrimitiveDescriptorView, kind),
    ID_MESH = ID_SURFACE + offsetof(GfxPrimitiveDescriptorView, parameters),
    ID_LENS = ID_PROJECTION + offsetof(GfxPrimitiveDescriptorView, parameters)
};
typedef char GfxInstanceDrawLayout[(ID_LOCAL_SIZE == 180 && ID_ROTATION == 28 &&
    ID_OBJECT_POSITION == 240 && ID_CAMERA_POSITION == 284 && ID_DRAW_ARGUMENT == 328) ? 1 : -1];
/* @original Gfx_DrawResourceInstance (IGN_WIN.EXE @ 0x0045E880, original source unknown)
 * Retain the by-value records, x87 translation order and descriptor lifetimes.
 * See windows_draw_resource_instance.md for compiler trials and remaining extent difference. */
__declspec(naked)
void Gfx_DrawResourceInstance(GfxSecondaryRecord object, GfxSecondaryDescriptor camera,
    uint32_t draw_argument)
{
    __asm {
        mov eax, dword ptr [esp + ID_CAMERA_PHASES - ID_RETURN_ADDRESS]
        sub esp, ID_LOCAL_SIZE
        neg eax
        mov dword ptr [esp + ID_NEGATIVE_X - 4], eax
        push esi
        mov eax, dword ptr [esp + ID_CAMERA_PHASES + 4]
        neg eax
        mov dword ptr [esp + ID_NEGATIVE_Y], eax
        mov eax, dword ptr [esp + ID_CAMERA_PHASES + 8]
        neg eax
        mov dword ptr [esp + ID_NEGATIVE_Z], eax
        push eax
        mov ecx, dword ptr [esp + ID_NEGATIVE_Y + 4]
        mov edx, dword ptr [esp + ID_NEGATIVE_X + 4]
        lea eax, [esp + ID_ROTATION + 4]
        push ecx
        push edx
        push eax
        call Gfx_BuildResourceRotation
        /* Rotate the position delta using the inverse camera angles. */
        fld qword ptr [esp + ID_OBJECT_POSITION + 8 + 16]
        fsub qword ptr [esp + ID_CAMERA_POSITION + 8 + 16]
        fld qword ptr [esp + ID_OBJECT_POSITION + 16 + 16]
        fsub qword ptr [esp + ID_CAMERA_POSITION + 16 + 16]
        fld qword ptr [esp + ID_OBJECT_POSITION + 16]
        fsub qword ptr [esp + ID_CAMERA_POSITION + 16]
        fld dword ptr [esp + ID_ROTATION + 12 + 16]
        fmul st, st(3)
        add esp, 16
        fld dword ptr [esp + ID_ROTATION + 24]
        fmul st, st(3)
        faddp st(1), st
        fld dword ptr [esp + ID_ROTATION]
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [esp + ID_TRANSLATION_X]
        fld dword ptr [esp + ID_ROTATION + 16]
        fmul st, st(3)
        fld dword ptr [esp + ID_ROTATION + 28]
        fmul st, st(3)
        faddp st(1), st
        fld dword ptr [esp + ID_ROTATION + 4]
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [esp + ID_TRANSLATION_Y]
        fxch st(2)
        fmul dword ptr [esp + ID_ROTATION + 20]
        fxch st(1)
        fmul dword ptr [esp + ID_ROTATION + 32]
        mov ecx, dword ptr [esp + ID_NEGATIVE_Z]
        mov edx, dword ptr [esp + ID_NEGATIVE_Y]
        push ecx
        push edx
        faddp st(1), st
        fxch st(1)
        fmul dword ptr [esp + ID_ROTATION + 8 + 8]
        mov eax, dword ptr [esp + ID_NEGATIVE_X + 8]
        mov ecx, dword ptr [esp + ID_OBJECT_PHASES + 8 + 8]
        push eax
        faddp st(1), st
        fstp dword ptr [esp + ID_TRANSLATION_Z + 12]
        push ecx
        mov edx, dword ptr [esp + ID_OBJECT_PHASES + 4 + 16]
        mov eax, dword ptr [esp + ID_OBJECT_PHASES + 16]
        lea ecx, [esp + ID_ROTATION + 16]
        push edx
        push eax
        push ecx
        call Gfx_BuildCombinedResourceRotation
        mov ecx, dword ptr [esp + ID_OBJECT_PRIMITIVE + 28]
        lea edx, [esp + ID_SURFACE + 28]
        add esp, 28
        push ecx
        push edx
        call Gfx_CopyPrimitiveDescriptor
        mov ecx, dword ptr [esp + ID_CAMERA_PRIMITIVE + 8]
        lea edx, [esp + ID_PROJECTION + 8]
        add esp, 8
        push ecx
        push edx
        call Gfx_CopyPrimitiveDescriptor
        add esp, 8
        cmp dword ptr [esp + ID_SURFACE_KIND], 1
        jne instance_cleanup
        /* Use the same pre-projection cursor for queue submission. */
        mov esi, dword ptr [g_resourceDrawNodeCursor]
        mov eax, dword ptr [esp + ID_TRANSLATION_Z]
        mov ecx, dword ptr [esp + ID_TRANSLATION_Y]
        push eax
        mov edx, dword ptr [esp + ID_TRANSLATION_X + 4]
        push ecx
        lea eax, [esp + ID_ROTATION + 8]
        push edx
        mov ecx, dword ptr [esp + ID_LENS + 12]
        push esi
        mov edx, dword ptr [esp + ID_MESH + 16]
        push eax
        push ecx
        push edx
        call Gfx_ProjectResourceVertices
        mov ecx, dword ptr [esp + ID_DRAW_ARGUMENT + 28]
        mov edx, dword ptr [esp + ID_LENS + 28]
        mov eax, dword ptr [esp + ID_MESH + 28]
        add esp, 28
        push esi
        push ecx
        push edx
        push eax
        call Gfx_QueueProjectedResourceTriangles
        add esp, 16
    instance_cleanup:
        lea eax, [esp + ID_SURFACE]
        push eax
        call Gfx_FreePrimitiveOwnedFields
        lea eax, [esp + ID_PROJECTION + 4]
        add esp, 4
        push eax
        call Gfx_FreePrimitiveOwnedFields
        add esp, 4
        pop esi
        add esp, ID_LOCAL_SIZE
        ret
    }
}


/* Binary32 unit and zero are adjacent in the original math3d numeric data. */
extern const volatile float g_math3dUnitAndZero[2];
extern const float g_binaryMeshEncodeUv = 65535.0f;
extern const float g_binaryMeshDecodeUv = 1.0f / 65536.0f;

typedef struct GfxBinaryMeshFrame {
    uint32_t saved_ebp, saved_edi, saved_esi, saved_ebx;
    int32_t uv_word, vertex_count_or_second;
    int32_t (*uv)[2];
    int32_t remaining, face_count, third;
    uint32_t material_offset;
    int32_t instance, instances;
    GfxImageResourceListsView lists;
    GfxImageResourceCountsView counts;
    GfxPrimitiveDescriptorView primitive;
    void *return_address;
    GfxImageResourceListsView *result;
    const uint8_t *cursor;
    uint32_t unused_a, unused_b;
    const char *prefix;
} GfxBinaryMeshFrame;
enum {
    BM_UV_WORD = offsetof(GfxBinaryMeshFrame, uv_word),
    BM_VERTEX_COUNT_OR_SECOND = offsetof(GfxBinaryMeshFrame, vertex_count_or_second),
    BM_UV = offsetof(GfxBinaryMeshFrame, uv),
    BM_REMAINING = offsetof(GfxBinaryMeshFrame, remaining),
    BM_FACE_COUNT = offsetof(GfxBinaryMeshFrame, face_count),
    BM_THIRD = offsetof(GfxBinaryMeshFrame, third),
    BM_MATERIAL_OFFSET = offsetof(GfxBinaryMeshFrame, material_offset),
    BM_INSTANCE = offsetof(GfxBinaryMeshFrame, instance),
    BM_INSTANCES = offsetof(GfxBinaryMeshFrame, instances),
    BM_LISTS = offsetof(GfxBinaryMeshFrame, lists),
    BM_COUNTS = offsetof(GfxBinaryMeshFrame, counts),
    BM_PRIMITIVE = offsetof(GfxBinaryMeshFrame, primitive),
    BM_RETURN_ADDRESS = offsetof(GfxBinaryMeshFrame, return_address),
    BM_RESULT = offsetof(GfxBinaryMeshFrame, result),
    BM_CURSOR = offsetof(GfxBinaryMeshFrame, cursor),
    BM_PREFIX = offsetof(GfxBinaryMeshFrame, prefix),
    BM_PARAMS = BM_PRIMITIVE + offsetof(GfxPrimitiveDescriptorView, parameters),
    BM_PRIMITIVE_IDS = BM_LISTS + offsetof(GfxImageResourceListsView, opaque8) + 4,
    BM_PRIMITIVE_COUNT = BM_COUNTS + offsetof(GfxImageResourceCountsView, opaque8) + 4,
    BM_IMAGE_IDS = BM_LISTS + offsetof(GfxImageResourceListsView, image_ids),
    BM_IMAGE_COUNT = BM_COUNTS + offsetof(GfxImageResourceCountsView, image_count),
    BM_NAMED_IDS = BM_LISTS + offsetof(GfxImageResourceListsView, named_ids),
    BM_NAMED_COUNT = BM_COUNTS + offsetof(GfxImageResourceCountsView, named_count),
    BM_LOCAL_SIZE = BM_RETURN_ADDRESS - 16,
    BM_VERTICES = offsetof(GfxPrimitiveKind1Parameters, storage4),
    BM_FACES = offsetof(GfxPrimitiveKind1Parameters, storage16),
    BM_COORDS = offsetof(GfxPrimitiveKind1Parameters, storage20),
    BM_MATERIALS = offsetof(GfxPrimitiveKind1Parameters, storage28)
};
typedef char GfxBinaryMeshLayout[(BM_LOCAL_SIZE == 136 && BM_PARAMS == 148 &&
    BM_RESULT == 156 && BM_PREFIX == 172 && sizeof(GfxBinaryMeshFrame) == 176) ? 1 : -1];

/* @original Gfx_LoadLegacyBinaryMesh (IGN_WIN.EXE @ 0x00462110, original source unknown)
 * The five-word result is returned through VC++'s hidden pointer. Preserve
 * partial returns, live storage reads and the ordered x87 conversions. */
__declspec(naked)
GfxImageResourceListsView __cdecl Gfx_LoadLegacyBinaryMesh(const uint8_t *cursor,
    uint32_t unused_a, uint32_t unused_b, const char *prefix)
{
    __asm {
        sub esp, BM_LOCAL_SIZE
        lea eax, [esp + BM_COUNTS - 16]
        push ebx
        lea ecx, [esp + BM_LISTS - 12]
        push esi
        push edi
        push ebp
        push eax
        push ecx
        call Gfx_InitResourceLists
        mov esi, dword ptr [esp + BM_CURSOR + 8]
        add esp, 8
        add esi, 4
        mov dword ptr [esp + BM_INSTANCE], 0
        mov ecx, dword ptr [esi-4]
        mov dword ptr [esp + BM_INSTANCES], ecx
        test ecx, ecx
        jle mesh_finish
    mesh_next:
        /* Select primitive templates 5, 6 and 7 by signed vertex count. */
        mov eax, dword ptr [esi]
        add esi, 4
        add esi, 4
        mov dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], eax
        cmp dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], 50
        mov eax, dword ptr [esi-4]
        mov dword ptr [esp + BM_FACE_COUNT], eax
        jge mesh_medium
        push 5
        jmp mesh_copy
    mesh_medium:
        cmp dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], 5000
        jge mesh_large
        push 6
        jmp mesh_copy
    mesh_large:
        cmp dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], 50000
        jge mesh_return_partial
        push 7
    mesh_copy:
        lea eax, [esp + BM_PRIMITIVE + 4]
        push eax
        call Gfx_CopyPrimitiveDescriptor
        mov edi, dword ptr [esp + BM_PARAMS + 8]
        mov eax, dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND + 8]
        shl eax, 3
        add esp, 8
        push eax
        call Gfx_AllocBytes
        mov dword ptr [esp + BM_UV + 4], eax
        add esp, 4
        cmp dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], 0
        jle mesh_face_count
        mov ebp, eax
        xor ebx, ebx
        mov eax, dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND]
        mov dword ptr [esp + BM_REMAINING], eax
    mesh_vertex:
        /* Three signed coordinates followed by binary32 U and V. */
        fild dword ptr [esi]
        mov ecx, dword ptr [edi + BM_VERTICES]
        add esi, 4
        add esi, 4
        add ebp, 8
        add esi, 4
        add ebx, 12
        add esi, 4
        fstp dword ptr [ecx+ebx*1-12]
        fild dword ptr [esi-12]
        mov ecx, dword ptr [edi + BM_VERTICES]
        add esi, 4
        fstp dword ptr [ecx+ebx*1-8]
        fild dword ptr [esi-12]
        mov ecx, dword ptr [edi + BM_VERTICES]
        fstp dword ptr [ecx+ebx*1-4]
        fld dword ptr [esi-8]
        fmul dword ptr [g_binaryMeshEncodeUv]
        call _ftol
        fld dword ptr [g_math3dUnitAndZero]
        mov dword ptr [ebp-8], eax
        fsub dword ptr [esi-4]
        fmul dword ptr [g_binaryMeshEncodeUv]
        call _ftol
        mov dword ptr [ebp-4], eax
        dec dword ptr [esp + BM_REMAINING]
        jne mesh_vertex
    mesh_face_count:
        mov eax, dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND]
        xor ebp, ebp
        mov dword ptr [edi], eax
        cmp dword ptr [esp + BM_FACE_COUNT], ebp
        jle mesh_publish
        xor ebx, ebx
        mov eax, dword ptr [esp + BM_FACE_COUNT]
        mov dword ptr [esp + BM_MATERIAL_OFFSET], ebp
        mov dword ptr [esp + BM_REMAINING], eax
    mesh_face:
        /* Three vertex indices followed by a NUL-terminated material name. */
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi+4]
        add esi, 4
        mov edx, dword ptr [edi + BM_FACES]
        add esi, 4
        mov dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND], eax
        mov eax, dword ptr [esi]
        add esi, 4
        mov dword ptr [esp + BM_THIRD], eax
        mov eax, dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND]
        mov dword ptr [edx+ebx*1], 3
        mov edx, dword ptr [edi + BM_FACES]
        mov dword ptr [edx+ebx*1+4], ecx
        mov edx, dword ptr [edi + BM_FACES]
        mov dword ptr [edx+ebx*1+8], eax
        mov edx, dword ptr [edi + BM_FACES]
        mov eax, dword ptr [esp + BM_THIRD]
        mov dword ptr [edx+ebx*1+12], eax
        mov edx, dword ptr [esp + BM_UV]
        lea ecx, [edx+ecx*8]
        mov edx, dword ptr [edi + BM_COORDS]
        fild dword ptr [ecx]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [edx+ebp*1]
        mov ecx, dword ptr [ecx+4]
        mov edx, dword ptr [edi + BM_COORDS]
        mov eax, dword ptr [esp + BM_VERTEX_COUNT_OR_SECOND]
        mov dword ptr [esp + BM_UV_WORD], ecx
        fild dword ptr [esp + BM_UV_WORD]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [edx+ebp*1+4]
        mov edx, dword ptr [esp + BM_UV]
        lea ecx, [edx+eax*8]
        mov eax, dword ptr [edi + BM_COORDS]
        fild dword ptr [ecx]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [eax+ebp*1+8]
        mov ecx, dword ptr [ecx+4]
        mov eax, dword ptr [edi + BM_COORDS]
        mov edx, dword ptr [esp + BM_UV]
        mov dword ptr [esp + BM_UV_WORD], ecx
        fild dword ptr [esp + BM_UV_WORD]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [eax+ebp*1+12]
        mov eax, dword ptr [esp + BM_THIRD]
        lea ecx, [edx+eax*8]
        mov eax, dword ptr [edi + BM_COORDS]
        fild dword ptr [ecx]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [eax+ebp*1+16]
        mov ecx, dword ptr [ecx+4]
        mov eax, dword ptr [edi + BM_COORDS]
        mov dword ptr [esp + BM_UV_WORD], ecx
        push esi
        fild dword ptr [esp + BM_UV_WORD + 4]
        fmul dword ptr [g_binaryMeshDecodeUv]
        fstp dword ptr [eax+ebp*1+20]
        call Gfx_FindNamedResource
        add esp, 4
        test eax, eax
        jne mesh_material_ready
        lea eax, [esp + BM_COUNTS]
        lea ecx, [esp + BM_LISTS]
        mov edx, dword ptr [esp + BM_PREFIX]
        push eax
        push ecx
        push edx
        push esi
        call Gfx_LoadLegacyImageResource
        add esp, 16
    mesh_material_ready:
        mov edx, dword ptr [edi + BM_MATERIALS]
        mov ecx, dword ptr [esp + BM_MATERIAL_OFFSET]
        mov dword ptr [edx+ecx*1], eax
        cmp byte ptr [esi], 0
        je mesh_name_done
    mesh_name_scan:
        inc esi
        cmp byte ptr [esi], 0
        jne mesh_name_scan
    mesh_name_done:
        inc esi
        add ebp, 24
        add dword ptr [esp + BM_MATERIAL_OFFSET], 4
        add ebx, 16
        dec dword ptr [esp + BM_REMAINING]
        jne mesh_face
    mesh_publish:
        mov edx, dword ptr [esp + BM_UV]
        push edx
        call Gfx_FreeBytes
        mov eax, dword ptr [esp + BM_FACE_COUNT + 4]
        lea ecx, [esp + BM_PRIMITIVE + 4]
        add esp, 4
        mov dword ptr [edi+12], eax
        push 0
        push ecx
        call Gfx_PrimitiveResourceOpNative
        add esp, 8
        test eax, eax
        je mesh_release
        lea ecx, [esp + BM_PRIMITIVE_IDS]
        push eax
        lea eax, [esp + BM_PRIMITIVE_COUNT + 4]
        push eax
        push ecx
        call Gfx_AppendResourceId
        add esp, 12
    mesh_release:
        lea eax, [esp + BM_PRIMITIVE]
        push eax
        call Gfx_FreePrimitiveOwnedFields
        inc dword ptr [esp + BM_INSTANCE + 4]
        mov eax, dword ptr [esp + BM_INSTANCE + 4]
        add esp, 4
        cmp eax, dword ptr [esp + BM_INSTANCES]
        jl mesh_next
    mesh_finish:
        /* Complete lists end with named, image and primitive zero IDs. */
        lea eax, [esp + BM_NAMED_COUNT]
        push 0
        lea ecx, [esp + BM_NAMED_IDS + 4]
        push eax
        push ecx
        call Gfx_AppendResourceId
        lea ecx, [esp + BM_IMAGE_COUNT + 12]
        lea edx, [esp + BM_IMAGE_IDS + 12]
        add esp, 12
        push 0
        push ecx
        push edx
        call Gfx_AppendResourceId
        lea ecx, [esp + BM_PRIMITIVE_COUNT + 12]
        lea edx, [esp + BM_PRIMITIVE_IDS + 12]
        add esp, 12
        push 0
        push ecx
        push edx
        call Gfx_AppendResourceId
        lea esi, [esp + BM_LISTS + 12]
        mov eax, dword ptr [esp + BM_RESULT + 12]
        add esp, 12
        mov edi, eax
        mov ecx, 5
        rep movsd
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BM_LOCAL_SIZE
        ret
    mesh_return_partial:
        /* Oversized input returns the lists accumulated so far. */
        lea esi, [esp + BM_LISTS]
        mov eax, dword ptr [esp + BM_RESULT]
        mov edi, eax
        mov ecx, 5
        rep movsd
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, BM_LOCAL_SIZE
        ret
    }
}

/* Both the text and 3DS loaders ignore trailing caller-supplied transform
 * arguments. These cdecl call sites retain those words on the caller's stack. */
GfxImageResourceListsView __cdecl Gfx_TextMeshLoad(const char *text,
    const double *, const struct GfxSecondaryDescriptorTriple *);
GfxImageResourceListsView __cdecl Gfx_MeshRead3ds(uint8_t *input, const char *prefix,
    const double *, const struct GfxSecondaryDescriptorTriple *);
GfxImageResourceListsView __cdecl ChunkInput_LoadResources(uint32_t input,
    const char *prefix, int32_t option_a, int32_t option_b);
#include "crt_case_conversion.h"

char g_gfxMeshFileExtensions[4][4] = { "l3d", "3ds", "tmp", "geo" };
#include "menu_extra_text.h"

typedef struct GfxMeshFileFrame {
    void *input;
    GfxImageResourceListsView lists;
    GfxImageResourceCountsView counts;
    GfxImageResourceListsView temporary;
} GfxMeshFileFrame;
typedef char GfxMeshFileFrameLayout[(sizeof(GfxMeshFileFrame) == 64 &&
    offsetof(GfxMeshFileFrame, lists) == 4 && offsetof(GfxMeshFileFrame, counts) == 24 &&
    offsetof(GfxMeshFileFrame, temporary) == 44) ? 1 : -1];

/* @original Gfx_LoadMeshByFormat (IGN_WIN.EXE @ 0x00461BA0, original source unknown) */
GfxImageResourceListsView __cdecl Gfx_LoadMeshByFormat(int32_t format,
    uint8_t *input, const double *position, const GfxSecondaryDescriptorTriple *offset,
    const char *prefix)
{
    GfxImageResourceListsView lists;
    GfxImageResourceCountsView counts;
    Gfx_InitResourceLists(&lists, &counts);
    switch (format) {
    case 1:
        lists = Gfx_TextMeshLoad((const char *)input, position, offset);
        Gfx_TransformMeshSecondaryResources((GfxMeshSecondaryLists *)&lists,
            (GfxMeshSecondaryCounts *)&counts, position, offset);
        return lists;
    case 3:
        lists = Gfx_LoadLegacyBinaryMesh(input, (uint32_t)position, (uint32_t)offset, prefix);
        Gfx_TransformMeshSecondaryResources((GfxMeshSecondaryLists *)&lists,
            (GfxMeshSecondaryCounts *)&counts, position, offset);
        return lists;
    case 4:
        lists = Gfx_MeshRead3ds(input, prefix, position, offset);
        Gfx_TransformMeshSecondaryResources((GfxMeshSecondaryLists *)&lists,
            (GfxMeshSecondaryCounts *)&counts, position, offset);
        return lists;
    case 5:
        lists = ChunkInput_LoadResources((uint32_t)input, prefix, (int32_t)position, (int32_t)offset);
        Gfx_TransformMeshSecondaryResources((GfxMeshSecondaryLists *)&lists,
            (GfxMeshSecondaryCounts *)&counts, position, offset);
        return lists;
    default:
        return lists;
    }
}

enum {
    GfxMeshFileFrameBytes = sizeof(GfxMeshFileFrame),
    GfxMeshFileResultOffset = offsetof(GfxMeshFileFrame, lists),
    GfxMeshFileCountsOffset = offsetof(GfxMeshFileFrame, counts),
    GfxMeshFileTemporaryOffset = offsetof(GfxMeshFileFrame, temporary),
    GfxMeshResultWords = sizeof(GfxImageResourceListsView) / sizeof(uint32_t)
};




typedef struct GfxResourceBakeControl {
    int32_t initialize;
    int32_t bake;
} GfxResourceBakeControl;

volatile GfxResourceBakeControl g_resourceBakeControl = {1, 0};
extern const uint8_t *volatile g_resourceBakePalette;
extern uint8_t *g_resourceBakeColorCube;

void Gfx_BakeResourceLightmaps(GfxSecondaryDescriptor *camera);

typedef struct GfxResourceSceneFrame {
    GfxSecondaryDescriptor camera;
    GfxPrimitiveDescriptorView primitive;
} GfxResourceSceneFrame;

typedef char GfxResourceSceneFrameLayout[(sizeof(GfxResourceSceneFrame) == 104 &&
    offsetof(GfxResourceSceneFrame, primitive) == 44) ? 1 : -1];

enum {
    GfxSceneFrameBytes = sizeof(GfxResourceSceneFrame),
    GfxSceneSavedRegisters = 4 * sizeof(uint32_t),
    GfxSceneCameraSlot = GfxSceneSavedRegisters + offsetof(GfxResourceSceneFrame, camera),
    GfxScenePrimitiveSlot = GfxSceneSavedRegisters + offsetof(GfxResourceSceneFrame, primitive),
    GfxSceneFirstArg = GfxSceneFrameBytes + GfxSceneSavedRegisters + sizeof(uint32_t),
    GfxSceneCameraIdArg = GfxSceneFirstArg,
    GfxScenePixelsArg = GfxSceneFirstArg + sizeof(uint32_t),
    GfxScenePaletteArg = GfxSceneFirstArg + 2 * sizeof(uint32_t),
    GfxSceneCameraPrimitiveId = offsetof(GfxSecondaryDescriptor, opaque36),
    GfxScenePrimitiveParameters = offsetof(GfxPrimitiveDescriptorView, parameters),
    GfxSceneViewWidth = offsetof(GfxPrimitiveKind2Parameters, width20),
    GfxSceneViewHeight = offsetof(GfxPrimitiveKind2Parameters, height24),
    GfxSceneBakeInitialize = offsetof(GfxResourceBakeControl, initialize),
    GfxSceneBakeEnabled = offsetof(GfxResourceBakeControl, bake),
    GfxSceneSlotCapacity = offsetof(GfxPointerTable, capacity),
    GfxSceneSlotRecords = offsetof(GfxPointerTable, records),
    GfxSceneSlotBytes = sizeof(void *),
    GfxSceneCameraBytes = sizeof(GfxSecondaryDescriptor),
    GfxSceneCameraWords = sizeof(GfxSecondaryDescriptor) / sizeof(uint32_t),
    GfxSceneObjectBytes = sizeof(GfxSecondaryRecord),
    GfxSceneObjectWords = sizeof(GfxSecondaryRecord) / sizeof(uint32_t),
    GfxSceneInstanceArgs = sizeof(GfxSecondaryRecord) + sizeof(GfxSecondaryDescriptor) + sizeof(uint32_t)
};

/* @original Gfx_DrawResourceScene (IGN_WIN.EXE @ 0x0045E760, original source unknown) */
/* Preserve the original operand direction and signed branch at the loop latch.
 * Pinned complete-unit C trials reverse CMP/Jcc there; see the scene evidence. */
__declspec(naked)
void Gfx_DrawResourceScene(int32_t camera_id, uint8_t *pixels, const uint8_t *palette)
{
    __asm {
        sub esp, GfxSceneFrameBytes
        cmp dword ptr [g_resourceBakeControl + GfxSceneBakeInitialize], 1
        push ebx
        push esi
        push edi
        push ebp
        jne short describe_camera
        mov eax, [esp + GfxScenePaletteArg]
        push 65536
        mov g_resourceBakePalette, eax
        call Gfx_AllocBytes
        add esp, 4
        mov g_resourceBakeColorCube, eax
        cmp dword ptr [g_resourceBakeControl + GfxSceneBakeEnabled], 1
        jne short describe_camera
        push eax
        mov ecx, g_resourceBakePalette
        push ecx
        call Gfx_BuildResourceColorCube
        add esp, 8

    describe_camera:
        mov eax, [esp + GfxSceneCameraIdArg]
        lea ecx, [esp + GfxSceneCameraSlot]
        push eax
        push ecx
        call Gfx_CopySecondaryResourceDescriptor
        mov ecx, [esp + GfxSceneCameraSlot + 8 + GfxSceneCameraPrimitiveId]
        lea edx, [esp + GfxScenePrimitiveSlot + 8]
        add esp, 8
        push ecx
        push edx
        call Gfx_CopyPrimitiveDescriptor
        mov esi, [esp + GfxScenePrimitiveSlot + 8 + GfxScenePrimitiveParameters]
        add esp, 8
        cmp dword ptr [g_resourceBakeControl + GfxSceneBakeInitialize], 1
        jne short configure_dispatch
        lea eax, [esp + GfxSceneCameraSlot]
        push eax
        call Gfx_BakeResourceLightmaps
        add esp, 4

    configure_dispatch:
        mov dword ptr [g_resourceBakeControl + GfxSceneBakeInitialize], 0
        push 8
        mov eax, [esi + GfxSceneViewHeight]
        push eax
        mov ecx, [esi + GfxSceneViewWidth]
        mov eax, [esp + GfxScenePixelsArg + 8]
        push ecx
        push ecx
        mov ebx, 1
        push eax
        call Gfx_ConfigureDispatch
        add esp, 20
        call Gfx_ResourceDrawNoop
        call Gfx_ResetResourceDrawQueue
        cmp dword ptr [g_nativeSecondaryControl + GfxSceneSlotCapacity], ebx
        jle short flush_queue
        mov ebp, GfxSceneSlotBytes

    draw_slot:
        mov eax, dword ptr [g_nativeSecondaryControl + GfxSceneSlotRecords]
        mov edx, [eax + ebp]
        test edx, edx
        je short next_slot
        mov eax, [esp + GfxScenePixelsArg]
        lea esi, [esp + GfxSceneCameraSlot]
        push eax
        mov ecx, GfxSceneCameraWords
        sub esp, GfxSceneCameraBytes
        mov edi, esp
        rep movsd
        sub esp, GfxSceneObjectBytes
        mov esi, edx
        mov edi, esp
        mov ecx, GfxSceneObjectWords
        rep movsd
        call Gfx_DrawResourceInstance
        add esp, GfxSceneInstanceArgs

    next_slot:
        add ebp, GfxSceneSlotBytes
        inc ebx
        cmp ebx, dword ptr [g_nativeSecondaryControl + GfxSceneSlotCapacity]
        jl short draw_slot

    flush_queue:
        call Gfx_FlushResourceDrawQueue
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, GfxSceneFrameBytes
        ret
    }
}

#include "math3d.h"
#include "crt_power_entry.h"

extern uint8_t g_resourceBakeScratch[];
extern int32_t g_resourceBakeLights[];

/* The compiler aligns the first binary64 value at offset eight. */
typedef struct GfxLightmapConstants {
    float cells_per_unit;
    double one;
    float units_per_cell;
    float one_third;
    double inverse_uv_scale;
    double half;
} GfxLightmapConstants;
typedef char GfxLightmapConstantLayout[(sizeof(GfxLightmapConstants) == 40 &&
    offsetof(GfxLightmapConstants, one) == 8 &&
    offsetof(GfxLightmapConstants, units_per_cell) == 16 &&
    offsetof(GfxLightmapConstants, one_third) == 20 &&
    offsetof(GfxLightmapConstants, inverse_uv_scale) == 24 &&
    offsetof(GfxLightmapConstants, half) == 32) ? 1 : -1];
typedef char GfxLightmapTextureView[(offsetof(TextureSurface, pixels) == 16 &&
    offsetof(TextureSurface, pitch) == 20 && sizeof(LightmapVertex) == 20 &&
    offsetof(TextureUVMatrix, u0) == offsetof(LightmapVertex, u) &&
    offsetof(TextureUVMatrix, u2) == 3 * sizeof(LightmapVertex) +
        offsetof(LightmapVertex, u)) ? 1 : -1];
extern const volatile GfxLightmapConstants g_resourceLightmapConstants =
    { 1.0f / 30.0f, 1.0, 30.0f, 1.0f / 3.0f, 1.0 / 256.0, 0.5 };
extern const volatile double g_resourceBakeZero;

#define BAKE_POSITION(dst, src) \
    (dst).x = (src).x; (dst).y = (src).y; (dst).z = (src).z

/* @original Gfx_BakeResourceLightmaps (IGN_WIN.EXE @ 0x00463CD0, original source unknown) */

void Gfx_BakeResourceLightmaps(GfxSecondaryDescriptor *camera)
{
    GfxSecondaryDescriptor object, light;
    GfxPrimitiveDescriptorView primitive, light_primitive;
    GfxPrimitiveKind1Parameters *mesh;
    GfxPrimitiveKind2Parameters *view;
    GfxNamedPrimitiveDescriptor material;
    GfxSpriteDescriptor texture, fallback;
    uint32_t parameter[4], default_pixel = 45;
    int triangle, id = 0, light_count = 0, i, j, fallback_id, image_id;
    int width, height, tex_width, tex_height, step, exponent;
    float length_u, length_v, fraction_u, fraction_v;
    float extent_u, extent_v, tex_scale, edge_lengths[2], vertex_lengths[3];
    double ratio, scale;
    union { float value; int32_t bits; } rounded;
    Vec3d tri[3], points[4], lit[4], normal, centroid, directions[3], axes[2];
    LightmapVertex corners[4];
    float *uv;
    uint8_t *expanded, *modulated, *indexed;
    if (g_resourceBakeControl.bake != 1) return;
    Gfx_CopyPrimitiveDescriptor(&primitive, camera->opaque36);
    if (primitive.kind != 2) return;
    view = (GfxPrimitiveKind2Parameters *)primitive.parameters;
    g_resourceBakeControl.bake = 0;
    parameter[0] = 12;
    parameter[1] = 1;
    parameter[2] = parameter[3] = 0;
    Gfx_CreateSpriteDescriptor(&fallback, 0);
    fallback.words[1] = fallback.words[2] = 1;
    fallback.words[4] = (uint32_t)&default_pixel;
    fallback.words[5] = 0;
    fallback_id = Gfx_SpriteImageOpNative(&fallback, 0);
    while ((id = Gfx_NextSecondaryResourceId(id)) != -1) {
        Gfx_CopySecondaryResourceDescriptor(&object, id);
        Gfx_CopyPrimitiveDescriptor(&primitive, object.opaque36);
        if (primitive.kind == 3)
            g_resourceBakeLights[light_count++] = id;
        Gfx_FreePrimitiveOwnedFields(&primitive);
    }
    /* Mesh replacement starts a second scan of the live secondary table. */
    id = 0;
    while ((id = Gfx_NextSecondaryResourceId(id)) != -1) {
        if (id == 0) continue;
        Gfx_CopySecondaryResourceDescriptor(&object, id);
        if (!object.opaque36) continue;
        Gfx_CopyPrimitiveDescriptor(&primitive, object.opaque36);
        if (primitive.kind == 1) {
            mesh = (GfxPrimitiveKind1Parameters *)primitive.parameters;
            for (triangle = 0; triangle < (int32_t)mesh->count12; ++triangle) {
                Math3d_SetupTriangleLightmapQuad((Vec3d *)&object, (LightmapMesh *)mesh, triangle);
                for (i = 0; i < 3; ++i) { BAKE_POSITION(tri[i], g_lightmapTriangleVertices[i]); }
                Vec3d_ComputeNormal(&tri[0], &tri[1], &tri[2], &normal);
                Vec3d_Normalize(&normal);
                for (i = 0; i < 4; ++i) { BAKE_POSITION(points[i], g_lightmapQuadVertices[i]); }
                length_u = (float)Vec3d_Distance(&points[0], &points[1]);
                length_v = (float)Vec3d_Distance(&points[0], &points[3]);
                width = (int)(length_u * g_resourceLightmapConstants.cells_per_unit + g_resourceLightmapConstants.one);
                height = (int)(length_v * g_resourceLightmapConstants.cells_per_unit + g_resourceLightmapConstants.one);
                step = 1;
                while (height > 128 || width > 128) {
                    step *= 2;
                    width = (width + 1) / 2;
                    height = (height + 1) / 2;
                }
                fraction_u = ((float)step * width * g_resourceLightmapConstants.units_per_cell) / length_u;
                fraction_v = ((float)step * height * g_resourceLightmapConstants.units_per_cell) / length_v;
#define BAKE_LIGHT_AXIS(axis) \
                corners[3].axis = (g_lightmapQuadVertices[3].axis - g_lightmapQuadVertices[0].axis) * fraction_v + g_lightmapQuadVertices[0].axis; \
                lit[0].axis = g_lightmapQuadVertices[0].axis; \
                lit[1].axis = g_lightmapQuadVertices[0].axis + (g_lightmapQuadVertices[1].axis - g_lightmapQuadVertices[0].axis) * fraction_u; \
                lit[2].axis = corners[3].axis + (g_lightmapQuadVertices[1].axis - g_lightmapQuadVertices[0].axis) * fraction_u; \
                lit[3].axis = corners[3].axis
                BAKE_LIGHT_AXIS(x); BAKE_LIGHT_AXIS(y); BAKE_LIGHT_AXIS(z);
#undef BAKE_LIGHT_AXIS
                centroid.x = ((double)g_lightmapTriangleVertices[1].x + g_lightmapTriangleVertices[2].x + g_lightmapTriangleVertices[0].x) * g_resourceLightmapConstants.one_third;
                centroid.y = ((double)g_lightmapTriangleVertices[0].y + g_lightmapTriangleVertices[1].y + g_lightmapTriangleVertices[2].y) * g_resourceLightmapConstants.one_third;
                centroid.z = (double)g_lightmapTriangleVertices[1].z + g_lightmapTriangleVertices[2].z;
                centroid.z += g_lightmapTriangleVertices[0].z;
                centroid.z *= g_resourceLightmapConstants.one_third;
                ratio = Vec3d_Distance((Vec3d *)camera, &centroid);
                scale = view->scale44 * g_resourceLightmapConstants.inverse_uv_scale;
                ratio /= scale;
                rounded.value = (float)ratio;
                if (ratio > g_math3dUnitAndZero[0]) {
                    exponent = 0;
                    if (rounded.bits > 0x3f800000) {
                        ratio = rounded.value;
                        do { ratio *= g_resourceLightmapConstants.half; ++exponent; } while (ratio > g_math3dUnitAndZero[0]);
                    }
                } else {
                    exponent = -1;
                    if (rounded.bits < 0x3f800000) {
                        ratio = rounded.value;
                        do { ratio *= g_primitiveProjectionTwoF32; --exponent; } while (ratio < g_math3dUnitAndZero[0]);
                    }
                }
                tex_scale = (float)(pow(g_primitiveProjectionTwoF64, exponent) * scale);
                extent_u = view->scale44 * length_u;
                extent_v = view->scale44 * length_v;
                tex_width = (int)(extent_u / (tex_scale * g_resourceUvScale) + g_resourceLightmapConstants.one);
                tex_height = (int)(extent_v / (tex_scale * g_resourceUvScale) + g_resourceLightmapConstants.one);
                if (!tex_width) tex_width = 1;
                if (!tex_height) tex_height = 1;
                while ((tex_width | tex_height) >= 128) {
                    tex_scale *= g_primitiveProjectionTwoF32;
                    tex_width = (int)(extent_u / (tex_scale * g_resourceUvScale) + g_resourceLightmapConstants.one);
                    tex_height = (int)(extent_v / (tex_scale * g_resourceUvScale) + g_resourceLightmapConstants.one);
                }
                fraction_u = tex_width / (extent_u / (tex_scale * g_resourceUvScale));
                fraction_v = tex_height / (extent_v / (tex_scale * g_resourceUvScale));
                corners[0] = g_lightmapQuadVertices[0];
#define BAKE_TEXTURE_AXIS(axis) \
                corners[1].axis = corners[0].axis + (g_lightmapQuadVertices[1].axis - corners[0].axis) * fraction_u; \
                corners[3].axis = corners[0].axis + (g_lightmapQuadVertices[3].axis - corners[0].axis) * fraction_v; \
                corners[2].axis = corners[3].axis + (g_lightmapQuadVertices[1].axis - corners[0].axis) * fraction_u
                BAKE_TEXTURE_AXIS(x); BAKE_TEXTURE_AXIS(y); BAKE_TEXTURE_AXIS(z);
                BAKE_TEXTURE_AXIS(u); BAKE_TEXTURE_AXIS(v);
#undef BAKE_TEXTURE_AXIS
                Gfx_CopyNamedPrimitiveDescriptor(&material, ((int32_t *)mesh->storage28)[triangle]);
                image_id = fallback_id;
                if (material.prefix.parameters && material.prefix.parameters[1] == 1)
                    image_id = material.prefix.parameters[2];
                Gfx_CreateSpriteDescriptor(&texture, image_id);
                Math3d_ClearRGB(g_resourceBakeScratch, width, height, 768);
                for (i = 0; i < light_count; ++i) {
                    Gfx_CopySecondaryResourceDescriptor(&light, g_resourceBakeLights[i]);
                    Gfx_CopyPrimitiveDescriptor(&light_primitive, light.opaque36);
                    Math3d_ApplyLight(width, height, g_resourceBakeScratch, &lit[0], &lit[1], &lit[2], &lit[3],
                                      &normal, (Vec3d *)&light, (const LightSource *)light_primitive.parameters, (LightingParams *)&material);
                    Gfx_FreePrimitiveOwnedFields(&light_primitive);
                }
                /* Each intermediate starts on a 768-byte row of the same scratch area. */
                expanded = g_resourceBakeScratch + height * 768;
                Math3d_ExpandPaletteToRGB((uint8_t *)texture.words[4], texture.words[1], texture.words[2],
                                          texture.words[5], expanded, 768, g_resourceBakePalette);
                texture.words[4] = (uint32_t)expanded;
                texture.words[5] = 256;
                modulated = g_resourceBakeScratch + (height + texture.words[2]) * 768;
                Math3d_ModulateTextureLightmap((int)expanded, 0, 0, texture.words[1], texture.words[2], 768,
                        g_resourceBakeScratch, 0, 0, width, height, 768, modulated, tex_width, tex_height, 768,
                        (TextureUVMatrix *)corners, (TextureSurface *)&texture);
                indexed = g_resourceBakeScratch + (height + texture.words[2] + tex_height) * 768;
                Math3d_QuantizeRGBToPalette(modulated, tex_width, tex_height, 768, indexed, 256, g_resourceBakeColorCube);
                Gfx_FreeSpriteDescriptor(&texture);
                Gfx_CreateSpriteDescriptor(&texture, 0);
                texture.words[1] = tex_width;
                texture.words[2] = tex_height;
                texture.words[4] = (uint32_t)indexed;
                texture.words[5] = 256;
                image_id = Gfx_SpriteImageOpNative(&texture, 0);
                Gfx_FreeSpriteDescriptor(&texture);
#define BAKE_DELTA(dst, vertex) \
                (dst).x = (vertex).x - corners[0].x; \
                (dst).y = (vertex).y - corners[0].y; \
                (dst).z = (vertex).z - corners[0].z
                for (i = 0; i < 3; ++i) {
                    BAKE_DELTA(directions[i], g_lightmapTriangleVertices[i]);
                    vertex_lengths[i] = (float)Vec3d_Length(&directions[i]);
                    Vec3d_Normalize(&directions[i]);
                }
                BAKE_DELTA(axes[0], corners[1]);
                BAKE_DELTA(axes[1], corners[3]);
#undef BAKE_DELTA
                for (j = 0; j < 2; ++j) edge_lengths[j] = (float)Vec3d_Length(&axes[j]);
                for (j = 0; j < 2; ++j) Vec3d_Normalize(&axes[j]);
                for (i = 0; i < 3; ++i)
                    for (j = 0; j < 2; ++j)
                        ((float *)mesh->storage20)[6*triangle + 2*i+j] =
                            (float)(Vec3d_DotProduct(&axes[j], &directions[i]) * vertex_lengths[i] / edge_lengths[j]);
                for (i = 0; i < 6; ++i) {
                    uv = (float *)mesh->storage20 + 6*triangle+i;
                    if (*uv > g_resourceLightmapConstants.one) *uv = 0.999999f;
                    if (*uv < g_resourceBakeZero) *uv = 0.0000001f;
                }
                parameter[2] = image_id;
                material.prefix.parameters = parameter;
                ((int32_t *)mesh->storage28)[triangle] = Gfx_NamedPrimitiveOpNative(&material, 0);
                Gfx_FreeNamedPrimitiveDescriptor(&material);
            }
            object.opaque36 = Gfx_PrimitiveResourceOpNative(&primitive, 0);
            Gfx_SecondaryResourceOpNative(&object, id);
        }
        Gfx_FreePrimitiveOwnedFields(&primitive);
    }
}
#undef BAKE_POSITION

/* @original Gfx_LoadMeshFile (IGN_WIN.EXE @ 0x00461A90, original source unknown)
 * Keep the caller's uninitialized count and input slots at their original
 * stack offsets, including when the filename has no dot or open fails. */
GfxImageResourceListsView __cdecl Gfx_LoadMeshFile(char *filename, const double *position,
    const GfxSecondaryDescriptorTriple *offset, const char *prefix)
{
    uint8_t *input;
    GfxImageResourceListsView lists;
    GfxImageResourceCountsView counts;
    int32_t format;
    int32_t scan;
    int32_t extension;
    char *name;
    format = 0;
    name = filename;
    (void)Gfx_LoadFileBuffer(name, (const char *)&g_menuExtraTextStorage + MenuExtraTextEmptyOffset,
        (void **)&input);
    extension = counts.opaque0;
    for (scan = 0; scan < 512; ++scan) {
        if (name[scan] == 0) break;
        if (name[scan] == '.') extension = scan + 1;
    }
    name += extension;
    if (_strcmpi(g_gfxMeshFileExtensions[3], name) == 0) format = 1;
    if (_strcmpi(g_gfxMeshFileExtensions[2], name) == 0) format = 3;
    if (_strcmpi(g_gfxMeshFileExtensions[1], name) == 0) format = 4;
    if (_strcmpi(g_gfxMeshFileExtensions[0], name) == 0) format = 5;
    if (format != 0) {
        lists = Gfx_LoadMeshByFormat(format, input, position, offset, prefix);
    } else {
        Gfx_InitResourceLists(&lists, &counts);
    }
    Gfx_FreeBytes(input);
    return lists;
}


#ifdef __cplusplus
}
#endif
