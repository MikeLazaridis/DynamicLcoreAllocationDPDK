//
// Created by mlazg on 07-Dec-26.
//
#include <string.h>
#include <rte_cycles.h>
#include <rte_ethdev.h>
#include <rte_ether.h>
#include <rte_mbuf.h>
#include <unistd.h>
#include <rte_pause.h>
#include "gen.h"
#include "app.h"
#include "cpu.h"


static struct rte_mempool *gen_pool;
static uint16_t gen_port;
static uint64_t gen_pps;
static volatile uint64_t pkts_sent;
static volatile uint64_t pkts_refused;
static uint64_t gen_seconds;

void gen_set_duration(uint64_t seconds)
{
  gen_seconds = seconds;
}

uint64_t gen_sent(void){return pkts_sent;}
uint64_t gen_refused(void){return pkts_refused;}

void gen_init(struct rte_mempool *pool, uint16_t tx_port, uint64_t pps){
  gen_pool = pool;
  gen_port = tx_port;
  gen_pps = pps;
}

int gen_main_loop(void *arg){
  (void)arg;
  struct rte_mbuf *bufs[MAX_PKT_BURST];
  const uint64_t hz = rte_get_tsc_hz();
  const uint64_t end = gen_seconds ? rte_rdtsc() + gen_seconds * hz : 0;
  const uint64_t interval = gen_pps ? hz / gen_pps : 0;
  uint64_t next = rte_rdtsc();            /* when the next packet is due */

  struct rte_ether_addr dst = {{0x02, 0x00, 0x00, 0x00, 0x00, 0x01}};
  struct rte_ether_addr src = {{0x02, 0x00, 0x00, 0x00, 0x00, 0x02}};

  cpu_lcore_start();
  if (gen_pps == 0) {                 /* idle test: send nothing */
    while (!force_quit) {
      rte_pause();                    /* spin instead of sleeping */
      if (end && rte_rdtsc() >= end)
        force_quit = true;
    }
    cpu_lcore_stop();
    return 0;
  }
  while (!force_quit) {
    uint64_t now = rte_rdtsc();
    if (end && now >= end) {
      force_quit = true;                   /* time is up: same as Ctrl-C */
      break;
    }
    if (now < next)
      continue;                            /* not time yet: keep waiting */

    if (now > next + hz / 10)                /* fell far behind: don't burst to catch up */
      next = now;

    unsigned n = (now - next) / interval + 1;
    if (n > MAX_PKT_BURST)
      n = MAX_PKT_BURST;

    if (rte_pktmbuf_alloc_bulk(gen_pool, bufs, n) != 0)
      continue;                            /* pool empty: try again */

    for (unsigned i = 0; i < n; i++) {
      char *p = rte_pktmbuf_append(bufs[i], GEN_PKT_SIZE);
      struct rte_ether_hdr *eth = (struct rte_ether_hdr *)p;

      rte_ether_addr_copy(&dst, &eth->dst_addr);
      rte_ether_addr_copy(&src, &eth->src_addr);
      eth->ether_type = rte_cpu_to_be_16(GEN_ETHER_TYPE);

      uint64_t ts = rte_rdtsc();           /* the moment this packet is created */
      memcpy(p + GEN_TS_OFFSET, &ts, sizeof(ts));
    }

    uint16_t sent = rte_eth_tx_burst(gen_port, 0, bufs, n);
    pkts_sent += sent;
    pkts_refused += n - sent;
    for (unsigned i = sent; i < n; i++)
      rte_pktmbuf_free(bufs[i]);           /* the ring was full: give them back */

    next += (uint64_t)n * interval;
  }
  cpu_lcore_stop();
  return 0;
}

/*What each part does

The three static variables hold what gen_init was given. They're only visible inside this file, like your other modules' private data.

interval is the clock-cycle gap between two packets: hz / gen_pps. At 1 million packets per second on a 2 GHz counter, that's 2000 cycles.

next is when the next packet is due. The loop spins until rte_rdtsc() reaches it. That's intentional busy waiting, because the generator is test equipment and not what we're measuring.

The "fell behind" line stops a long stall from being followed by a huge burst that would distort the test.

n is how many packets are due right now, capped at one burst.

rte_pktmbuf_alloc_bulk takes n empty mbufs from the pool in one call. It returns 0 on success.

The inner loop gives each packet 64 bytes with rte_pktmbuf_append, then fills the Ethernet header (MAC addresses and the 0x88B5 type). rte_cpu_to_be_16 converts to network byte order.
Then rte_rdtsc() is stored at byte 14 with memcpy, which avoids alignment problems.

rte_eth_tx_burst sends them on queue 0 and returns how many were accepted. Any mbufs it refuses are freed, so they don't leak out of the pool.

next += n * interval moves the schedule forward by the packets just sent.*/
