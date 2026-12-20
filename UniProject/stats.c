//
// Created by mlazg on 02-Nov-26.
//

#include "stats.h"
#include <stdio.h>

struct port_stats_s port_stats[RTE_MAX_ETHPORTS];

void print_stats(){
  uint16_t portid;
  RTE_ETH_FOREACH_DEV(portid) {
    printf("port %u: rx %lu  tx %lu  dropped %lu\n", portid, (unsigned long)port_stats[portid].rx, (unsigned long)port_stats[portid].tx,(unsigned long)port_stats[portid].dropped);
  }
  //(unsigned long) casts a uint64_t so that %lu is the correct format on any platform
  fflush(stdout);  /* show the text now, even if output goes to a file or pipe */
}
