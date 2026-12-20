//
// Created by mlazg on 19-Nov-26.
//

#include <stdio.h>
#include <rte_malloc.h>

#include "app.h"
#include "forward.h"
#include "mapping.h"
#include "stats.h"

struct rte_eth_dev_tx_buffer *tx_buffer[RTE_MAX_ETHPORTS];

int
forward_init(uint16_t portid)
{
    int ret;

    /* 1. get memory for the buffer (DPDK's own malloc, zero-filled) */
    tx_buffer[portid] = rte_zmalloc_socket("tx_buffer", RTE_ETH_TX_BUFFER_SIZE(MAX_PKT_BURST), 0, rte_eth_dev_socket_id(portid));
    if (tx_buffer[portid] == NULL) {
        fprintf(stderr, "cannot allocate TX buffer for port %u\n", portid);
        return -1;
    }

    /* 2. prepare it to hold up to MAX_PKT_BURST packets */
    rte_eth_tx_buffer_init(tx_buffer[portid], MAX_PKT_BURST);

    /* 3. packets that cannot be sent are counted in .dropped */
    ret = rte_eth_tx_buffer_set_err_callback(tx_buffer[portid], rte_eth_tx_buffer_count_callback, &port_stats[portid].dropped);
    return ret < 0 ? -1 : 0;
}

void
l2fwd_simple_forward(struct rte_mbuf *m, unsigned portid)
{
    unsigned dst_port = l2fwd_dst_ports[portid];                 /* where does it go? */
    int sent = rte_eth_tx_buffer(dst_port, 0, tx_buffer[dst_port], m);

    if (sent)                                                    /* usually 0: just buffered */
        port_stats[dst_port].tx += sent;
}
