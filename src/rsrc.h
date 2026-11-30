/* Classic Mac OS resource-fork reader (OIDS.X.rsrc is a flattened fork). */
#ifndef OIDS_RSRC_H
#define OIDS_RSRC_H

#include <stdint.h>

typedef struct {
    char           type[5];
    int16_t        id;
    char           name[64];
    const uint8_t *data;
    uint32_t       size;
} Resource;

int             rsrc_open(const char *path);
const Resource *rsrc_get(const char *type, int id);
int             rsrc_count(void);
const Resource *rsrc_at(int index);

#endif
