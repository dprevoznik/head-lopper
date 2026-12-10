#include <gb/gb.h>
#include "core.h"
#include "gatehouse_memory.h"

typedef char CheckVmBufferSize[(sizeof(GatehouseBuffers) <=
    (VM_HEAP_SIZE + VM_MAX_CONTEXTS * VM_CONTEXT_STACK_SIZE) * sizeof(uint16_t)) ? 1 : -1];

void gatehouse_run(void) BANKED;

void core_reset_hook(void) {
    core_reset();
}

void main(void) {
    gatehouse_run();
}
