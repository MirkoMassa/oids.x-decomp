/* Small shared helpers: big-endian reads, file loading, logging. */
#ifndef OIDS_UTIL_H
#define OIDS_UTIL_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static inline uint16_t be16(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static inline int16_t  be16s(const uint8_t *p) { return (int16_t)be16(p); }
static inline uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static inline uint32_t le32(const uint8_t *p) {
    return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
}

/* Reads a whole file into a malloc'd buffer. Returns NULL on failure. */
uint8_t *load_file(const char *path, size_t *out_size);

#define LOG(...)  do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#define DIE(...)  do { LOG(__VA_ARGS__); exit(1); } while (0)

/* Path of the original game's Contents directory (…/OIDS.X.app/Contents). */
extern char g_contents_dir[1400];
/* Path of the original Galaxies folder. */
extern char g_galaxies_dir[1400];

#endif
