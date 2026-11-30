/*
 * Access to constant tables inside the user's original OIDS.X executable.
 *
 * The port does not embed any original data. Small lookup tables (direction
 * vectors, sprite-frame offsets, ...) are read from the __const/__data
 * sections of the user's own copy of OIDS.X 10.0.4 at start-up. Addresses
 * are the original PowerPC virtual addresses, so code here can be checked
 * directly against the decompilation in re/decomp/all.c.
 */
#ifndef OIDS_ORIG_H
#define OIDS_ORIG_H

#include <stdint.h>

void     orig_load(const char *exe_path);
uint8_t  orig_u8(uint32_t addr);
int16_t  orig_s16(uint32_t addr);
uint16_t orig_u16(uint32_t addr);
int32_t  orig_s32(uint32_t addr);
float    orig_f32(uint32_t addr);

/* Reads n big-endian int16 values starting at addr into out[]. */
void orig_s16_array(uint32_t addr, int16_t *out, int n);

#endif
