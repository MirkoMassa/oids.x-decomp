/*
 * "Datafile" containers used by OIDS.X (graphics, oidani, OIDS.dat).
 *
 * They are LHA level-0 archives whose members are all stored uncompressed
 * ("-lh0-"). Each member is named <fourcc><id as 4 hex digits>, e.g. RGBA0384.
 * (Original: Datafile::open / Datafile::readSubFile, FUN_00003cb8 / FUN_000044b8.)
 */
#ifndef OIDS_DATAFILE_H
#define OIDS_DATAFILE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char           name[16];
    const uint8_t *data;
    uint32_t       size;
} DfEntry;

typedef struct {
    uint8_t *buf;
    size_t   buf_size;
    DfEntry *entries;
    int      count;
} Datafile;

int  df_open(Datafile *df, const char *path);
void df_close(Datafile *df);
/* Finds member "<type><ID>" (e.g. type "RGBA", id 0x384). NULL if absent. */
const DfEntry *df_find(const Datafile *df, const char *type, int id);

#endif
