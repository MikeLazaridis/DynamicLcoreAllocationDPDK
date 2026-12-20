//
// Created by mlazg on 15-Dec-26.
//

#ifndef LATENCY_H
#define LATENCY_H

#include <stdint.h>

void latency_init(void);
void latency_record(uint64_t cycles);
void latency_report(void);

#endif //LATENCY_H
