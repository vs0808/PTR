#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "timing.h"
#include <time.h>
#include <errno.h>
#include <string.h>
#include <math.h>

/* fallback: caso o ambiente não tenha CLOCK_MONOTONIC definido */
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC CLOCK_REALTIME
#endif

/* Retorna timestamp monotônico em ns (evita saltos do relógio de parede). */
uint64_t monotonic_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ns_from_timespec(&ts);
}

/* Estatística incremental de Welford: estável numericamente. */
void stats_init(Stats *s) {
    s->mean = 0.0; s->m2 = 0.0;
    s->minv = +1e300; s->maxv = -1e300;
    s->n = 0;
}

void stats_push(Stats *s, double x) {
    s->n++;
    double delta = x - s->mean;
    s->mean += delta / (double)s->n;
    double delta2 = x - s->mean;
    s->m2 += delta * delta2;
    if (x < s->minv) s->minv = x;
    if (x > s->maxv) s->maxv = x;
}

double stats_var(const Stats *s) {
    return (s->n > 1) ? (s->m2 / (double)(s->n - 1)) : 0.0;
}

double stats_std(const Stats *s) {
    double v = stats_var(s);
    return v > 0.0 ? sqrt(v) : 0.0;
}

/* Agendamento periódico baseado em tempo absoluto (TIMER_ABSTIME no Linux).
 * Vantagem: mitiga *drift* acumulado (sempre mira múltiplos do período desde o início).
 * Em plataformas sem clock_nanosleep(TIMER_ABSTIME), usa nanosleep relativo com retry.
 */
void periodic_init(Periodic *p, uint64_t period_ns) {
    p->period_ns = period_ns;
    p->next_release_ns = monotonic_ns() + period_ns;
    p->last_wakeup_ns  = 0;
    p->first = 1;
}

void periodic_wait(Periodic *p) {
#if defined(__linux__)
    struct timespec abstime = timespec_from_ns(p->next_release_ns);
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &abstime, NULL) == EINTR) {
        /* retry em caso de sinal */
    }
#else
    uint64_t now_ns = monotonic_ns();
    if (p->next_release_ns > now_ns) {
        uint64_t rel_ns = p->next_release_ns - now_ns;
        struct timespec req = timespec_from_ns(rel_ns);
        while (nanosleep(&req, &req) == -1 && errno == EINTR) {
            /* retry até completar período (reaproveita req remanescente) */
        }
    }
#endif
    uint64_t now = monotonic_ns();
    p->last_wakeup_ns = now;
    p->next_release_ns += p->period_ns;
}
