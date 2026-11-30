/*
 * Ground bases (64 slots per planetoid).
 * Original runtime arrays (indexed by slot):
 *   type   DAT_00061078   x DAT_00060f78   y DAT_00060ef8
 *   frame  DAT_00060cf8   state DAT_00060e78   hp/count DAT_00060d78
 *   flag   DAT_00060df8   param DAT_00060c78
 * Drawing: FUN_0002db78. Sprite = SPR_BASES[frame_start[type] + frame],
 * frame_start = table at 0x5a548. Types 19..22 are teleporters animated
 * with sequence 0x5b3b0.
 */
#ifndef OIDS_BASES_H
#define OIDS_BASES_H

#include "galaxy.h"

typedef struct {
    int16_t type, x, y, param;
    int16_t frame, state, hp, flag;
} Base;

extern Base g_bases[NUM_BASE_SLOTS];

void bases_init(void);
void bases_load(const Planetoid *p);
void bases_draw(int cam_x, int cam_y, int view_w, int anim_tick);

#endif
