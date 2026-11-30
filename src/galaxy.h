/*
 * Galaxy files (Galaxies/<name>). Layout from FUN_000295f4 (read) and
 * FUN_000298bc (write):
 *   0x000  char name[16]
 *   0x010  char author[16]
 *   0x020  8 bytes   (galaxy flags/difficulty; see NOTES.md)
 *   0x028  u8  used[18]          one flag per planetoid slot
 *   0x03a  char pname[18][16]    planetoid names
 *   0x15a  Planetoid raw[n]      0x694 bytes each
 *   ...    u8  auth[n][4]        per-planetoid checksum (FUN_00027ed4)
 * Planetoid (0x694 bytes), unpacked by FUN_0002a8e8(-2):
 *   0x000  u8  settings[16]
 *   0x010  s16 mothership_y      (DAT_00062c32)
 *   0x012  u16 packed            (hi 6 bits / lo 10 bits, DAT_0005a224/226)
 *   0x014  64 x {s16 type, x, y, param}   ground bases
 *   0x214  128 x {s8 tileA, tileB, tileC} terrain column tiles
 *   0x394  128 x {s16 yA, yB, yC}         terrain column heights
 */
#ifndef OIDS_GALAXY_H
#define OIDS_GALAXY_H

#include <stdint.h>

#define PLANETOID_SIZE   0x694
#define MAX_PLANETOIDS   18
#define NUM_BASE_SLOTS   64
#define NUM_COLUMNS      128
#define WORLD_W          0x800     /* logical units, wraps */
#define COLUMN_W         16

typedef struct {
    int16_t type, x, y, param;
} BaseDef;

typedef struct {
    char     name[17];
    uint8_t  settings[16];
    int16_t  mothership_y;
    uint16_t packed;
    BaseDef  bases[NUM_BASE_SLOTS];
    int8_t   tile[3][NUM_COLUMNS];   /* [A=ground?,B,C] tile ids, <0 = none */
    int16_t  ty[3][NUM_COLUMNS];     /* matching y values */
    uint8_t  raw[PLANETOID_SIZE];
} Planetoid;

typedef struct {
    char      name[17];
    char      author[17];
    uint8_t   flags[8];
    int       count;
    Planetoid planetoids[MAX_PLANETOIDS];
    int       authorized;            /* checksums matched */
} Galaxy;

int  galaxy_load(Galaxy *g, const char *path);
void planetoid_checksum(const uint8_t *raw, uint8_t out[4]);

#endif
