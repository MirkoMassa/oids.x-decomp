#include "datafile.h"
#include "util.h"

#include <string.h>

int df_open(Datafile *df, const char *path)
{
    memset(df, 0, sizeof *df);
    df->buf = load_file(path, &df->buf_size);
    if (!df->buf) return 0;

    int cap = 64;
    df->entries = (DfEntry *)malloc(sizeof(DfEntry) * (size_t)cap);
    size_t o = 0;
    while (o + 22 <= df->buf_size && df->buf[o] != 0) {
        const uint8_t *h = df->buf + o;
        uint8_t  hsize  = h[0];
        uint32_t packed = le32(h + 7);
        uint32_t orig   = le32(h + 11);
        uint8_t  nlen   = h[21];
        if (memcmp(h + 2, "-lh0-", 5) != 0 || packed != orig) {
            LOG("datafile %s: unsupported member method at 0x%zx", path, o);
            break;
        }
        size_t data_off = o + 2 + hsize;
        if (data_off + packed > df->buf_size) break;

        if (df->count == cap) {
            cap *= 2;
            df->entries = (DfEntry *)realloc(df->entries, sizeof(DfEntry) * (size_t)cap);
        }
        DfEntry *e = &df->entries[df->count++];
        size_t n = nlen < sizeof e->name - 1 ? nlen : sizeof e->name - 1;
        memcpy(e->name, h + 22, n);
        e->name[n] = 0;
        e->data = df->buf + data_off;
        e->size = packed;
        o = data_off + packed;
    }
    return df->count > 0;
}

void df_close(Datafile *df)
{
    free(df->entries);
    free(df->buf);
    memset(df, 0, sizeof *df);
}

const DfEntry *df_find(const Datafile *df, const char *type, int id)
{
    char want[16];
    snprintf(want, sizeof want, "%.4s%04X", type, id & 0xffff);
    for (int i = 0; i < df->count; i++)
        if (strcmp(df->entries[i].name, want) == 0) return &df->entries[i];
    return NULL;
}
