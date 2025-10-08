#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "sim.h"
#include "timing.h"
#include "io_log.h"
#include "workload.h"

/* Alguns ambientes não definem M_PI em <math.h> */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ===== Configuração do experimento ===== */
#define SIM_DT_S          0.050    /* 50 ms */
#define LOG_PERIOD_S      0.030    /* 30 ms (amostragem/geração) */
#define HORIZON_S         20.0
#define OMEGA_MAG         (0.2 * M_PI)
#define V_CONST           1.0

/* ===== Compartilhamento (apenas u e y_f) ===== */
static Input  g_u       = {0};  /* inicialização estática padrão (constante) */
static Output g_y       = {0};
static pthread_mutex_t g_u_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_y_mtx = PTHREAD_MUTEX_INITIALIZER;

/* Controle de término */
static atomic_int g_stop = 0;

/* Estatísticas por thread */
typedef struct {
    Stats  T_stats;
    Stats  J_stats;
    double period_nom_ms;
} ThreadStats;

static ThreadStats g_stats_sim;
static ThreadStats g_stats_log;

/* ===== Helpers ===== */
static void stats_push_TJ(ThreadStats *ts, double T_ms) {
    stats_push(&ts->T_stats, T_ms);
    stats_push(&ts->J_stats, T_ms - ts->period_nom_ms);
}

/* ===== Thread: Simulação (50 ms) ===== */
static void *thread_sim(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(SIM_DT_S * 1e9));

    /* Estado do robô */
    State x;
    sim_init(&x);

    /* Stats */
    stats_init(&g_stats_sim.T_stats);
    stats_init(&g_stats_sim.J_stats);
    g_stats_sim.period_nom_ms = SIM_DT_S * 1e3;

    /* Tempo para cálculo de T(k) */
    uint64_t prev_wakeup = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        /* Calcula T(k) e J(k) a partir do último wakeup */
        if (prev_wakeup != 0) {
            double T_ms = (double)(p.last_wakeup_ns - prev_wakeup) / 1e6;
            stats_push_TJ(&g_stats_sim, T_ms);
        }
        prev_wakeup = p.last_wakeup_ns;

        /* Lê u corrente (curta seção crítica) */
        Input u_local;
        pthread_mutex_lock(&g_u_mtx);
        u_local = g_u;
        pthread_mutex_unlock(&g_u_mtx);

        /* Passo de simulação */
        sim_step(&x, &u_local, SIM_DT_S);

        /* Publica y_f */
        Output y_local;
        sim_output(&x, &y_local);

        pthread_mutex_lock(&g_y_mtx);
        g_y = y_local;
        pthread_mutex_unlock(&g_y_mtx);
    }
    return NULL;
}

/* ===== Thread: Geração de u(t) + LOG (30 ms) ===== */
typedef struct {
    FILE    *f_csv;
    uint64_t start_ns;  /* alta precisão */
} LogArgs;

static void *thread_log(void *arg) {
    LogArgs *la = (LogArgs*)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(LOG_PERIOD_S * 1e9));

    /* Stats */
    stats_init(&g_stats_log.T_stats);
    stats_init(&g_stats_log.J_stats);
    g_stats_log.period_nom_ms = LOG_PERIOD_S * 1e3;

    uint64_t prev_wakeup = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev_wakeup != 0) {
            double T_ms = (double)(p.last_wakeup_ns - prev_wakeup) / 1e6;
            stats_push_TJ(&g_stats_log, T_ms);
        }
        prev_wakeup = p.last_wakeup_ns;

        /* Tempo corrente desde o início do experimento */
        double t_s = (double)(p.last_wakeup_ns - la->start_ns) / 1e9;

        if (t_s >= HORIZON_S) {
            atomic_store(&g_stop, 1);
            break;
        }

        /* Gera u(t) conforme o relógio */
        Input u_local;
        u_local.v     = V_CONST;
        u_local.omega = (t_s < 10.0) ? (+OMEGA_MAG) : (-OMEGA_MAG);

        /* Publica u */
        pthread_mutex_lock(&g_u_mtx);
        g_u = u_local;
        pthread_mutex_unlock(&g_u_mtx);

        /* Amostra y_f */
        Output y_local;
        pthread_mutex_lock(&g_y_mtx);
        y_local = g_y;
        pthread_mutex_unlock(&g_y_mtx);

        /* Loga linha */
        log_write_row(la->f_csv, t_s, &u_local, &y_local);
        /* opcional: fflush(la->f_csv); */
    }
    return NULL;
}

/* ===== Programa principal =====
 * Uso: ./trabalho2 [--with-load N]  (ou make run LOAD=1..5)
 */
int main(int argc, char **argv) {
    int with_load = 0;
    int load_level = 1;

    /* Lê sinalizadores simples */
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--with-load") == 0 && i+1 < argc) {
            with_load = 1;
            load_level = atoi(argv[++i]);
            if (load_level <= 0) load_level = 1;
            if (load_level > 5)  load_level = 5;
        }
    }

    /* Setup sim (matrizes) */
    if (sim_setup() != 0) {
        fprintf(stderr, "Erro em sim_setup()\n");
        return 1;
    }

    /* Abre CSV e escreve cabeçalho */
    FILE *f_csv = log_open_csv("out/dados.csv");
    if (!f_csv) { sim_shutdown(); return 1; }
    log_write_header(f_csv);

    /* Stats serão gravadas ao final */
    FILE *f_stats = log_open_csv("out/stats.txt");
    if (!f_stats) { fclose(f_csv); sim_shutdown(); return 1; }

    /* Cria threads */
    pthread_t th_sim, th_log;
    LogArgs la = { .f_csv = f_csv, .start_ns = monotonic_ns() };

    Workload w = {0};
    if (with_load) {
        if (workload_start(&w, load_level) != 0) {
            fprintf(stderr, "WARN: não consegui iniciar a carga (seguindo sem carga)\n");
            with_load = 0;
        }
    }

    if (pthread_create(&th_sim, NULL, thread_sim, NULL) != 0) {
        fprintf(stderr, "Erro criando thread sim\n");
        if (with_load) workload_stop(&w);
        fclose(f_stats); fclose(f_csv); sim_shutdown(); return 1;
    }
    if (pthread_create(&th_log, NULL, thread_log, &la) != 0) {
        fprintf(stderr, "Erro criando thread log\n");
        atomic_store(&g_stop, 1);
        pthread_join(th_sim, NULL);
        if (with_load) workload_stop(&w);
        fclose(f_stats); fclose(f_csv); sim_shutdown(); return 1;
    }

    /* Aguarda término */
    pthread_join(th_log, NULL);     /* termina ao atingir 20 s */
    atomic_store(&g_stop, 1);
    pthread_join(th_sim, NULL);

    if (with_load) workload_stop(&w);

    /* Escreve métricas no stats.txt */
    double Tm, Ts, Tmin, Tmax, Jm, Js, Jmin, Jmax;

    Tm   = g_stats_sim.T_stats.mean;
    Ts   = stats_std(&g_stats_sim.T_stats);
    Tmin = g_stats_sim.T_stats.minv;
    Tmax = g_stats_sim.T_stats.maxv;

    Jm   = g_stats_sim.J_stats.mean;
    Js   = stats_std(&g_stats_sim.J_stats);
    Jmin = g_stats_sim.J_stats.minv;
    Jmax = g_stats_sim.J_stats.maxv;

    log_write_stats(f_stats, with_load ? "COM CARGA" : "SEM CARGA",
                    "Thread Simulação (50 ms)",
                    g_stats_sim.period_nom_ms, Tm, Ts, Tmin, Tmax, Jm, Js, Jmin, Jmax);

    Tm   = g_stats_log.T_stats.mean;
    Ts   = stats_std(&g_stats_log.T_stats);
    Tmin = g_stats_log.T_stats.minv;
    Tmax = g_stats_log.T_stats.maxv;

    Jm   = g_stats_log.J_stats.mean;
    Js   = stats_std(&g_stats_log.J_stats);
    Jmin = g_stats_log.J_stats.minv;
    Jmax = g_stats_log.J_stats.maxv;

    log_write_stats(f_stats, with_load ? "COM CARGA" : "SEM CARGA",
                    "Thread Geração/LOG (30 ms)",
                    g_stats_log.period_nom_ms, Tm, Ts, Tmin, Tmax, Jm, Js, Jmin, Jmax);

    fclose(f_stats);
    fclose(f_csv);

    sim_shutdown();
    return 0;
}
