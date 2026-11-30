#include "lib.h"
#include "util.h"

#include <string.h>

static uint8_t  *s_buf;
static size_t    s_size;
static uint32_t *s_off;
static int       s_count;

void lib_open(const char *path)
{
    s_buf = load_file(path, &s_size);
    if (!s_buf) DIE("Cannot read %s", path);
    s_count = be16(s_buf);
    s_off = (uint32_t *)malloc(sizeof(uint32_t) * (size_t)(s_count + 1));
    s_off[0] = (uint32_t)(s_count + 1) * 2;
    for (int i = 0; i < s_count; i++) s_off[i + 1] = s_off[i] + be16(s_buf + 2 + 2 * i);
}

/* FUN_0002ef3c: RLE nibble decoder. Stored values are colour ^ 0xF. */
int lib_decode(int item, Img4 *out)
{
    if (item < 0 || item >= s_count || s_off[item + 1] > s_size) return 0;
    const uint8_t *it = s_buf + s_off[item];
    size_t len = s_off[item + 1] - s_off[item];
    if (len < 4) return 0;
    int w = be16(it), h = be16(it + 2), stride = (w + 15) & ~15;
    size_t total = (size_t)stride * (size_t)h, o = 0, p = 4;
    uint8_t *px = (uint8_t *)calloc(total + 2, 1);
#define PUT(v) do { if (o < total) px[o] = (uint8_t)((v) ^ 0xf); o++; } while (0)
    while (o < total && p < len) {
        uint8_t c = it[p++], lo = c & 0xf;
        if (!(c & 0x80)) {
            for (int k = 0; k <= (c >> 4); k++) PUT(lo);
            continue;
        }
        unsigned n;
        if (c & 0x40) { n = be16(it + p); p += 2; } else n = it[p++];
        n += 1;
        switch (c & 0x30) {
        case 0x00: while (n--) PUT(lo); break;
        case 0x10:
            if (n & 1) { PUT(lo); n--; }
            for (; n; n -= 2) { uint8_t v = it[p++]; PUT(v >> 4); PUT(v & 0xf); }
            break;
        case 0x30:
            while (n--) { if (o < total && o >= (size_t)stride) px[o] = px[o - stride]; o++; }
            PUT(lo);
            break;
        default:
            free(px);
            return 0;
        }
    }
#undef PUT
    out->w = w; out->h = h; out->stride = stride; out->px = px;
    return 1;
}

/* FUN_0003b6d8 (marker 0xfff2: colour 14 => stored value 1, image at 2x).
 * For each source row y (index y>>1), left = first marker x + 1, right =
 * last marker x - 1; a single marker makes the row empty; then halved. */
void lib_build_mask(int item, Mask *m)
{
    Img4 img;
    memset(m, 0, sizeof *m);
    if (!lib_decode(item, &img)) { m->rows = 0; return; }
    int rows = img.h & ~1, w = (img.w >> 5) * 2 * 16;
    if (w > img.stride) w = img.stride;
    m->rows = rows / 2 < 160 ? rows / 2 : 160;
#define PX(x, y) (img.px[(y) * img.stride + (x)])
    for (int y = 0; y < rows; y++) {
        int idx = y >> 1;
        if (idx >= 160) break;
        int left = 0, right = w - 1;
        for (int x = 0; x < w; x++)
            if (PX(x, y) == 1) { left = x + 1; break; }
        for (int x = w - 1; x >= 0; x--) {
            if (PX(x, y) != 1) continue;
            right = x - 1;
            PX(x, y) = 0xf;
            int lm1 = (int8_t)left - 1;
            if ((int8_t)right == lm1) {
                if (right >= 0) PX(right, y) = 0xf;
                right = -128; left = 0x7f;
            } else if ((int8_t)right < lm1) {
                if (x == 0) right = w - 1;
                else if (PX(x - 1, y) == 0xf) right = w - 1;
                else left = 0;
            } else if (lm1 >= 0) {
                PX(lm1, y) = 0xf;
            }
            break;
        }
        if ((int8_t)left != 0x7f) { left = (int8_t)left >> 1; right = (int8_t)right >> 1; }
        m->l[idx] = (int8_t)left;
        m->r[idx] = (int8_t)right;
    }
#undef PX
    for (int i = m->rows; i < 160; i++) { m->l[i] = 0x7f; m->r[i] = -128; }
    free(img.px);
}

int mask_collide(int ax, int ay, int ah, const Mask *a, int bx, int by, int bh, const Mask *b)
{
    int d = (int8_t)((uint8_t)bx - (uint8_t)(ax + 1)) + 1;
    int oa, ob, n;
    if (ay < by) {
        oa = by - ay; ob = 0;
        n = ah - oa; if (bh < n) n = bh;
    } else {
        ob = ay - by; oa = 0;
        n = bh - ob; if (ah < n) n = ah;
    }
    for (int r = 0; r < n; r++) {
        int ra = oa + r, rb = ob + r;
        if (ra >= 160 || rb >= 160) break;
        if (b->l[rb] + d <= a->r[ra] && a->l[ra] <= b->r[rb] + d) return 1;
    }
    return 0;
}
