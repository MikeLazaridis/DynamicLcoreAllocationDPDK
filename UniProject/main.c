#include <stdio.h>
#include <stdlib.h>
#include <rte_ethdev.h>
#include <rte_launch.h>
#include <rte_lcore.h>
#include <string.h>
#include <rte_cycles.h>
#include <inttypes.h>

#include "gen.h"
#include "sink.h"
#include "latency.h"
#include "app.h"
#include "env.h"
#include "forward.h"
#include "mapping.h"
#include "port.h"
#include "worker.h"
#include "cpu.h"

int main(int argc, char **argv) {
    uint16_t portid;          /* set by RTE_ETH_FOREACH_DEV */
    unsigned lcore_id;        /* set by RTE_LCORE_FOREACH_WORKER */

    //Start DPDK
    int used = env_init(argc, argv);
    if (used < 0) {
        fprintf(stderr, "DPDK initialisation failed\n");
        return EXIT_FAILURE;
    }
    argc -= used;
    argv += used;

    //Mode switch. DPDK stops reading the command line at the -- and leaves the rest to you, so you'd run it as ... -- --latency
    int latency_mode = 0;
    uint64_t rate = 1000000;                       /* default: 1M packets/s */
    uint64_t duration = 60;                        /* seconds; 0 = until Ctrl-C */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--latency") == 0)
            latency_mode = 1;
        else if (strcmp(argv[i], "--rate") == 0 && i + 1 < argc)
            rate = strtoull(argv[i + 1], NULL, 10);
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc)
            duration = strtoull(argv[i + 1], NULL, 10);
    }

    //Show the lcores
    env_print_lcores();

    //Create the mbuf pool
    struct rte_mempool *pool = port_pool_create();
    if (pool == NULL) {
        env_shutdown();
        return EXIT_FAILURE;
    }

    //Start every port and give TX a buffer
    RTE_ETH_FOREACH_DEV(portid) {
        if (port_init(portid, pool) < 0 || forward_init(portid) < 0) {      // "||": if either call fails, run the other one
            env_shutdown();
            return EXIT_FAILURE;
        }
    }
    port_print_details();

    //Prepare the run
    mapping_init();                      /* give each port to an lcore */
    app_install_signal_handlers();       /* Ctrl-C sets force_quit */
    app_set_stats_period(1);             /* print statistics every second */

    //Launch the workers and wait
    if (!latency_mode) {
        //Baseline: your original behaviour
        rte_eal_mp_remote_launch(worker_launch, NULL, CALL_MAIN);
        RTE_LCORE_FOREACH_WORKER(lcore_id) {
            rte_eal_wait_lcore(lcore_id);
        }
    } else {
        //Latency test: generator -> port 0 -> forwarder -> port 1 -> sink
        unsigned main_lcore = rte_get_main_lcore();
        unsigned fwd_lcore  = rte_get_next_lcore(main_lcore, 1, 0);
        unsigned sink_lcore = rte_get_next_lcore(fwd_lcore, 1, 0);

        if (rte_eth_dev_count_avail() < 2 || sink_lcore >= RTE_MAX_LCORE) {
            fprintf(stderr, "Latency test needs 2 ports and 3 lcores\n");
            env_shutdown();
            return EXIT_FAILURE;
        }

        latency_init();
        sink_init(1);
        gen_init(pool, 0, rate);
        gen_set_duration(duration);
        printf("Generator rate       : %" PRIu64 " pkt/s\n", rate);

        mapping_clear();
        mapping_assign(fwd_lcore, 0);

        uint64_t start = rte_rdtsc();                          /* NEW: start the clock */

        rte_eal_remote_launch(worker_launch, NULL, fwd_lcore);
        rte_eal_remote_launch(sink_main_loop, NULL, sink_lcore);
        gen_main_loop(NULL);

        rte_eal_wait_lcore(fwd_lcore);
        rte_eal_wait_lcore(sink_lcore);

        double seconds = (double)(rte_rdtsc() - start) / rte_get_tsc_hz();   /* NEW */

        printf("\nRun duration         : %.1f s\n", seconds);   /* NEW: replaces the old printf */
        printf("Packets sent         : %" PRIu64 "\n", gen_sent());
        printf("Refused by the ring  : %" PRIu64 "\n", gen_refused());
        printf("Received by the sink : %" PRIu64 "\n", sink_received());
        printf("Not received         : %" PRId64 "\n",
               (int64_t)(gen_sent() - sink_received()));
        printf("Throughput           : %.0f pkt/s\n", sink_received() / seconds);
        latency_report();
        cpu_report();
    }

    //Clean up
    RTE_ETH_FOREACH_DEV(portid) {
        port_close(portid);
    }
    env_shutdown();
    return EXIT_SUCCESS;
}

