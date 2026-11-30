#include "rsrc.h"
#include "util.h"

#include <string.h>

static uint8_t  *s_buf;
static size_t    s_size;
static Resource *s_res;
static int       s_count;

int rsrc_open(const char *path)
{
    s_buf = load_file(path, &s_size);
    if (!s_buf || s_size < 16) return 0;

    uint32_t data_off = be32(s_buf + 0), map_off = be32(s_buf + 4);
    const uint8_t *map = s_buf + map_off;
    uint16_t tl_off = be16(map + 24), nl_off = be16(map + 26);
    const uint8_t *tl = map + tl_off;
    int ntypes = be16(tl) + 1;

    int total = 0;
    for (int i = 0; i < ntypes; i++) total += be16(tl + 2 + 8 * i + 4) + 1;
    s_res = (Resource *)calloc((size_t)total, sizeof(Resource));

    for (int i = 0; i < ntypes; i++) {
        const uint8_t *t = tl + 2 + 8 * i;
        int n = be16(t + 4) + 1;
        const uint8_t *ref = tl + be16(t + 6);
        for (int j = 0; j < n; j++, ref += 12) {
            Resource *r = &s_res[s_count++];
            memcpy(r->type, t, 4);
            r->id = be16s(ref);
            int16_t name_off = be16s(ref + 2);
            uint32_t off = be32(ref + 4) & 0xffffff;
            const uint8_t *d = s_buf + data_off + off;
            r->size = be32(d);
            r->data = d + 4;
            if (name_off != -1) {
                const uint8_t *nm = map + nl_off + name_off;
                int len = nm[0] < 63 ? nm[0] : 63;
                memcpy(r->name, nm + 1, (size_t)len);
            }
        }
    }
    return 1;
}

const Resource *rsrc_get(const char *type, int id)
{
    for (int i = 0; i < s_count; i++)
        if (s_res[i].id == id && memcmp(s_res[i].type, type, 4) == 0) return &s_res[i];
    return NULL;
}

int rsrc_count(void) { return s_count; }
const Resource *rsrc_at(int i) { return (i >= 0 && i < s_count) ? &s_res[i] : NULL; }
