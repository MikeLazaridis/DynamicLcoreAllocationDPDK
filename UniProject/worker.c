//
// Created by mlazg on 19-Nov-26.
//
#include <stdint.h>
#include <rte_branch_prediction.h>   /* unlikely() */
#include <rte_cycles.h>              /* rte_rdtsc, rte_get_tsc_hz */
#include <rte_ethdev.h>
#include <rte_lcore.h>
#include <rte_mbuf.h>
#include <rte_prefetch.h>            /* rte_prefetch0 */

#include "app.h"
#include "forward.h"
#include "mapping.h"
#include "stats.h"
#include "worker.h"
#include "cpu.h"

#define US_PER_S          1000000    /*is the number of microseconds in a second*/
#define BURST_TX_DRAIN_US 100        /* flush TX buffers about every 100 us */

static void worker_main_loop(void){
    struct rte_mbuf *pkts_burst[MAX_PKT_BURST];        //An array of 32 pointers to mbufs. rte_eth_rx_burst fills it with the packets it received
    struct rte_mbuf *m;                                //One packet (a pointer to its mbuf) while it is being handled.
    struct rte_eth_dev_tx_buffer *buffer;              //A pointer to the TX buffer of a port.
    uint64_t cur_tsc;                                  //The CPU cycle counter right now
    uint64_t timer_tsc = 0;                            //Cycles accumulated since the last stats print. It starts at 0.
    uint64_t prev_tsc = 0;                             //The cycle counter when housekeeping last ran. It starts at 0.
    uint64_t diff_tsc;                                 //cur_tsc - prev_tsc: cycles since the last housekeeping.
    unsigned i, j, portid;
    unsigned nb_rx;                                    //How many packets the last rx_burst returned (0 to 32)
    int sent;

    const uint64_t drain_tsc =
        (rte_get_tsc_hz() + US_PER_S - 1) / US_PER_S * BURST_TX_DRAIN_US;

    const unsigned lcore_id = rte_lcore_id();          //rte_lcore_id() returns the id of the lcore that is running the code right now
    struct lcore_queue_conf *qconf = &lcore_queue_conf[lcore_id];    //points to this lcore's own entry in the mapping table. So lcore 1 works on port 0 and lcore 2 on port 1, with the same code

    if (qconf->n_rx_port == 0)       /* If this lcore has no ports, it leaves at once. That’s why lcores 3 to 5 do nothing in your setup. The decision is taken once and never reconsidered */
        return;

    while (!force_quit) {                             //It runs until Ctrl-C sets the flag. force_quit is volatile, so it's re-read from memory each time

        cur_tsc = rte_rdtsc();                        //It reads the CPU's cycle counter. This is a single CPU instruction, so it's very cheap, and it's the only clock the loop uses.

        /*
         * TX burst queue drain
         */
        diff_tsc = cur_tsc - prev_tsc;
        if (unlikely(diff_tsc > drain_tsc)) {        /*This is how many cycles have passed since the last housekeeping.
                                                       If it's more than 100 µs worth, run the housekeeping. "unlikely" tells the compiler this branch is rare,
                                                       so it can optimise the common path, which skips it.*/

            for (i = 0; i < qconf->n_rx_port; i++) {                     //is the port it receives from

                portid = l2fwd_dst_ports[qconf->rx_port_list[i]];        //is the port that traffic is forwarded to
                buffer = tx_buffer[portid];                              //is the TX buffer of that destination port

                sent = rte_eth_tx_buffer_flush(portid, 0, buffer);       //sends whatever is in the buffer now, even if it isn't full, and returns the number sent
                if (sent)
                    port_stats[portid].tx += sent;

            }

            /* if timer is enabled */
            if (timer_period > 0) {

                /* advance the timer */
                timer_tsc += diff_tsc;

                /* if timer has reached its timeout */
                if (unlikely(timer_tsc >= timer_period)) {

                    /* do this only on master core */
                    if (lcore_id == rte_get_main_lcore()) {
                        print_stats();
                        /* reset the timer */
                        timer_tsc = 0;
                    }
                }
            }

            prev_tsc = cur_tsc;
        }

        /*
         * Read packet from RX queues
         */
        for (i = 0; i < qconf->n_rx_port; i++) {

            portid = qconf->rx_port_list[i];
            //key line below *_*
            nb_rx = rte_eth_rx_burst(portid, 0, pkts_burst, MAX_PKT_BURST); /*It asks queue 0 of the port for up to 32 packets, stores their pointers in pkts_burst, and returns how many it got.
                                                                              It never waits. If nothing is there, it returns 0 right away.*/

            port_stats[portid].rx += nb_rx;                                //It adds to the port's received counter. Adding 0 does nothing

            for (j = 0; j < nb_rx; j++) {
                m = pkts_burst[j];                                     //takes the packet
                rte_prefetch0(rte_pktmbuf_mtod(m, void *));           //asks the CPU to load that data into its cache now, so it's ready by the time the forwarding code reads it
                // rte_pktmbuf_mtod(m, void *) gives the address of the packet's data inside the mbuf
                l2fwd_simple_forward(m, portid);                      //adds the packet to the TX buffer of its destination port. After that, the packet belongs to DPDK, and you don't free it
            }
        }
    }
}

int worker_launch(void *arg)
{
    (void)arg;                        /* DPDK requires this parameter; unused */
    cpu_lcore_start();
    worker_main_loop();
    cpu_lcore_stop();
    return 0;
}
