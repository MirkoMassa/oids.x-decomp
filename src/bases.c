#include "bases.h"
#include "gfx.h"
#include "orig.h"
#include "sprites.h"
#include "objects.h"

#include <string.h>

Base g_bases[NUM_BASE_SLOTS];

static int16_t s_frame_start[24];   /* 0x5a548 */
static int16_t s_tele_seq[8];       /* 0x5b3b0 */

void bases_init(void)
{
    orig_s16_array(0x5a548, s_frame_start, 24);
    orig_s16_array(0x5b3b0, s_tele_seq, 8);
}

void bases_load(const Planetoid *p)
{
    memset(g_bases, 0, sizeof g_bases);
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        g_bases[i].type = p->bases[i].type;
        g_bases[i].x = p->bases[i].x;
        g_bases[i].y = p->bases[i].y;
        g_bases[i].param = 0;   /* FUN_0002d920 clears it */
    }
}

void bases_draw(int cam_x, int cam_y, int view_w, int anim_tick)
{
    /* DAT_00062b74 = cam_x - 0x40: bases are culled with a 64-unit margin. */
    int cam_m = (cam_x - 0x40) & 0x7ff;
    for (int i = 0; i < NUM_BASE_SLOTS; i++) {
        const Base *b = &g_bases[i];
        if (b->type < 0) continue;
        int sx = ((b->x - cam_m) & 0x7ff) - 0x40;
        if (sx >= view_w && b->state == 0) continue;
        int sy = b->y - cam_y;
        if (base_draw_explosion(i, cam_x, cam_y)) continue;
        if (b->type == 15 && b->flag == 0) continue;   /* shield generator: visible only when hit */
        Sprite *s;
        switch (b->type) {
        case 19: s = spr_at(SPR_TELE1, s_tele_seq[anim_tick % 6]); break;
        case 20: s = spr_at(SPR_TELE2, s_tele_seq[(anim_tick + 1) % 6]); break;
        case 21: s = spr_at(SPR_TELE3, s_tele_seq[(anim_tick + 2) % 6]); break;
        case 22: s = spr_at(SPR_TELE4, s_tele_seq[(anim_tick + 3) % 6]); break;
        default:
            if (b->type > 23) continue;
            s = spr_at(SPR_BASES, s_frame_start[b->type] + b->frame);
        }
        spr_draw(s, sx, sy);
    }
}
