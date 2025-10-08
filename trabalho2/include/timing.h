#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>
#include <time.h>

/* Conversões úteis (ns <-> timespec)
 * Observação: mantidas inline por desempenho e simplicidade.
 */
static inline uint64_t ns_from_timespec(const struct timespec *ts) {
    return (uint64_t)ts->tv_sec * 1000000000ull + (uint64_t)ts->tv_nsec;
}
static inline struct timespec timespec_from_ns(uint64_t ns) {
    struct timespec ts;
    ts.tv_sec  = (time_t)(ns / 1000000000ull);
    ts.tv_nsec = (long)(ns % 1000000000ull);
    return ts;
}
uint64_t monotonic_ns(void);

/* Estatística online (Welford) + min/max
 * Uso: chamar stats_init(); em seguida stats_push() para cada amostra.
 */
typedef struct {
    double mean;
    double m2;
    double minv;
    double maxv;
    uint64_t n;
} Stats;

void   stats_init(Stats *s);
void   stats_push(Stats *s, double x);
double stats_var(const Stats *s);
double stats_std(const Stats *s);

/* Controle periódico por relógio absoluto
 * - period_ns: período nominal (ns)
 * - next_release_ns: instante absoluto da próxima liberação
 * - last_wakeup_ns: instante capturado após o sleep
 */
typedef struct {
    uint64_t period_ns;
    uint64_t next_release_ns;
    uint64_t last_wakeup_ns;
    int      first;
} Periodic;

void periodic_init(Periodic *p, uint64_t period_ns);
void periodic_wait(Periodic *p);

#endif /* TIMING_H */
