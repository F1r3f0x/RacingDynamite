/* Windows handle-table initialization. Original source filename is unknown;
 * mem.c is the reconstruction module, inferred from adjacent handle consumers.
 */
#include "mem.h"
#include "input.h"
#include <stddef.h>

/* CRT caller-cleanup free boundary; native heap behavior is not reconstructed. */
#ifdef __cplusplus
extern "C" {
#endif
extern void free(void *pointer);
extern void *malloc(size_t size);
extern void exit(int status);
#ifdef __cplusplus
}
#endif
extern int Log_Printf(const char *format, ...);

/* Independently inspected Windows startup dependencies. Bodies remain outside
 * this bounded reconstruction; names are semantic, not original symbols.
 * VAs: 0x0045B4F0, 0x00455AB0, 0x0045E610, 0x00456AF0 respectively.
 */
extern int Lisa_PrintVersion(void);
extern void Gfx_InitPrimitiveState(void);
extern int Gfx_SelectBackend(int backend);

typedef char Mem_UIntMustBe32Bits[(sizeof(unsigned int) == 4) ? 1 : -1];
typedef char Mem_ShortMustBe16Bits[(sizeof(short) == 2) ? 1 : -1];
typedef char Mem_PointerMustBe32Bits[(sizeof(void *) == 4) ? 1 : -1];
typedef char Mem_CallbackMustBe32Bits[(sizeof(Mem_ShutdownCallback) == 4) ? 1 : -1];

/* IGN_WIN.EXE preferred VAs: flag 0x004BAB38 (file initialized zero),
 * status 0x005116E0 (800 bytes), IDs 0x00511230 (400 bytes),
 * cursor 0x00512040 (2 bytes). The latter three are loader-zeroed .data.
 */
unsigned int g_memHandlesInitialized = 0;
extern unsigned int g_memHandleStatus[MEM_HANDLE_COUNT];
extern short g_memHandleIds[MEM_HANDLE_COUNT];
extern short g_memHandleCursor;

/* IGN_WIN.EXE loader-zeroed .data: contexts 0x00510BF0,
 * parameters 0x00510F10, registered IDs 0x005113C0,
 * callbacks 0x00511A00, flags 0x00511D20 (800 bytes each).
 * Pending context/callback/parameter: 0x0063C690/694/698 (4 bytes each).
 * Names describe observed transfers, not recovered original symbols/types.
 */
extern volatile unsigned int g_memHandleContexts[MEM_HANDLE_COUNT];
extern volatile unsigned int g_memHandleParameters[MEM_HANDLE_COUNT];
extern volatile unsigned int g_memRegisteredHandleIds[MEM_HANDLE_COUNT];
extern volatile unsigned int g_memHandleCallbacks[MEM_HANDLE_COUNT];
extern volatile unsigned int g_memHandleFlags[MEM_HANDLE_COUNT];
extern volatile unsigned int g_memPendingContext;
extern volatile unsigned int g_memPendingCallback;
extern volatile unsigned int g_memPendingParameter;


/* IGN_WIN.EXE VA 0x0063C6A0: 256 loader-zeroed pool pointers.
 * Pool name occupies 64 bytes, then 64 page pointers. Pages contain 64
 * record-block pointers; each block contains 16 pointer/size dword pairs.
 */
extern MemPool * volatile g_memPools[MEM_POOL_COUNT];
typedef char Mem_RecordSize[(sizeof(MemAllocationRecord) == 8) ? 1 : -1];
typedef char Mem_RecordSizeOffset[(offsetof(MemAllocationRecord, size) == 4) ? 1 : -1];
typedef char Mem_PageSize[(sizeof(MemAllocationPage) == 256) ? 1 : -1];
typedef char Mem_PoolSize[(sizeof(MemPool) == 320) ? 1 : -1];
typedef char Mem_PoolPagesOffset[(offsetof(MemPool, pages) == 64) ? 1 : -1];

/* Keep this definition before Mem_Alloc for VC4.2 register stability; see
 * windows_memory_allocator_stability_matching.md. This is a compiler constraint,
 * not evidence of the original translation-unit order. */
/* @original Mem_CloseHandleId (IGN_WIN.EXE @ 0x0045B490, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; full ascending 200-slot scan clearing status==1 slots whose
 * registered ID matches handle_id and invoking each slot callback.
 */
int Mem_CloseHandleId(unsigned int handle_id)
{
    int offset;
    unsigned int parameter;
    Mem_ShutdownCallback callback;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    for (offset = 0; offset < MEM_HANDLE_COUNT * 4; offset += 4) {
        if (*(volatile unsigned int *)((char *)g_memHandleStatus + offset) == 1U &&
            *(volatile unsigned int *)((char *)g_memRegisteredHandleIds + offset) == handle_id) {
            *(volatile unsigned int *)((char *)g_memHandleStatus + offset) = 0U;
            parameter = *(volatile unsigned int *)((char *)g_memHandleParameters + offset);
            callback = (Mem_ShutdownCallback)*(volatile unsigned int *)((char *)g_memHandleCallbacks + offset);
            callback(parameter);
        }
    }
    return 1;
}

/* @original Mem_Alloc (IGN_WIN.EXE @ 0x0045AE10, inferred mem.c)
 * @fidelity EXACT
 * Ascending first-zero-size allocation; retains partial hierarchy on failure.
 * Lookahead reads at each exhausted array are authentic, even beyond its end.
 */
void *Mem_Alloc(int pool_id, unsigned int size)
{
    MemAllocationPage * volatile *page_cursor;
    volatile unsigned int *size_cursor;
    MemAllocationRecord * volatile *block_cursor;
    unsigned int pool_address;
    MemPool *pool;
    MemAllocationPage *page;
    MemAllocationRecord *records;
    void *pointer;
    int page_index;
    int block_index;
    int record_index;

    pool_address = (unsigned int)g_memPools + (unsigned int)pool_id * 4U;
    pool = *(MemPool * volatile *)pool_address;
    page_index = 0;
    /* Keep native lookahead reads using modular byte cursors, including
     * the word beyond an exhausted array. Chosen pointers are reloaded. */
    page_cursor = (MemAllocationPage * volatile *)((unsigned int)pool + offsetof(MemPool, pages));
    while (*page_cursor != NULL && page_index < MEM_POOL_PAGE_COUNT) {
        page = *page_cursor;
        block_index = 0;
        if (page->blocks[0] != NULL) {
            block_cursor = (MemAllocationRecord * volatile *)page;
            do {
                if (block_index >= MEM_POOL_BLOCK_COUNT) {
                    break;
                }
                records = *block_cursor;
                record_index = 0;
                size_cursor = &records[0].size;
                while (*size_cursor != 0U && record_index < MEM_POOL_RECORD_COUNT) {
                    size_cursor = (volatile unsigned int *)((unsigned int)size_cursor + sizeof(*records));
                    ++record_index;
                }
                if (record_index != MEM_POOL_RECORD_COUNT) {
                    pointer = malloc(size);
                    if (pointer == NULL) {
                        return NULL;
                    }
                    records[record_index].pointer = pointer;
                    records[record_index].size = size;
                    return pointer;
                }
                block_cursor = (MemAllocationRecord * volatile *)((unsigned int)block_cursor + sizeof(*block_cursor));
                ++block_index;
            } while (*block_cursor != NULL);
        }
        if (block_index != MEM_POOL_BLOCK_COUNT) {
            records = (MemAllocationRecord *)malloc(MEM_POOL_RECORD_COUNT * sizeof(*records));
            if (records == NULL) {
                return NULL;
            }
            page->blocks[block_index] = records;
            /* Record zero retains its old size until payload success. */
            for (record_index = 1; record_index < MEM_POOL_RECORD_COUNT; ++record_index) {
                records[record_index].size = 0U;
            }
            pointer = malloc(size);
            if (pointer == NULL) {
                return NULL;
            }
            records[0].pointer = pointer;
            records[0].size = size;
            return pointer;
        }
        page_cursor = (MemAllocationPage * volatile *)((unsigned int)page_cursor + sizeof(*page_cursor));
        ++page_index;
    }
    if (page_index == MEM_POOL_PAGE_COUNT) {
        return NULL;
    }
    page = (MemAllocationPage *)malloc(sizeof(*page));
    if (page == NULL) {
        return NULL;
    }
    pool->pages[page_index] = page;
    for (block_index = 0; block_index < MEM_POOL_BLOCK_COUNT; ++block_index) {
        page->blocks[block_index] = NULL;
    }
    records = (MemAllocationRecord *)malloc(MEM_POOL_RECORD_COUNT * sizeof(*records));
    if (records == NULL) {
        return NULL;
    }
    page->blocks[0] = records;
    size_cursor = &records[0].size;
    for (record_index = 0; record_index < MEM_POOL_RECORD_COUNT; ++record_index) {
        *size_cursor = 0U;
        size_cursor = (volatile unsigned int *)((unsigned int)size_cursor + sizeof(*records));
    }
    pointer = malloc(size);
    if (pointer == NULL) {
        return NULL;
    }
    records[0].pointer = pointer;
    records[0].size = size;
    return pointer;
}

/* @original Mem_ReleaseHandleId (IGN_WIN.EXE @ 0x0045B410, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; one stack dword, ordinary RET, EAX=0 disabled or 1 enabled.
 * Full ascending scan, including duplicate IDs; no callback or other cleanup.
 */
int Mem_ReleaseHandleId(unsigned int handle_id)
{
    int offset;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    for (offset = 0; offset < MEM_HANDLE_COUNT * 4; offset += 4) {
        if (*(volatile unsigned int *)((char *)g_memHandleStatus + offset) == 1U &&
            *(volatile unsigned int *)((char *)g_memRegisteredHandleIds + offset) == handle_id) {
            *(volatile unsigned int *)((char *)g_memHandleStatus + offset) = 0U;
        }
    }
    return 1;
}

/* @original Mem_ShutdownHandles (IGN_WIN.EXE @ 0x0045B240, inferred mem.c)
 * @fidelity EXACT
 * No arguments; x86 caller cleanup, EAX=1. Semantic name, unknown source name.
 * Two live scans; callbacks may mutate later slots or reenter after flag clear.
 */
int Mem_ShutdownHandles(void)
{
    int index;
    unsigned int flag;
    unsigned int parameter;
    Mem_ShutdownCallback callback;
    volatile unsigned int *status;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 1;
    }
    *(volatile unsigned int *)&g_memHandlesInitialized = 0U;
    status = g_memHandleStatus;
    flag = 0x10000U;
    for (index = 0; index < MEM_HANDLE_COUNT; ++index) {
        if (status[index] == 1U && g_memHandleFlags[index] == flag) {
            status[index] = 0U;
            parameter = g_memHandleParameters[index];
            callback = (Mem_ShutdownCallback)g_memHandleCallbacks[index];
            callback(parameter);
        }
    }
    flag = 0x20000U;
    for (index = 0; index < MEM_HANDLE_COUNT; ++index) {
        if (status[index] == 1U && g_memHandleFlags[index] == flag) {
            status[index] = 0U;
            parameter = g_memHandleParameters[index];
            callback = (Mem_ShutdownCallback)g_memHandleCallbacks[index];
            callback(parameter);
        }
    }
    return 1;
}

/* @original Mem_RegisterHandle (IGN_WIN.EXE @ 0x0045B360, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; explicit full-table guard and slot-byte-offset dataflow.
 * One stack dword; ordinary RET, caller cleanup; signed EAX result.
 */
int Mem_RegisterHandle(unsigned int handle_id)
{
    int index;
    unsigned int context;
    unsigned int offset;
    volatile unsigned int *status;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    status = g_memHandleStatus;
    for (index = 0; index <= MEM_HANDLE_COUNT; ++index) {
        if (index == MEM_HANDLE_COUNT) {
            return -1;
        }
        if (status[index] == 0U) {
            break;
        }
    }
    offset = (unsigned int)index * 4U;
    context = g_memPendingContext;
    *(volatile unsigned int *)((unsigned int)status + offset) = 1U;
    *(volatile unsigned int *)((unsigned int)g_memHandleFlags + offset) = 0x10000U;
    *(volatile unsigned int *)((unsigned int)g_memHandleContexts + offset) = context;
    *(volatile unsigned int *)((unsigned int)g_memRegisteredHandleIds + offset) = handle_id;
    *(volatile unsigned int *)((unsigned int)g_memHandleParameters + offset) = g_memPendingParameter;
    *(volatile unsigned int *)((unsigned int)g_memHandleCallbacks + offset) = g_memPendingCallback;
    return index;
}

/* @original Mem_NextHandleId (IGN_WIN.EXE @ 0x0045B1B0, inferred mem.c)
 * @fidelity EXACT
 * Semantic name, not a recovered symbol. No arguments; signed EAX result.
 * Behavioral reconstruction under the x86 flat-address contract in mem.h.
 * Integer/pointer conversion is target-specific, not portable ISO C.
 */
int Mem_NextHandleId(void)
{
    short cursor;
    int index;
    unsigned int address;

    if (g_memHandlesInitialized == 0U) {
        return -1;
    }
    cursor = *(volatile short *)&g_memHandleCursor;
    index = cursor;
    if (index + 1 < MEM_HANDLE_COUNT) {
        ++cursor;
        *(volatile short *)&g_memHandleCursor = cursor;
        /* Signed displacement remains modular, including readable words
         * before the table for negative cursor values. */
        address = (unsigned int)g_memHandleIds;
        address += (unsigned int)(index * 2);
        return *(short *)address;
    }
    return -1;
}

/* @original Mem_InitHandles (IGN_WIN.EXE @ 0x0045B1F0, inferred mem.c)
 * @fidelity EXACT
 * Behavioral reconstruction; compiler instruction equality is not claimed.
 * No arguments; EAX result, ordinary x86 caller-cleanup ABI, DF clear.
 */
int Mem_InitHandles(void)
{
    int i;

    if (g_memHandlesInitialized == 1U) {
        return 1;
    }
    g_memHandlesInitialized = 1U;
    for (i = 0; i < MEM_HANDLE_COUNT; ++i) {
        g_memHandleStatus[i] = 0U;
    }
    for (i = 0; i < MEM_HANDLE_COUNT; ++i) {
        g_memHandleIds[i] = (short)(i + 1);
    }
    g_memHandleCursor = 0;
    return 1;
}

/* @original Mem_CreatePool (IGN_WIN.EXE @ 0x0045AD80, inferred mem.c)
 * @fidelity EXACT
 * First null root; attach before name/pages initialization. Heap tail retained.
 * Reads the next source byte before the 63-byte copy limit.
 */
int Mem_CreatePool(const char *name)
{
    int index;
    int pool_id;
    MemPool *pool;
    const volatile char *source;
    volatile char *destination;

    for (pool_id = 0; pool_id < MEM_POOL_COUNT; ++pool_id) {
        if (g_memPools[pool_id] == NULL) {
            break;
        }
    }
    if (pool_id == MEM_POOL_COUNT) {
        return -1;
    }
    pool = (MemPool *)malloc(sizeof(*pool));
    if (pool == NULL) {
        return -1;
    }
    g_memPools[pool_id] = pool;
    destination = pool->name;
    if (name != NULL) {
        index = 0;
        source = name;
        while (source[index] != '\0' && index < 63) {
            destination[index] = source[index];
            ++index;
        }
        destination[index] = '\0';
    } else {
        destination[0] = '\0';
    }
    for (index = 0; index < MEM_POOL_PAGE_COUNT; ++index) {
        pool->pages[index] = NULL;
    }
    return pool_id;
}

#include "menu_audio_choice_labels.h"
#pragma data_seg(".MHEAD$R2")
MenuAudioChoiceLabels g_menuAudioChoiceLabels = { "11", "DEFAULT", "RANDOM", "CD TRACK" };
#pragma data_seg()

/* @original Mem_InitPools (IGN_WIN.EXE @ 0x0045AD50, inferred mem.c)
 * @fidelity EXACT
 * Unconditional reset without freeing roots; ignores default creation failure.
 */
int Mem_InitPools(void)
{
    int index;

    for (index = 0; index < MEM_POOL_COUNT; ++index) {
        g_memPools[index] = NULL;
    }
    Mem_CreatePool(g_memDefaultPoolName);
    return 1;
}

/* Borrowed native stack view for cached objects and countdowns. */
typedef struct MemDestroyFrame {
    unsigned int saved_ebp, saved_edi, saved_esi, saved_ebx;
    MemAllocationPage *page;
    MemAllocationPage * volatile *page_cursor;
    MemPool *pool;
    int blocks_remaining, pages_remaining;
    unsigned int return_address;
    int pool_id;
} MemDestroyFrame;

enum {
    MEM_DESTROY_LOCAL_BYTES = 20,
    MEM_DESTROY_PAGE = offsetof(MemDestroyFrame, page),
    MEM_DESTROY_CURSOR = offsetof(MemDestroyFrame, page_cursor),
    MEM_DESTROY_POOL = offsetof(MemDestroyFrame, pool),
    MEM_DESTROY_BLOCKS = offsetof(MemDestroyFrame, blocks_remaining),
    MEM_DESTROY_PAGES = offsetof(MemDestroyFrame, pages_remaining),
    MEM_DESTROY_ID = offsetof(MemDestroyFrame, pool_id),
    MEM_DESTROY_POOL_PAGES = offsetof(MemPool, pages),
    MEM_DESTROY_RECORD_BYTES = sizeof(MemAllocationRecord),
    MEM_DESTROY_SIZE_OFFSET = offsetof(MemAllocationRecord, size)
};

typedef char MemDestroyFrameCheck0[(sizeof(MemDestroyFrame) == 44) ? 1 : -1];
typedef char MemDestroyFrameCheck1[(sizeof(int) == 4 && sizeof(void *) == 4) ? 1 : -1];
typedef char MemDestroyFrameCheck2[(offsetof(MemDestroyFrame, saved_ebp) == 0) ? 1 : -1];
typedef char MemDestroyFrameCheck3[(offsetof(MemDestroyFrame, saved_edi) == 4) ? 1 : -1];
typedef char MemDestroyFrameCheck4[(offsetof(MemDestroyFrame, saved_esi) == 8) ? 1 : -1];
typedef char MemDestroyFrameCheck5[(offsetof(MemDestroyFrame, saved_ebx) == 12) ? 1 : -1];
typedef char MemDestroyFrameCheck6[(MEM_DESTROY_PAGE == 16) ? 1 : -1];
typedef char MemDestroyFrameCheck7[(MEM_DESTROY_CURSOR == 20) ? 1 : -1];
typedef char MemDestroyFrameCheck8[(MEM_DESTROY_POOL == 24) ? 1 : -1];
typedef char MemDestroyFrameCheck9[(MEM_DESTROY_BLOCKS == 28) ? 1 : -1];
typedef char MemDestroyFrameCheck10[(MEM_DESTROY_PAGES == 32) ? 1 : -1];
typedef char MemDestroyFrameCheck11[(offsetof(MemDestroyFrame, return_address) == 36) ? 1 : -1];
typedef char MemDestroyFrameCheck12[(MEM_DESTROY_ID == 40) ? 1 : -1];
typedef char MemDestroyFrameCheck13[(MEM_DESTROY_POOL_PAGES == 64 && MEM_DESTROY_RECORD_BYTES == 8 && MEM_DESTROY_SIZE_OFFSET == 4) ? 1 : -1];
typedef char MemDestroyFrameCheck14[(MEM_POOL_PAGE_COUNT == 64 && MEM_POOL_BLOCK_COUNT == 64 && MEM_POOL_RECORD_COUNT == 16) ? 1 : -1];

/* @original Mem_DestroyPool (IGN_WIN.EXE @ 0x0045B080, inferred mem.c)
 * @fidelity EXACT
 * Complete native cache/register and partial-fault exception; see memory
 * pool state evidence. Ascending size-gated payload release, then block/page/
 * root release; no null guard. Current objects stay cached across CRT calls.
 */
__declspec(naked)
int Mem_DestroyPool(int pool_id)
{
    __asm {
        mov eax, dword ptr [esp + 4]
        sub esp, MEM_DESTROY_LOCAL_BYTES
        push ebx
        mov ecx, dword ptr g_memPools[eax * 4]
        mov dword ptr [esp + MEM_DESTROY_POOL - 12], ecx
        push esi
        push edi
        lea eax, [ecx + MEM_DESTROY_POOL_PAGES]
        mov dword ptr [esp + MEM_DESTROY_CURSOR - 4], eax
        push ebp
        mov dword ptr [esp + MEM_DESTROY_PAGES], MEM_POOL_PAGE_COUNT
    mem_destroy_page:
        mov eax, dword ptr [esp + MEM_DESTROY_CURSOR]
        mov eax, dword ptr [eax]
        test eax, eax
        jz mem_destroy_next_page
        mov ebp, eax
        mov dword ptr [esp + MEM_DESTROY_PAGE], eax
        mov dword ptr [esp + MEM_DESTROY_BLOCKS], MEM_POOL_BLOCK_COUNT
    mem_destroy_block:
        mov ebx, dword ptr [ebp]
        test ebx, ebx
        jz mem_destroy_next_block
        lea edi, [ebx + MEM_DESTROY_SIZE_OFFSET]
        mov esi, MEM_POOL_RECORD_COUNT
    mem_destroy_record:
        cmp dword ptr [edi], 0
        jz mem_destroy_next_record
        mov eax, dword ptr [edi - MEM_DESTROY_SIZE_OFFSET]
        push eax
        call free
        add esp, 4
    mem_destroy_next_record:
        add edi, MEM_DESTROY_RECORD_BYTES
        dec esi
        jnz mem_destroy_record
        push ebx
        call free
        add esp, 4
    mem_destroy_next_block:
        add ebp, 4
        dec dword ptr [esp + MEM_DESTROY_BLOCKS]
        jnz mem_destroy_block
        mov eax, dword ptr [esp + MEM_DESTROY_PAGE]
        push eax
        call free
        add esp, 4
    mem_destroy_next_page:
        add dword ptr [esp + MEM_DESTROY_CURSOR], 4
        dec dword ptr [esp + MEM_DESTROY_PAGES]
        jnz mem_destroy_page
        mov eax, dword ptr [esp + MEM_DESTROY_POOL]
        push eax
        call free
        mov eax, dword ptr [esp + MEM_DESTROY_ID + 4]
        add esp, 4
        mov dword ptr g_memPools[eax * 4], 0
        mov eax, 1
        pop ebp
        pop edi
        pop esi
        pop ebx
        add esp, MEM_DESTROY_LOCAL_BYTES
        ret
    }
}

/* @original Mem_ShutdownPools (IGN_WIN.EXE @ 0x0045B140, inferred mem.c)
 * @fidelity EXACT
 * Live ascending root scan, skipping null roots; always returns 1.
 */
int Mem_ShutdownPools(void)
{
    int pool_id;

    for (pool_id = 0; pool_id < MEM_POOL_COUNT; ++pool_id) {
        if (g_memPools[pool_id] != NULL) {
            Mem_DestroyPool(pool_id);
        }
    }
    return 1;
}

/* @original Mem_InitSystem (IGN_WIN.EXE @ 0x0045B170, inferred mem.c)
 * @fidelity EXACT
 * Engine startup wrapper; all six dependency results are ignored. No guard.
 */
int Mem_InitSystem(void)
{
    Lisa_PrintVersion();
    Mem_InitPools();
    Mem_InitHandles();
    Input_ResetCallbacks();
    Gfx_InitPrimitiveState();
    Gfx_SelectBackend(0);
    return 1;
}

/* @original Mem_ShutdownSystem (IGN_WIN.EXE @ 0x0045B1A0, inferred mem.c)
 * @fidelity EXACT
 * Dispatch registered callbacks while pools exist, then destroy remaining pools.
 */
int Mem_ShutdownSystem(void)
{
    Mem_ShutdownHandles();
    Mem_ShutdownPools();
    return 1;
}

/*
 * @original Mem_Calloc (IGN_WIN.EXE @ 0x0045AFB0, mem.c)
 * @fidelity EXACT
 */
void *Mem_Calloc(int pool_id, unsigned int byte_count)
{
    void *allocation;

    allocation = Mem_Alloc(pool_id, byte_count);
    if (allocation != NULL) {
        /* Original flag-preserving x86 block; see the documented assembly
         * exception in windows_memory_file_matching.md. */
        __asm {
            pushf
            push edi
            cld
            mov edi, allocation
            xor eax, eax
            mov ecx, byte_count
            shr ecx, 2
            rep stosd
            mov ecx, byte_count
            and ecx, 3
            rep stosb
            pop edi
            popf
        }
    }
    return allocation;
}

/* @original Mem_RegisterSecondaryHandle (IGN_WIN.EXE @ 0x0045B2E0, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; registers first free slot with secondary pass flag 0x20000.
 * One stack dword; ordinary RET, caller cleanup; signed EAX result.
 */
int Mem_RegisterSecondaryHandle(unsigned int handle_id)
{
    int index;
    unsigned int context;
    unsigned int offset;
    volatile unsigned int *status;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    status = g_memHandleStatus;
    for (index = 0; index <= MEM_HANDLE_COUNT; ++index) {
        if (index == MEM_HANDLE_COUNT) {
            return -1;
        }
        if (status[index] == 0U) {
            break;
        }
    }
    offset = (unsigned int)index * 4U;
    context = g_memPendingContext;
    *(volatile unsigned int *)((unsigned int)status + offset) = 1U;
    *(volatile unsigned int *)((unsigned int)g_memHandleFlags + offset) = 0x20000U;
    *(volatile unsigned int *)((unsigned int)g_memHandleContexts + offset) = context;
    *(volatile unsigned int *)((unsigned int)g_memRegisteredHandleIds + offset) = handle_id;
    *(volatile unsigned int *)((unsigned int)g_memHandleParameters + offset) = g_memPendingParameter;
    *(volatile unsigned int *)((unsigned int)g_memHandleCallbacks + offset) = g_memPendingCallback;
    return index;
}

/* Definition placement and loop-local declarations preserve the complete VC4.2
 * instruction sequence; see windows_mem_free_cursor_state.md. Original source
 * definition order and final link placement remain unknown. */
/* @original Mem_Free (IGN_WIN.EXE @ 0x0045B000, inferred mem.c)
 * @fidelity EXACT
 * First pointer match in ascending page/block/record order, regardless of size.
 * Retains the record pointer; clears size after CRT free, including on repeat.
 */
int Mem_Free(int pool_id, void *pointer)
{
    int page_index;
    MemPool *pool;
    MemAllocationPage *page;
    MemAllocationRecord *records;

    /* Preserve raw x86 indexed address arithmetic without signed C overflow.
     * Normal pool IDs are 0..255. No bounds or null guard is introduced.
     */
    page_index = 0;
    pool = *(MemPool * volatile *)((unsigned int)g_memPools + (unsigned int)pool_id * 4U);
    for (; page_index < MEM_POOL_PAGE_COUNT; ++page_index) {
        page = pool->pages[page_index];
        if (page != NULL) {
            int block_index;
            for (block_index = 0; block_index < MEM_POOL_BLOCK_COUNT; ++block_index) {
                records = page->blocks[block_index];
                if (records != NULL) {
                    int record_index;
                    for (record_index = 0; record_index < MEM_POOL_RECORD_COUNT; ++record_index) {
                        if (records[record_index].pointer == pointer) {
                            free(pointer);
                            records[record_index].size = 0U;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

/* @original Mem_ReleaseHandleSlot (IGN_WIN.EXE @ 0x0045B3E0, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; clears g_memHandleStatus[slot_index] to zero without callback.
 * One stack dword, ordinary RET, EAX=0 disabled or 1 enabled.
 */
int Mem_ReleaseHandleSlot(int slot_index)
{
    volatile unsigned int *status;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    status = g_memHandleStatus;
    status[slot_index] = 0U;
    return 1;
}

/* @original Mem_CloseHandleSlot (IGN_WIN.EXE @ 0x0045B450, inferred mem.c)
 * @fidelity EXACT
 * Semantic name; clears g_memHandleStatus[slot_index] to zero and invokes the
 * slot callback with its stored parameter dword. EAX=0 disabled or 1 enabled.
 */
int Mem_CloseHandleSlot(int slot_index)
{
    unsigned int parameter;
    Mem_ShutdownCallback callback;
    volatile unsigned int *status;

    if (*(volatile unsigned int *)&g_memHandlesInitialized == 0U) {
        return 0;
    }
    status = g_memHandleStatus;
    status[slot_index] = 0U;
    parameter = g_memHandleParameters[slot_index];
    callback = (Mem_ShutdownCallback)g_memHandleCallbacks[slot_index];
    callback(parameter);
    return 1;
}

/*
 * @original Mem_FatalOutOfMemory (IGN_WIN.EXE @ 0x00446560, mem.c)
 * @fidelity EXACT
 */
void Mem_FatalOutOfMemory(void)
{
    Log_Printf("Out of memory, please refer to the manual!\n");
    exit(1);
}
