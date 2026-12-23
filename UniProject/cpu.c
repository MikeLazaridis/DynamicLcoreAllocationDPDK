//
// Created by mlazg on 20-Dec-26.
//

#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <rte_common.h>
#include <rte_lcore.h>

#include "cpu.h"

struct cpu_acc {
    uint64_t cpu0, wall0;        /* readings at the start */
    uint64_t cpu_ns, wall_ns;    /* results */
    int used;
} __rte_cache_aligned;

static struct cpu_acc acc[RTE_MAX_LCORE];

static uint64_t now_ns(clockid_t id)
{
    struct timespec ts;
    clock_gettime(id, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

void cpu_lcore_start(void)
{
    struct cpu_acc *a = &acc[rte_lcore_id()];
    a->cpu0  = now_ns(CLOCK_THREAD_CPUTIME_ID);   /* CPU time used by this thread */
    a->wall0 = now_ns(CLOCK_MONOTONIC);           /* real elapsed time */
    a->used  = 1;
}

void cpu_lcore_stop(void)
{
    struct cpu_acc *a = &acc[rte_lcore_id()];
    a->cpu_ns  = now_ns(CLOCK_THREAD_CPUTIME_ID) - a->cpu0;
    a->wall_ns = now_ns(CLOCK_MONOTONIC) - a->wall0;
}

void cpu_report(void)
{
    printf("\n===== CPU usage per lcore =====\n");
    for (unsigned i = 0; i < RTE_MAX_LCORE; i++) {
        if (!acc[i].used || acc[i].wall_ns == 0)
            continue;
        printf("lcore %u : %.1f %% CPU  (%.2f s busy of %.2f s)\n", i,
               100.0 * acc[i].cpu_ns / acc[i].wall_ns,
               acc[i].cpu_ns / 1e9, acc[i].wall_ns / 1e9);
    }
}

