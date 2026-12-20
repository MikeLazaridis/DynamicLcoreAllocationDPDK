//
// Created by mlazg on 29-Oct-26.
//

#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>
#define MAX_PKT_BURST 32

extern volatile bool force_quit;           //extern: it is defined in another file
extern uint64_t timer_period;              //volatile: tells the compiler that this variable can change in a way the compiler can’t see

void app_install_signal_handlers(void);
void app_set_stats_period(unsigned seconds);

#endif //APP_H
