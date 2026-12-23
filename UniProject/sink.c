//
// Created by mlazg on 15-Dec-26.
//

#include <string.h>
#include <rte_cycles.h>
#include <rte_ethdev.h>
#include <rte_ether.h>
#include <rte_mbuf.h>

#include "sink.h"
#include "gen.h"
#include "latency.h"
#include "app.h"
#include "cpu.h"

static uint16_t sink_port;
static volatile uint64_t received;

void sink_init(uint16_t rx_port)
{
    sink_port = rx_port;
}

uint64_t sink_received(void)
{
    return received;
}

int sink_main_loop(void *arg)
{
    (void)arg;
    struct rte_mbuf *bufs[MAX_PKT_BURST];
    cpu_lcore_start();
    while (!force_quit) {
        uint16_t nb = rte_eth_rx_burst(sink_port, 0, bufs, MAX_PKT_BURST);
        if (nb == 0)
            continue;

        uint64_t now = rte_rdtsc();              /* one clock reading per burst */

        for (uint16_t i = 0; i < nb; i++) {
            struct rte_mbuf *m = bufs[i];

            if (rte_pktmbuf_pkt_len(m) >= GEN_TS_OFFSET + sizeof(uint64_t)) {
                struct rte_ether_hdr *eth =
                    rte_pktmbuf_mtod(m, struct rte_ether_hdr *);

                if (eth->ether_type == rte_cpu_to_be_16(GEN_ETHER_TYPE)) {
                    uint64_t ts;
                    memcpy(&ts, (char *)eth + GEN_TS_OFFSET, sizeof(ts));
                    if (now >= ts)
                        latency_record(now - ts);
                    received++;
                }
            }
            rte_pktmbuf_free(m);
        }
    }
    cpu_lcore_stop();
    return 0;
}

/*What it does

The loop polls rte_eth_rx_burst on the sink's port and does nothing if it gets zero packets. It's busy polling on purpose, because the sink must not add delay of its own.

now is read once per burst, right after the packets arrive. Reading it per packet would only add overhead to the number you're measuring.

The checks make sure the packet is long enough to hold the stamp and carries our 0x88B5 type. Other traffic is ignored instead of being read as nonsense.

latency = now - ts, in clock cycles. latency_record stores it, and the report will convert it to microseconds.

now >= ts guards against a clock that is slightly behind on another lcore. If you ever see lots of skipped packets, the clocks on the vCPUs don't agree, and we'd have to deal with that.

rte_pktmbuf_free gives each buffer back to the pool. Without it, the pool would run dry after 8192 packets.

received counts valid packets, and sink_received() lets main.c read the total at the end.*/
