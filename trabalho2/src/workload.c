/* Habilita nanosleep em toolchains POSIX quando necessário */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "workload.h"
#include <stdio.h>
#include <time.h>
#include <math.h>
#ifdef _WIN32
  #include <windows.h>  /* Sleep */
#endif

/* Loop de carga: mistura FLOPs e pausas curtas para não monopolizar a CPU.
 * A pausa de ~1ms permite progresso das demais threads (evita starvation).
 * Nível de carga ajusta o tamanho do laço (kspin).
 */
static void *workload_main(void *arg) {
    Workload *w = (Workload*)arg;
    int kspin = (w->level < 1 ? 1 : w->level) * 250000; /* ~ajustável */

    while (!atomic_load_explicit(&w->stop, memory_order_relaxed)) {
        double acc = 0.0;
        for (int i = 1; i <= kspin; ++i) {
            acc += sin((double)i) * cos((double)i);
        }
        /* caminho "quente" evita otimização agressiva que removeria o laço */
        if ((acc > 1e9) && (acc < 1e9+1)) {
            printf("acc=%.3f\n", acc);
        }
        /* pausa curta para não monopolizar CPU */
#ifdef _WIN32
        Sleep(1); /* 1 ms */
#else
        struct timespec ts = { .tv_sec = 0, .tv_nsec = 1000000 }; /* 1 ms */
        nanosleep(&ts, NULL);
#endif
    }
    return NULL;
}

int workload_start(Workload *w, int level) {
    w->level = level;
    atomic_store(&w->stop, 0);
    return pthread_create(&w->thr, NULL, workload_main, w);
}

void workload_stop(Workload *w) {
    atomic_store(&w->stop, 1);
    pthread_join(w->thr, NULL);
}
