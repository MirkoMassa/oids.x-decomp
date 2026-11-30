/*
 * Sprite registry.
 *
 * The original keeps an array of 0x34-byte sprite descriptors in BSS and
 * game code refers to sprites by descriptor address (e.g. base graphics are
 * &DAT_0007094c + n*0x34). We keep the same addressing so decompiled calls
 * port one-to-one: spr_at(0x7094c, n). Groups and IDs come from the loader
 * FUN_00038300; descriptor fields from FUN_000381e0 / FUN_000379f4.
 */
#ifndef OIDS_SPRITES_H
#define OIDS_SPRITES_H

#include <stdint.h>

typedef struct {
    int      id;          /* RGBA member id in /graphics */
    int      w, h;        /* texture size in pixels */
    unsigned tex;         /* GL texture */
    float    angle;       /* +0x00 rotation (degrees) */
    uint16_t color[4];    /* +0x04 RGBA multiplier, 0xffff = 1.0 */
    int16_t  hot_x, hot_y;/* +0x0c hotspot, in pixels */
    uint8_t  alpha_test;  /* +0x20 */
    uint8_t  blend;       /* +0x21 */
    int      loaded;
} Sprite;

/* Well-known descriptor group base addresses (see sprites.c for ids). */
#define SPR_SHIP_A      0x72c08u  /* 16 ship directions, variant A (ids 1,4,..)  */
#define SPR_SHIP_B      0x728c8u  /* variant B (ids 2,5,..) */
#define SPR_SHIP_C      0x72588u  /* variant C (ids 3,6,..) */
#define SPR_TERRAIN     0x71dd0u  /* 32 terrain tiles (ids 0x38..)  */
#define SPR_BASES       0x7094cu  /* 57 ground-base frames (ids 0x7c..) */
#define SPR_TELE1       0x6db88u
#define SPR_TELE2       0x6dab8u
#define SPR_TELE3       0x6d9e8u
#define SPR_TELE4       0x6d918u

void    sprites_load(const char *graphics_path);
Sprite *spr_at(uint32_t group_addr, int index);
/* Resolves any descriptor address (group base + k*0x34). */
Sprite *spr_addr(uint32_t descriptor_addr);

#endif
