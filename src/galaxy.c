#include "galaxy.h"
#include "util.h"

#include <string.h>

/* FUN_00027ed4: xor/sum of even and odd bytes, iterating from the end of
 * the 0x694-byte record towards index 0 (the counter counts down). */
void planetoid_checksum(const uint8_t *p, uint8_t out[4])
{
    uint8_t x_even = 0, s_even = 0, x_odd = 0, s_odd = 0;
    unsigned k = PLANETOID_SIZE;
    for (int i = 0; i < PLANETOID_SIZE; i++) {
        k--;
        if ((k & 1) == 0) { x_even ^= p[i]; s_even += p[i]; }
        else              { x_odd  ^= p[i]; s_odd  += p[i]; }
    }
    out[0] = x_even; out[1] = s_even; out[2] = x_odd; out[3] = s_odd;
}

static void copy_cstr(char *dst, const uint8_t *src, int n)
{
    memcpy(dst, src, (size_t)n);
    dst[n] = 0;
}

static void unpack_planetoid(Planetoid *p, const uint8_t *r)
{
    memcpy(p->raw, r, PLANETOID_SIZE);
    memcpy(p->settings, r, 16);
    p->mothership_y = be16s(r + 0x10);
    p->packed = be16(r + 0x12);
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        const uint8_t *b = r + 0x14 + 8 * i;
        p->bases[i].type = be16s(b);
        p->bases[i].x = be16s(b + 2);
        p->bases[i].y = be16s(b + 4);
        p->bases[i].param = be16s(b + 6);
    }
    for (int c = 0; c < NUM_COLUMNS; c++)
        for (int l = 0; l < 3; l++) {
            p->tile[l][c] = (int8_t)r[0x214 + 3 * c + l];
            p->ty[l][c] = be16s(r + 0x394 + 6 * c + 2 * l);
        }
}

int galaxy_load(Galaxy *g, const char *path)
{
    size_t n;
    uint8_t *b = load_file(path, &n);
    memset(g, 0, sizeof *g);
    if (!b || n < 0x15a) { free(b); return 0; }

    copy_cstr(g->name, b, 16);
    copy_cstr(g->author, b + 0x10, 16);
    memcpy(g->flags, b + 0x20, 8);
    /* Planetoid count = run of leading 0x01 flags (FUN_00022d94). */
    while (g->count < MAX_PLANETOIDS && b[0x28 + g->count] == 1) g->count++;
    if (n < 0x15a + (size_t)g->count * (PLANETOID_SIZE + 4)) { free(b); return 0; }

    g->authorized = 1;
    for (int i = 0; i < g->count; i++) {
        const uint8_t *r = b + 0x15a + (size_t)i * PLANETOID_SIZE;
        Planetoid *p = &g->planetoids[i];
        unpack_planetoid(p, r);
        copy_cstr(p->name, b + 0x3a + 16 * i, 16);
        uint8_t ck[4];
        planetoid_checksum(r, ck);
        if (memcmp(ck, b + 0x15a + (size_t)g->count * PLANETOID_SIZE + 4 * i, 4) != 0)
            g->authorized = 0;
    }
    free(b);
    return 1;
}
