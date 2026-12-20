//
// Created by mlazg on 02-Nov-26.
//
#include <string.h>
#include "mapping.h"

struct lcore_queue_conf lcore_queue_conf[RTE_MAX_LCORE];
uint16_t l2fwd_dst_ports[RTE_MAX_ETHPORTS];

void mapping_init(void){
  uint16_t portid, dst;
  unsigned lcore = rte_get_next_lcore(-1, 0, 1);  /* first enabled lcore */
  /*rte_get_next_lcore(i, skip_main, wrap) returns the next enabled lcore after i.
    Starting from -1 gives the first one. skip_main = 0 keeps the main lcore in the list, and wrap = 1 goes back to the first lcore after the last.
  */

  memset(lcore_queue_conf, 0, sizeof(lcore_queue_conf));  //clears the whole table to zero first, so every lcore starts with no ports.

  RTE_ETH_FOREACH_DEV(portid) {
    struct lcore_queue_conf *q = &lcore_queue_conf[lcore];
    q->rx_port_list[q->n_rx_port++] = portid;        /* stores the port at the next free position and then increases the count.
                                                        The ++ after the name uses the old value first, so the first port goes to index 0 */
    lcore = rte_get_next_lcore(lcore, 0, 1);         /* move to the next lcore, wrap around */

    dst = portid ^ 1;                                /* 0<->1, 2<->3, ... flips the lowest bit of the number: 0 becomes 1, 1 becomes 0, 2 becomes 3, 3 becomes 2. That pairs the ports.*/
    l2fwd_dst_ports[portid] = rte_eth_dev_is_valid_port(dst) ? dst : portid;
  }
}

void mapping_clear(void)
{
  for (unsigned i = 0; i < RTE_MAX_LCORE; i++)
    lcore_queue_conf[i].n_rx_port = 0;
}

void mapping_assign(unsigned lcore, uint16_t port)
{
  struct lcore_queue_conf *q = &lcore_queue_conf[lcore];
  q->rx_port_list[q->n_rx_port++] = port;
}
