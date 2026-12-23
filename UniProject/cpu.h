//
// Created by mlazg on 20-Dec-26.
//

#ifndef CPU_H
#define CPU_H

void cpu_lcore_start(void);   /* call at the start of an lcore's job */
void cpu_lcore_stop(void);    /* call when that job ends */
void cpu_report(void);        /* call from main at the end */

#endif //CPU_H
