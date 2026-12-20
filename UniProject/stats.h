//
// Created by mlazg on 02-Nov-26.
//

#ifndef STATS_H
#define STATS_H

#include <stdint.h>
#include <rte_ethdev.h>
#include <rte_memory.h>

struct port_stats_s{
  uint64_t rx;         //packets received
  uint64_t tx;         //packets sent
  uint64_t dropped;
} __rte_cache_aligned;
/*__rte_cache_aligned is a DPDK macro that places each struct on its own CPU cache line (usually 64 bytes).
Different cores update the counters of different ports at the same time.
If two ports’ counters shared one cache line, the cores would keep invalidating each other’s copy of it, which slows both of them down.
Aligning each struct avoids that
 */

extern struct port_stats_s port_stats[RTE_MAX_ETHPORTS];
void print_stats(void);

#endif //STATS_H
