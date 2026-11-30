#ifndef OIDS_EXHAUST_H
#define OIDS_EXHAUST_H

#include <stdint.h>

#define EXHAUST_EMITTERS 31
#define EXHAUST_SHIP     30   /* emitter used by the player ship */

void exhaust_reset(void);
void exhaust_emit(int emitter, int32_t x, int32_t y, int32_t vx, int32_t vy);
void exhaust_tick(int emitter);
void exhaust_draw(int cam_x, int cam_y);

#endif
