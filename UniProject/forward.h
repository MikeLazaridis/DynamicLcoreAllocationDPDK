//
// Created by mlazg on 19-Nov-26.
//

#ifndef FORWARD_H
#define FORWARD_H

#include <stdint.h>
#include <rte_ethdev.h>
#include <rte_mbuf.h>

#include <stdint.h>
#include <rte_ethdev.h>
#include <rte_mbuf.h>

extern struct rte_eth_dev_tx_buffer *tx_buffer[RTE_MAX_ETHPORTS];

int  forward_init(uint16_t portid);                        /* 0 ok, -1 fail */
void l2fwd_simple_forward(struct rte_mbuf *m, unsigned portid);


#endif //FORWARD_H
