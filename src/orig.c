#include "orig.h"
#include "util.h"

#include <string.h>

/* OIDS.X 10.0.4 PPC executable layout (thin Mach-O, MH_EXECUTE). */
#define ORIG_SIZE        411904u
#define ORIG_FILE_DELTA  0x1000u    /* file offset = vmaddr - 0x1000 for __TEXT/__DATA */
#define ORIG_CONST_LO    0x59c58u
#define ORIG_DATA_HI     0x5c840u   /* end of __data */

static uint8_t *s_exe;
static size_t   s_size;

char g_contents_dir[1400];
char g_galaxies_dir[1400];

uint8_t *load_file(const char *path, size_t *out_size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return NULL; }
    fclose(f);
    buf[n] = 0;
    if (out_size) *out_size = (size_t)n;
    return buf;
}

void orig_load(const char *exe_path)
{
    s_exe = load_file(exe_path, &s_size);
    if (!s_exe) DIE("Cannot read original executable: %s", exe_path);
    if (s_size != ORIG_SIZE || be32(s_exe) != 0xfeedfaceu)
        DIE("%s is not the OIDS.X 10.0.4 PowerPC executable (size %zu)", exe_path, s_size);
}

static const uint8_t *at(uint32_t addr, uint32_t len)
{
    if (addr < ORIG_CONST_LO || addr + len > ORIG_DATA_HI)
        DIE("orig: address 0x%x outside __const/__data", addr);
    return s_exe + (addr - ORIG_FILE_DELTA);
}

uint8_t  orig_u8(uint32_t a)  { return *at(a, 1); }
int16_t  orig_s16(uint32_t a) { return be16s(at(a, 2)); }
uint16_t orig_u16(uint32_t a) { return be16(at(a, 2)); }
int32_t  orig_s32(uint32_t a) { return (int32_t)be32(at(a, 4)); }

float orig_f32(uint32_t a)
{
    uint32_t u = be32(at(a, 4));
    float f;
    memcpy(&f, &u, 4);
    return f;
}

void orig_s16_array(uint32_t addr, int16_t *out, int n)
{
    for (int i = 0; i < n; i++) out[i] = orig_s16(addr + 2u * (uint32_t)i);
}
