#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>
#include <time.h>

/* Converte uma struct timespec para nanossegundos (uint64_t). */
static inline uint64_t ns_from_timespec(const struct timespec *ts) {
    return (uint64_t)ts->tv_sec * 1000000000ull + (uint64_t)ts->tv_nsec;
}

/* Converte um valor em nanossegundos para struct timespec. */
static inline struct timespec timespec_from_ns(uint64_t ns) {
    struct timespec ts;
    ts.tv_sec  = (time_t)(ns / 1000000000ull);
    ts.tv_nsec = (long)(ns % 1000000000ull);
    return ts;
}

/* Retorna um timestamp monotônico em nanossegundos (CLOCK_MONOTONIC). */
uint64_t monotonic_ns(void);

/* Estrutura para cálculo incremental de estatísticas (Welford):
 *  - mean : média
 *  - m2   : soma de quadrados centrados (para variância)
 *  - minv : menor valor observado
 *  - maxv : maior valor observado
 *  - n    : quantidade de amostras
 */
typedef struct {
    double mean, m2, minv, maxv;
    uint64_t n;
} Stats;

/* Inicializa a estrutura de estatísticas. */
void   stats_init(Stats *s);
/* Adiciona uma nova amostra x e atualiza média, variância incremental, min e max. */
void   stats_push(Stats *s, double x);
/* Retorna a variância amostral. */
double stats_var(const Stats *s);
/* Retorna o desvio padrão (sqrt da variância), ou 0 se não houver amostras suficientes. */
double stats_std(const Stats *s);

/* Estrutura para controle de uma tarefa periódica:
 *  - period_ns       : período nominal em nanossegundos
 *  - next_release_ns : próximo instante absoluto de liberação
 *  - last_wakeup_ns  : instante em que último periodic_wait retornou
 *  - first           : flag interno (não usado na versão atual)
 */
typedef struct {
    uint64_t period_ns;
    uint64_t next_release_ns;
    uint64_t last_wakeup_ns;
    int      first;
} Periodic;

/* Inicializa um controlador periódico com base no período em ns. */
void periodic_init(Periodic *p, uint64_t period_ns);
/* Bloqueia a thread até o próximo instante de liberação periódica. */
void periodic_wait(Periodic *p);

#endif /* TIMING_H */
