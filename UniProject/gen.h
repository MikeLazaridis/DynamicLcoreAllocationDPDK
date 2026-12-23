//
// Created by mlazg on 07-Dec-26.
//

#ifndef GEN_H
#define GEN_H

#include <stdint.h>
#include <rte_mempool.h>

#define GEN_PKT_SIZE 64          /* total packet length in bytes */
#define GEN_TS_OFFSET 14         /*the timestamp starts after the 14-byte Ethernet header*/
#define GEN_ETHER_TYPE 0x88B5

/*store the settings the generator needs. Call once before launching it*/
void gen_init(struct rte_mempool *pool, uint16_t tx_port, uint64_t pps);

/*The function that runs on the generator's lcores */
int gen_main_loop(void *arg);

uint64_t gen_sent(void);         /* packets the ring accepted */
uint64_t gen_refused(void);      /* packets the ring turned away */
void gen_set_duration(uint64_t seconds);   /* 0 = run until Ctrl-C */

#endif //GEN_H
