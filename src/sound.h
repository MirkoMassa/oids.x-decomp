/*
 * Sound effects. Sound index i is 'snd ' resource 16200+i in OIDS.X.rsrc
 * (orig FUN_0003c9dc). Per-sound (priority, loops, max-simultaneous) comes
 * from the table at 0x5a358 (3 bytes per sound).
 */
#ifndef OIDS_SOUND_H
#define OIDS_SOUND_H

enum {
    SND_SWOOSH = 0, SND_SWISH, SND_BULLET_EXPLODE, SND_HOMEBASE_EXPLODE, SND_BONG,
    SND_LASER, SND_NOVA_BOMB, SND_EXPLODE1, SND_ENEMY_FIRING, SND_THRUSTER,
    SND_HUMM, SND_BONUS, SND_WARP1, SND_WARP2, SND_DELETE, SND_INSERT,
    SND_DISKERROR, SND_KEYSTRIKE, SND_TONE1, SND_TONE2, SND_WARP4, SND_TONE3,
    SND_TONE4, SND_TONE5, SND_WARP3, SND_SPHERE_LAUNCH, SND_TELEPORT_SHIP,
    SND_OID_PLEA, SND_EXPLODE2, SND_LASER2, SND_TELEPORT_OTHER, SND_MECHANICAL,
    SND_EXPLODE3, SND_EXPLODE4, SND_EXPLODE5,
    SND_COUNT
};

void sound_init(void);
void sound_shutdown(void);
/* Starts sound idx (orig FUN_0003d4c4(idx, 0, 1)). */
void sound_play(int idx);
/* Stops every channel currently playing idx. */
void sound_stop(int idx);
int  sound_is_playing(int idx);
void sound_set_enabled(int on);

#endif
