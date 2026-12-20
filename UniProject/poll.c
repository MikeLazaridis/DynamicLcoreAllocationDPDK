//
// Created by mlazg on 25-Oct-26.
//
#include <stdint.h>
#include <rte_branch_prediction.h>
#include <rte_cycles.h>
#include <rte_ethdev.h>
#include <rte_lcore.h>
#include <rte_mbuf.h>
#include <rte_prefetch.h>
#include "poll.h"
#include "app.h"
#include "forward.h"
#include "mapping.h"
#include "stats.h"
#include "worker.h"

#define US_PER_S          1000000
#define BURST_TX_DRAIN_US 100        /* flush TX buffers about every 100 us */

static void worker_main_loop(void)
{
    struct rte_mbuf *pkts_burst[MAX_PKT_BURST];                      //create an array containing pointers to DPDK's structure representing a packet buffer and its metadata.
    struct rte_mbuf *m;                                              //a pointer named m that can point to a DPDK packet buffer
    struct rte_eth_dev_tx_buffer *buffer;                            //a pointer named buffer to a DPDK transmit buffer structure
    uint64_t prev_tsc = 0, diff_tsc, cur_tsc, timer_tsc = 0;
    unsigned i, j, portid, nb_rx;
    int sent;

    const uint64_t drain_tsc = (rte_get_tsc_hz() + US_PER_S - 1) / US_PER_S * BURST_TX_DRAIN_US;      //calculates how many CPU timestamp-counter ticks correspond to a specified time interval,
                                                                                                      //which DPDK can use to decide when to flush packets waiting in a transmit buffer
    const unsigned lcore_id = rte_lcore_id();
    struct lcore_queue_conf *qconf = &lcore_queue_conf[lcore_id];                                     //structure type that holds configuration for a logical CPU core
}
