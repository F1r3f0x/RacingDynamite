/* Prepare an MSF 2 database with the identity expected immediately before LINK. */
#include <windows.h>
#include <stdio.h>

typedef int (__cdecl *PdbOpen)(const char *, const char *, unsigned long,
                               int *, char *, void **);
typedef int (__cdecl *PdbOperation)(void *);

int main(int argc, char **argv)
{
    HMODULE library;
    PdbOpen open_database;
    PdbOperation commit_database, close_database;
    unsigned long revision;

    if (argc != 2)
        return 1;
    library = LoadLibraryA(argv[1]);
    if (!library)
        return 2;
    open_database = (PdbOpen)GetProcAddress(library, "PDBOpen");
    commit_database = (PdbOperation)GetProcAddress(library, "PDBCommit");
    close_database = (PdbOperation)GetProcAddress(library, "PDBClose");
    if (!open_database || !commit_database || !close_database)
        return 3;

    /* The first writable open creates age zero. LINK performs the last open. */
    for (revision = 0; revision < PDB_LINK_AGE; ++revision) {
        int error = 0;
        char description[1024] = {0};
        void *database = NULL;
        int committed, closed;

        if (!open_database("seed.pdb", "w", PDB_SIGNATURE, &error, description, &database)) {
            fprintf(stderr, "PDBOpen at revision %lu failed (%d): %s\n",
                    revision, error, description);
            return 4;
        }
        committed = commit_database(database);
        closed = close_database(database);
        if (!committed || !closed) {
            fprintf(stderr, "PDB commit or close failed at revision %lu\n", revision);
            return 5;
        }
    }
    return 0;
}
