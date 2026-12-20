//
// Created by mlazg on 18-Oct-26.
//

#ifndef ENV_H
#define ENV_H

/* Start DPDK. Returns how many command-line arguments it consumed, or -1 on failure. */
int env_init(int argc, char **argv);

/* Print the number of lcores, which one is the main lcore, and the id of each. */
void env_print_lcores(void);

/* Release DPDK resources. */
void env_shutdown(void);

#endif //ENV_H
