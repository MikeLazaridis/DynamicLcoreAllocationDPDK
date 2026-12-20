//
// Created by mlazg on 18-Oct-26.
//
#include <string.h>
#include <rte_eal.h>
#include <rte_errno.h>
#include <rte_ethdev.h>
#include <rte_lcore.h>
#include <rte_mbuf.h>
#include "port.h"

#define RX_DESC 1024                                                          //A descriptor is an entry in a queue used to manage packet buffers and network operations between the NIC (Network Interface Card) and your application.
#define TX_DESC 1024                                                          //both variables are initialized to 1024, meaning the application requests 1,024 descriptors for each queue.
#define NB_MBUF 8192                                                          /*total number of packet buffers (the trays) in the pool. It’s the size of the whole stack.
                                                                              It limits how many packets can be inside your program at once*/
#define MBUF_CACHE_SIZE 128                                                   //This is the size of a small private stack that each lcore keeps for itself, on top of the shared pool


struct rte_mempool *port_pool_create(void){
  struct rte_mempool *pool = rte_pktmbuf_pool_create("mbuf_pool", NB_MBUF, MBUF_CACHE_SIZE, 0, RTE_MBUF_DEFAULT_BUF_SIZE, rte_socket_id());
  if(pool == NULL){
    printf("Failed to create mbuf pool\n");
  }
  return pool;
}

int port_init(uint16_t port_id, struct rte_mempool *pool){
  struct rte_eth_conf conf;                                                   //conf contains multiple fields related to configuring an Ethernet port
  uint16_t nb_rxd = RX_DESC, nb_txd = TX_DESC;
  int ret;
  memset(&conf, 0, sizeof(conf));                                             //set every byte of conf to 0

  ret = rte_eth_dev_configure(port_id, 1, 1, &conf);                          //configure the port with a transmit (TX), a receive (RX) queue and the settings stored in conf
  //check for configuration success
  //port_id: identifies the ethernet port, 1: num of receive queues to configure, 1: num of transmit queues to configure
  //&conf: address of Ethernet configuration structure
  if (ret < 0) {
    printf("Port configuration failed\n");
    return -1;
  }

  ret = rte_eth_dev_adjust_nb_rx_tx_desc(port_id, &nb_rxd, &nb_txd);          //adjust the number of descriptors to values supported by the selected network port and its driver.
  // port_id: identifies the ethernet port, &nb_rxd: address of the variable holding the requested number of RX descriptors
  // &nb_txd: address of the variable holding the requested number of TX descriptors
  if (ret < 0){
    printf("Descriptor adjustment failed\n");
    return -1;
  }

  ret = rte_eth_rx_queue_setup(port_id, 0, nb_rxd, rte_eth_dev_socket_id(port_id), NULL, pool);  //prepare a queue that receives incoming network packets and makes them available to your application
  // port_id: id of ethernet port, 0: the RX queue ID, nb_rxd: number of RX descriptors to configure for this queue
  // rte_eth_dev_socket_id(port_id):The NUMA socket associated with the Ethernet device, used to help allocate resources near the device
  // NULL: No custom RX queue configuration is supplied; DPDK uses the default queue configuration, pool: The memory pool from which packet buffers are obtained
  if (ret < 0) {
    fprintf(stderr, "rx queue port %u: %s\n", port_id, rte_strerror(-ret));
    return -1;
  }

  ret = rte_eth_tx_queue_setup(port_id, 0, nb_txd, rte_eth_dev_socket_id(port_id), NULL);
  if (ret < 0) {
    fprintf(stderr, "tx queue port %u: %s\n", port_id, rte_strerror(-ret));
    return -1;
  }

  ret = rte_eth_dev_start(port_id);                                 /* 5. START (the missing step) */
  if (ret < 0) {
    fprintf(stderr, "start port %u: %s\n", port_id, rte_strerror(-ret));
    return -1;
  }
  return 0;
}

void port_print_details(void){
  uint16_t port_id;
  char name[RTE_ETH_NAME_MAX_LEN];
  struct rte_ether_addr mac;

  printf("Ports available: %u\n", rte_eth_dev_count_avail());
  RTE_ETH_FOREACH_DEV(port_id){
    rte_eth_dev_get_name_by_port(port_id, name);                               /* fills name */
    rte_eth_macaddr_get(port_id, &mac);                                        /* fills mac (note the &) */
    printf("port %u: %s, MAC %02X:%02X:%02X:%02X:%02X:%02X\n", port_id, name, mac.addr_bytes[0], mac.addr_bytes[1], mac.addr_bytes[2], mac.addr_bytes[3], mac.addr_bytes[4], mac.addr_bytes[5]);
  }
}

void port_close(uint16_t port_id){
  rte_eth_dev_stop(port_id);           /* stop the port: no more RX or TX */
  rte_eth_dev_close(port_id);          /* release the port's resources */
}