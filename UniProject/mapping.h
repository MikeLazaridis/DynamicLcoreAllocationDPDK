//
// Created by mlazg on 02-Nov-26.
//

#ifndef MAPPING_H
#define MAPPING_H

#include <stdint.h>
#include <rte_ethdev.h>
#include <rte_lcore.h>

#define MAX_RX_QUEUE_PER_LCORE 16

struct lcore_queue_conf {                  /* is a record that holds the configuration of one lcore: which ports it has to poll */
	unsigned n_rx_port;                    /* how many ports it has */
	unsigned rx_port_list[MAX_RX_QUEUE_PER_LCORE];   /* which ports */
};

extern struct lcore_queue_conf lcore_queue_conf[RTE_MAX_LCORE];
extern uint16_t l2fwd_dst_ports[RTE_MAX_ETHPORTS];   /* port -> port it forwards to */

void mapping_init(void);
void mapping_clear(void);
void mapping_assign(unsigned lcore, uint16_t port);

#endif //MAPPING_H
