#ifndef IGNITION_LISA_LOOKUP_PATHS_H
#define IGNITION_LISA_LOOKUP_PATHS_H

/* One original writable span at VA49C9C4. File/log also use its first field.
 * Encoded strings and original alignment, not inferred buffer capacities. */
typedef struct LisaLookupPathStrings {
    char write_mode[3]; unsigned char write_alignment;
    char extension[5]; unsigned char extension_alignment[3];
    char suffix[5]; unsigned char suffix_alignment[3];
    char directory[10]; unsigned char directory_alignment[2];
} LisaLookupPathStrings;
extern LisaLookupPathStrings g_lisaLookupPaths;
#define IGNITION_FILE_WRITE_MODE (g_lisaLookupPaths.write_mode)

#endif
