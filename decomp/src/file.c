/* Native file wrappers; semantic module placement follows the adjacent
 * Windows loader/size/readability call graph. Original filename is unknown.
 */
#include "file.h"
#include "mem.h"
#include "geputget.h"
#include <stddef.h>
#include <string.h>

extern FileStream *fopen(const char *filename, const char *mode);
extern int fclose(FileStream *stream);
extern long ftell(FileStream *stream);
extern int fseek(FileStream *stream, long offset, int origin);
extern int fsetpos(FileStream *stream, const void *pos);
extern unsigned int fread(void *ptr, unsigned int size, unsigned int nmemb, FileStream *stream);
extern unsigned int fwrite(const void *ptr, unsigned int size, unsigned int nmemb, FileStream *stream);
extern int remove(const char *filename);
extern int rename(const char *oldname, const char *newname);

typedef char File_LongMustBe32Bits[(sizeof(long) == 4) ? 1 : -1];
typedef char File_PointerMustBe32Bits[(sizeof(void *) == 4) ? 1 : -1];

/* @original File_GetStreamSize (IGN_WIN.EXE @ 0x004575F0, inferred file.c)
 * @fidelity EXACT
 * Both seek results are ignored, including restoration after a failed tell.
 */
long File_GetStreamSize(FileStream *stream)
{
    long original_position;
    long size;

    original_position = ftell(stream);
    fseek(stream, 0L, 2);
    size = ftell(stream);
    fseek(stream, original_position, 0);
    return size;
}

/* Writable modes in the original file and sound data interval. */

extern char g_fileTextReadMode[];

/* @original File_GetSize (IGN_WIN.EXE @ 0x00457630, inferred file.c)
 * @fidelity EXACT
 * Null fopen is still passed to the size helper and fclose. No global error write.
 */
long File_GetSize(const char *filename)
{
    FileStream *stream;
    long size;

    stream = fopen(filename, g_fileTextReadMode);
    size = File_GetStreamSize(stream);
    fclose(stream);
    return size;
}

/* @original File_Delete (IGN_WIN.EXE @ 0x00457660, inferred file.c)
 * @fidelity EXACT
 * Returns 1 on success (remove returns 0), otherwise 2060.
 */
int File_Delete(const char *filename)
{
    if (remove(filename) == 0) {
        return 1;
    }
    return 2060;
}

/* @original File_Rename (IGN_WIN.EXE @ 0x00457680, original source unknown)
 * @fidelity EXACT
 * Forward both paths unchanged; map CRT zero to success, every nonzero to 2070.
 */
int File_Rename(const char *oldname, const char *newname)
{
    if (rename(oldname, newname) == 0) {
        return 1;
    }
    return 2070;
}

/* @original File_CheckReadable (IGN_WIN.EXE @ 0x004576B0, inferred file.c)
 * @fidelity EXACT
 * Uses text mode; close failure does not change the successful return.
 */
int File_CheckReadable(const char *filename)
{
    FileStream *stream;

    stream = fopen(filename, g_fileTextReadMode);
    if (stream == NULL) {
        return 2031;
    }
    fclose(stream);
    return 1;
}

/* Borrowed stack view after reserving the signed file position and saving
 * ESI/EDI. This names existing stack storage; no backing object is allocated. */
typedef struct FileReadFrame {
    unsigned long saved_edi;
    unsigned long saved_esi;
    long position_low;
    long position_high;
    unsigned long return_address;
    const char *filename;
    void *buffer;
    unsigned int size;
    long offset;
} FileReadFrame;
enum {
    FILE_READ_POSITION_LOW = offsetof(FileReadFrame, position_low),
    FILE_READ_POSITION_HIGH = offsetof(FileReadFrame, position_high),
    FILE_READ_BUFFER = offsetof(FileReadFrame, buffer),
    FILE_READ_SIZE = offsetof(FileReadFrame, size),
    FILE_READ_OFFSET = offsetof(FileReadFrame, offset),
    FILE_READ_FILENAME_ON_ENTRY = offsetof(FileReadFrame, filename) - offsetof(FileReadFrame, return_address),
    FILE_READ_POSITION_BYTES = offsetof(FileReadFrame, return_address) - offsetof(FileReadFrame, position_low),
    FILE_READ_ONE_ARG = sizeof(void *),
    FILE_READ_TWO_ARGS = 2 * sizeof(void *),
    FILE_READ_FOUR_ARGS = 4 * sizeof(void *)
};
typedef char FileReadFrameCheck0[((sizeof(FileReadFrame) == 36) && (offsetof(FileReadFrame, saved_esi) == 4) && (offsetof(FileReadFrame, position_high) == 12) && (offsetof(FileReadFrame, filename) == 20) && (offsetof(FileReadFrame, size) == 28) && (FILE_READ_FILENAME_ON_ENTRY == 4) && (FILE_READ_ONE_ARG == 4) && (FILE_READ_FOUR_ARGS == 16)) ? 1 : -1];
typedef char FileReadFrameCheck1[((offsetof(FileReadFrame, saved_edi) == 0) && (offsetof(FileReadFrame, position_low) == 8) && (offsetof(FileReadFrame, return_address) == 16) && (offsetof(FileReadFrame, buffer) == 24) && (offsetof(FileReadFrame, offset) == 32) && (FILE_READ_POSITION_BYTES == 8) && (FILE_READ_TWO_ARGS == 8)) ? 1 : -1];

/* The two binary readers share the original three-byte mode at VA47C040. */
#pragma data_seg(".MHEAD$B")
char g_fileReadMode[3] = {'r', 'b', '\0'};
#pragma data_seg()

/* @original File_LoadToMemory (IGN_WIN.EXE @ 0x004574A0, inferred file.c)
 * @fidelity EXACT
 * Uses text mode checks; allocates memory, uses fsetpos/fread, handles errors.
 */
void *File_LoadToMemory(const char *filename)
{
    FileStream *stream;
    unsigned int size;
    void *buffer;
    long position[2];
    unsigned int read_result;

    if (File_CheckReadable(filename) != 1) {
        g_fileErrorLine = 2030;
        return NULL;
    }

    size = File_GetSize(filename);
    if (size == 0) {
        g_fileErrorLine = 2040;
        return NULL;
    }

    buffer = Mem_Alloc(0, size);
    if (buffer == NULL) {
        g_fileErrorLine = 2050;
        return NULL;
    }

    stream = fopen(filename, g_fileReadMode);
    if (stream == NULL) {
        g_fileErrorLine = 2000;
        return NULL;
    }

    position[0] = 0;
    position[1] = 0;
    fsetpos(stream, position);

    read_result = fread(buffer, 1, size, stream);
    if (read_result != size) {
        g_fileErrorLine = 2010;
        return NULL;
    }

    fclose(stream);
    return buffer;
}

/* @original File_ReadAt (IGN_WIN.EXE @ 0x00457420, inferred file.c)
 * @fidelity EXACT
 * Opens in binary mode "rb", sign-extends 32-bit offset into 64-bit fsetpos
 * position, ignores fsetpos/fclose status, and leaves stream open on short read.
 * Signed 64-bit seek position and sequenced count reuse retain the native CMP
 * operands in ordinary C. See windows_file_reader_c_recovery.md for the trials.
 */
int File_ReadAt(const char *filename, void *buffer, unsigned int size, long offset)
{
    FileStream *stream;
    __int64 position;
    unsigned int count;

    stream = fopen(filename, g_fileReadMode);
    if (stream == NULL) {
        return 2000;
    }

    position = offset;
    fsetpos(stream, &position);
    count = size;
    size = fread(buffer, 1, count, stream);
    if (count != size) {
        return 2010;
    }
    fclose(stream);
    return 1;
}

extern char g_fileUpdateMode[];

/* @original File_OpenInSearchPaths (IGN_WIN.EXE @ 0x004576E0, inferred file.c)
 * @fidelity EXACT
 * Iterates NUL-string-terminated searchPaths array, concatenating *searchPaths
 * and filename into a 516-byte stack buffer, checking File_CheckReadable(filename)
 * != 0 (preserving original argument and nonzero test), and opening fullPath
 * in "rb+" mode.
 */
FileStream *File_OpenInSearchPaths(const char *filename, const char * const *searchPaths)
{
    char fullPath[516];

    if ((*searchPaths)[0] != '\0') {
        do {
            strcpy(fullPath, *searchPaths);
            strcat(fullPath, filename);
            if (File_CheckReadable(filename) != 0) {
                return fopen(fullPath, g_fileUpdateMode);
            }
            searchPaths++;
        } while ((*searchPaths)[0] != '\0');
    }

    return NULL;
}

#include "lisa_lookup_paths.h"

/* Keep this owner/definition order. Shared typed mode binding changes the pinned
 * C allocator's ESI/EDI choice after26 full-owner C trials. Preserve the existing
 * complete84-byte match with its named native frame; no added bytes or padding.
 * See windows_lisa_lookup_schedule.md. */
typedef struct FileWriterFrame {
    unsigned int saved_edi,saved_esi;
    void *return_address;
    const char *filename;
    const void *buffer;
    unsigned int size;
} FileWriterFrame;
enum {
    FW_SAVES=2*sizeof(unsigned int),FW_FILENAME=offsetof(FileWriterFrame,filename),
    FW_BUFFER=offsetof(FileWriterFrame,buffer),FW_SIZE=offsetof(FileWriterFrame,size),
    FW_ARGS1=sizeof(unsigned int),FW_ARGS2=2*sizeof(unsigned int),FW_ARGS4=4*sizeof(unsigned int)
};
typedef char FileWriterNativeLayout[(sizeof(FileWriterFrame)==24 && FW_SAVES==8 &&
    offsetof(FileWriterFrame,saved_edi)==0 && offsetof(FileWriterFrame,saved_esi)==4 &&
    offsetof(FileWriterFrame,return_address)==8 && FW_FILENAME==12 && FW_BUFFER==16 && FW_SIZE==20 &&
    FW_ARGS1==4 && FW_ARGS2==8 && FW_ARGS4==16 && sizeof(void *)==4) ? 1 : -1];

/* Keep the used count predicate inline; see the complete-owner compiler trials. */
static __inline int File_TransferComplete(unsigned int written, unsigned int requested)
{
    return written == requested;
}

/* @original File_Write (IGN_WIN.EXE @ 0x00457590, inferred file.c)
 * @fidelity EXACT
 * Binary write; 2000 on null fopen,2020 without closing on short fwrite,
 * otherwise close ignoring status and return1. An inline count predicate and
 * sequenced parameter reuse preserve the native schedule in ordinary C.
 */
int File_Write(const char *filename, const void *buffer, unsigned int size)
{
    FileStream *stream;
    unsigned int count;

    stream = fopen(filename, IGNITION_FILE_WRITE_MODE);
    if (stream == NULL) {
        return 2000;
    }
    count = size;
    size = fwrite(buffer, 1, count, stream);
    if (!File_TransferComplete(size, count)) {
        return 2020;
    }
    fclose(stream);
    return 1;
}
