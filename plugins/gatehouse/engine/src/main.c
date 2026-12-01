#include <gb/gb.h>
#include "core.h"

void gatehouse_run(void) BANKED;

void core_reset_hook(void) {
    core_reset();
}

void main(void) {
    gatehouse_run();
}
