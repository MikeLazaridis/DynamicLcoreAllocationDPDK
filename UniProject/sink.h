//
// Created by mlazg on 15-Dec-26.
//

#ifndef SINK_H
#define SINK_H

#include <stdint.h>

void sink_init(uint16_t rx_port);
int  sink_main_loop(void *arg);
uint64_t sink_received(void);

#endif //SINK_H
