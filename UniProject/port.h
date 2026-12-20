//
// Created by mlazg on 18-Oct-26.
//
#ifndef PORT_H
#define PORT_H
#include <stdint.h>
#include <rte_mempool.h>

struct rte_mempool *port_pool_create(void);                //takes nothing and returns a pointer to a pool of packet buffers
int port_init(uint16_t port_id, struct rte_mempool *pool); //0 ok. -1 fail
void port_print_details(void);                             //port count. each port's id, name and MAC
void port_close(uint16_t port_id);

#endif //PORT_H
