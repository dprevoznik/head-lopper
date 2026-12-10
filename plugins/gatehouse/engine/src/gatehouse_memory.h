#ifndef GATEHOUSE_MEMORY_H
#define GATEHOUSE_MEMORY_H
#include <stdint.h>

#define RING 128

#ifndef GATEHOUSE_STANDALONE
// The custom entry point runs its own simulation and never starts the GB Studio VM.
// Reuse the reserved VM memory so the C runtime's RAM initialization stays below the stack.
typedef struct {
    uint8_t scenery_tiles[2][320], scenery_attrs[2][320];
    uint8_t lane[RING], backdrop[RING], left_edge[RING], right_edge[RING];
    uint8_t blend_at[RING], enemy_time[RING], enemy_right[RING];
    uint8_t approach[RING], guarded_shelf[RING];
} GatehouseBuffers;

#include "vm.h"
#define gatehouse_buffers (*(GatehouseBuffers *)script_memory)
#endif
#endif
