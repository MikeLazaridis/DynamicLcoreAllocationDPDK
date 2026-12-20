//
// Created by mlazg on 18-Oct-26.
//
#include <stdio.h>
#include <rte_eal.h>
#include <rte_lcore.h>
#include "env.h"

int env_init(int argc, char **argv){
  int start = rte_eal_init(argc, argv);  // Starting DPDK
  if (start<0){return -1;}               // return -1 if it fails
  return start;                          // return number of arguments consumed
}

void env_print_lcores(void){
  unsigned int lcore;
  printf("lcore count: %u\n", rte_lcore_count());
  printf("lcore id: %u\n", rte_lcore_id());
  RTE_LCORE_FOREACH(lcore){
    printf("lcore id: %u\n", lcore);}
}

void env_shutdown(void){
  rte_eal_cleanup();
}