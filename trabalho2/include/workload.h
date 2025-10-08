#ifndef WORKLOAD_H
#define WORKLOAD_H

#include <stdatomic.h>
#include <pthread.h>

/* Thread simples de carga: laços de ponto flutuante + breve I/O esparsa.
 * Objetivo: injetar interferência (CPU bound) com cooperação mínima ao SO,
 * simulando cenários "COM CARGA" do laboratório.
 */
typedef struct {
    pthread_t  thr;
    atomic_int stop;
    int        level; /* 1..5 (quanto maior, mais carga) */
} Workload;

int  workload_start(Workload *w, int level);
void workload_stop (Workload *w);

#endif /* WORKLOAD_H */
