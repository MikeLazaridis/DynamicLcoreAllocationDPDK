//
// Created by mlazg on 29-Oct-26.
//
#include <signal.h>
#include <rte_cycles.h>
#include "app.h"

volatile bool force_quit = false;
uint64_t timer_period = 0;

/* Called by the OS when Ctrl-C (SIGINT) or a stop request (SIGTERM) arrives.
 * It only sets the flag; the polling loops see it and finish. */
static void signal_handler(int signum){
    if (signum == SIGINT || signum == SIGTERM)
        force_quit = true;
}

void app_install_signal_handlers(void){
  force_quit = false;
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);
}

/* Convert seconds into CPU cycles: cycles = seconds * cycles-per-second. */
void app_set_stats_period(unsigned seconds){
    timer_period = (uint64_t)seconds * rte_get_tsc_hz();
}
