//
// Created by mlazg on 15-Dec-26.
//

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <rte_cycles.h>

#include "latency.h"

#define LAT_BUCKETS 10000          /* 1 us per bucket, up to 10 ms */

static uint64_t hist[LAT_BUCKETS + 1];   /* the last slot catches anything slower */
static uint64_t count, sum_cycles, min_cycles, max_cycles;
static uint64_t cycles_per_us;

void latency_init(void)
{
    memset(hist, 0, sizeof(hist));
    count = sum_cycles = max_cycles = 0;
    min_cycles = UINT64_MAX;
    cycles_per_us = rte_get_tsc_hz() / 1000000;
}

void latency_record(uint64_t cycles)
{
    uint64_t us = cycles / cycles_per_us;
    if (us > LAT_BUCKETS)
        us = LAT_BUCKETS;

    hist[us]++;
    count++;
    sum_cycles += cycles;
    if (cycles < min_cycles) min_cycles = cycles;
    if (cycles > max_cycles) max_cycles = cycles;
}

static uint64_t percentile(double p)
{
    uint64_t target = (uint64_t)(count * p / 100.0);
    if (target == 0)
        target = 1;

    uint64_t seen = 0;
    for (uint64_t i = 0; i <= LAT_BUCKETS; i++) {
        seen += hist[i];
        if (seen >= target)
            return i;
    }
    return LAT_BUCKETS;
}

void latency_report(void)
{
    if (count == 0) {
        printf("\nLatency: no packets measured\n");
        return;
    }

    double us_per_cycle = 1e6 / (double)rte_get_tsc_hz();

    printf("\n===== End-to-end latency =====\n");
    printf("Packets : %" PRIu64 "\n", count);
    printf("Min     : %.2f us\n", min_cycles * us_per_cycle);
    printf("Average : %.2f us\n", (double)sum_cycles / count * us_per_cycle);
    printf("p50     : %" PRIu64 " us\n", percentile(50.0));
    printf("p99     : %" PRIu64 " us\n", percentile(99.0));
    printf("Max     : %.2f us\n", max_cycles * us_per_cycle);
    printf("(p50 and p99 have 1 us resolution)\n");
}


/*What it does

hist[] is a histogram. Slot 25 counts the packets that took 25 microseconds.
You keep a count per time slot, so there's no need to store every packet's time, and a run with millions of packets uses fixed memory. The last slot catches anything slower than 10 ms.

cycles_per_us converts the sink's clock cycles to microseconds. It's worked out once in latency_init.

latency_record adds one packet to the histogram. It also keeps the sum (for the average), the minimum and the maximum, and those three are exact, not rounded to microseconds.

percentile(p) walks through the slots and counts packets until it passes p percent of the total. The slot it stops at is the answer. p99 means that 99 % of packets were at least that fast.

latency_report prints the summary. It's meant to be called at the end of the run.

Thread safety. Only the sink lcore calls latency_record, and only main calls latency_report, after all the lcores have finished. That's why there are no locks.*/