/* main.c — lab3/lab5 (pipeline com múltiplas threads e logs completos)
 *
 * Threads & períodos:
 * - refgen (120 ms)       : gera xref,yref
 * - ref_model_x (50 ms)   : integra ymx
 * - ref_model_y (50 ms)   : integra ymy
 * - control_v (50 ms)     : calcula v(t) a partir de y, ymx, ymy, α e ref
 * - linearize_u (40 ms)   : u = L(x)^{-1} v
 * - robot (30 ms)         : sim_step; sim_output (publica x,y)
 * - ui_logger (~100 ms)   : exibe/loga; escreve stats ao final
 *
 * Política padrão: SCHED_OTHER (normal).
 * Modo RT opcional: SCHED_FIFO com prioridades configuradas (--rt).
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <unistd.h>      /* fork, execlp */
#include <sys/types.h>   /* pid_t */
#include <sys/wait.h>    /* waitpid */
#include <signal.h>      /* kill */
#include <sched.h>       /* SCHED_FIFO, sched_get_priority_* */
#include <sys/mman.h>    /* mlockall */

#include "sim.h"
#include "timing.h"
#include "io_log.h"

#include "refgen.h"
#include "ref_models.h"
#include "control.h"
#include "linearization.h"
#include "ui_logger.h"

/* ===== parâmetros e períodos ===== */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define T_REFGEN_S 0.120
#define T_MODELS_S 0.050
#define T_CTRL_S   0.050
#define T_LIN_S    0.040
#define T_ROBOT_S  0.030
#define T_UI_S     0.100
#define HORIZON_S  20.0

/* ponto frontal: R = D/2 (D definido em sim.h via ROBOT_DIAMETER_M) */
#define ROBOT_R (0.5 * ROBOT_DIAMETER_M)

/* ===== controle de término global ===== */
/* g_stop é usado por todas as threads para saber quando encerrar a simulação. */
static atomic_int g_stop = 0;

/* ===== estatísticas por thread ===== */

typedef struct {
    Stats  T_stats;
    Stats  J_stats;
    double period_nom_ms;
} ThreadStats;

/* Estruturas globais para acumular estatísticas de cada thread periódica. */
static ThreadStats g_stats_refgen, g_stats_mx, g_stats_my;
static ThreadStats g_stats_ctrl, g_stats_lin, g_stats_robot, g_stats_ui;

/* Helper para registrar uma nova amostra de período (T_ms)
 * e automaticamente atualizar o jitter (T_ms - T_nom).
 */
static inline void stats_push_TJ(ThreadStats *ts, double T_ms) {
    stats_push(&ts->T_stats, T_ms);
    stats_push(&ts->J_stats, T_ms - ts->period_nom_ms);
}

/* ===== monitores (variáveis compartilhadas) ===== */

/* 1) Referências xref,yref */
typedef struct {
    pthread_mutex_t mtx;
    double xref, yref;
} MonRef;

static MonRef g_mon_ref = { PTHREAD_MUTEX_INITIALIZER, 0.0, 0.0 };

/* 2) Modelos de referência ymx, ymy (separados p/ evitar lock duplo) */
typedef struct {
    pthread_mutex_t mtx;
    double ymx;
} MonMx;

typedef struct {
    pthread_mutex_t mtx;
    double ymy;
} MonMy;

static MonMx g_mon_mx = { PTHREAD_MUTEX_INITIALIZER, 0.0 };
static MonMy g_mon_my = { PTHREAD_MUTEX_INITIALIZER, 0.0 };

/* 3) Parâmetros α1,α2 (ajustáveis em runtime) */
typedef struct {
    pthread_mutex_t mtx;
    Alpha gains; /* {a1,a2} */
} MonParams;

static MonParams g_mon_params = { PTHREAD_MUTEX_INITIALIZER, {3.0, 3.0} };

/* 4) Saída do robô y (2D) e estado x (para linearização) */
typedef struct {
    pthread_mutex_t mtx;
    State  x;
    Output y;     /* yfx,yfy,theta */
    int    inited;
} MonRobot;

static MonRobot g_mon_robot = { PTHREAD_MUTEX_INITIALIZER, {0}, {0}, 0 };

/* 5) Sinal virtual v(t) */
typedef struct {
    pthread_mutex_t mtx;
    VVirt          v; /* {v1,v2} */
} MonCtrl;

static MonCtrl g_mon_ctrl = { PTHREAD_MUTEX_INITIALIZER, {0.0, 0.0} };

/* 6) Sinal real u(t) = {v,omega} */
typedef struct {
    pthread_mutex_t mtx;
    Input          u;
} MonLin;

static MonLin g_mon_lin = { PTHREAD_MUTEX_INITIALIZER, {0.0, 0.0} };

/* ===== marcar início global p/ logs ===== */
/* Armazena o instante inicial em ns, usado como referência temporal para os logs. */
static uint64_t g_t0_ns = 0;

/* ===== integração com stress-ng (carga externa) ===== */

/* PID do processo stress-ng iniciado pelo programa (se houver). */
static pid_t g_stress_pid = -1;

/* Inicia um processo stress-ng para gerar carga de CPU.
 * Carga é fixa em um nível "pesado":
 *  - vários workers de CPU
 *  - 100% de carga
 * A opção --timeout é ajustada próximo ao horizonte de simulação.
 * Retorna 0 em sucesso, -1 em erro.
 */
static int start_stress_ng(double horizon_s) {
    /* Configuração fixa de carga pesada. */
    const int cpu_level    = 5;   /* nível "alto" de workers */
    const int cpu_load_pct = 100; /* 100% de carga */

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork para stress-ng");
        return -1;
    }
    if (pid == 0) {
        /* Processo filho: monta argumentos e faz execlp("stress-ng", ...) */
        char cpu_workers[16];
        char cpu_load[16];
        char timeout_s[32];

        snprintf(cpu_workers, sizeof(cpu_workers), "%d", cpu_level);
        snprintf(cpu_load, sizeof(cpu_load), "%d", cpu_load_pct);

        /* Timeout um pouco maior que o horizonte (por segurança). */
        double extra = 2.0;
        snprintf(timeout_s, sizeof(timeout_s), "%.0fs", horizon_s + extra);

        execlp("stress-ng",
               "stress-ng",
               "--cpu",      cpu_workers,
               "--cpu-load", cpu_load,
               "--timeout",  timeout_s,
               (char*)NULL);

        /* Se execlp falhar, encerra o filho com código de erro. */
        _exit(127);
    }

    /* Processo pai: guarda o PID para eventual parada/espera. */
    g_stress_pid = pid;
    return 0;
}

/* Solicita parada do stress-ng, caso ainda esteja em execução.
 * Envia SIGTERM e faz waitpid, mas ignora erros se o processo já tiver terminado.
 */
static void stop_stress_ng(void) {
    if (g_stress_pid > 0) {
        (void)kill(g_stress_pid, SIGTERM);
        (void)waitpid(g_stress_pid, NULL, 0);
        g_stress_pid = -1;
    }
}

/* ===== helpers de agendamento em tempo real (SCHED_FIFO) ===== */

/* Configura uma thread para rodar em SCHED_FIFO com prioridade 'prio'. */
static int set_thread_realtime(pthread_t thr, int prio, const char *name) {
    struct sched_param sp;
    memset(&sp, 0, sizeof(sp));
    sp.sched_priority = prio;
    int ret = pthread_setschedparam(thr, SCHED_FIFO, &sp);
    if (ret != 0) {
        fprintf(stderr,
                "WARN: pthread_setschedparam(%s) falhou (ret=%d)\n",
                name, ret);
        return -1;
    }
    return 0;
}

/* ===== thread: gerador de referências (120 ms) ===== */
/* Gera xref(t), yref(t) a partir da função de referência (refgen_eval). */
static void *thread_refgen(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_REFGEN_S * 1e9));

    stats_init(&g_stats_refgen.T_stats);
    stats_init(&g_stats_refgen.J_stats);
    g_stats_refgen.period_nom_ms = T_REFGEN_S * 1e3;

    uint64_t prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_refgen,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        double t_s = (p.last_wakeup_ns - g_t0_ns) / 1e9;

        /* Atingiu o horizonte de simulação: sinaliza parada global. */
        if (t_s >= HORIZON_S) {
            atomic_store(&g_stop, 1);
            break;
        }

        Ref2 r = refgen_eval(t_s); /* xref,yref */

        /* Atualiza referência compartilhada. */
        pthread_mutex_lock(&g_mon_ref.mtx);
        g_mon_ref.xref = r.xref;
        g_mon_ref.yref = r.yref;
        pthread_mutex_unlock(&g_mon_ref.mtx);
    }
    return NULL;
}

/* ===== threads: modelos de referência (50 ms cada) ===== */

/* Thread responsável por integrar o modelo de referência no eixo X. */
static void *thread_model_x(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_MODELS_S * 1e9));

    stats_init(&g_stats_mx.T_stats);
    stats_init(&g_stats_mx.J_stats);
    g_stats_mx.period_nom_ms = T_MODELS_S * 1e3;

    double    ymx  = 0.0;
    uint64_t  prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_mx,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        double a1, xref;

        /* Lê ganho α1. */
        pthread_mutex_lock(&g_mon_params.mtx);
        a1 = g_mon_params.gains.a1;
        pthread_mutex_unlock(&g_mon_params.mtx);

        /* Lê referência xref atual. */
        pthread_mutex_lock(&g_mon_ref.mtx);
        xref = g_mon_ref.xref;
        pthread_mutex_unlock(&g_mon_ref.mtx);

        /* Integra modelo de referência de 1ª ordem no eixo X. */
        ref_models_step_x(&ymx, xref, a1, T_MODELS_S);

        /* Publica ymx no monitor correspondente. */
        pthread_mutex_lock(&g_mon_mx.mtx);
        g_mon_mx.ymx = ymx;
        pthread_mutex_unlock(&g_mon_mx.mtx);
    }
    return NULL;
}

/* Thread responsável por integrar o modelo de referência no eixo Y. */
static void *thread_model_y(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_MODELS_S * 1e9));

    stats_init(&g_stats_my.T_stats);
    stats_init(&g_stats_my.J_stats);
    g_stats_my.period_nom_ms = T_MODELS_S * 1e3;

    double    ymy  = 0.0;
    uint64_t  prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_my,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        double a2, yref;

        /* Lê ganho α2. */
        pthread_mutex_lock(&g_mon_params.mtx);
        a2 = g_mon_params.gains.a2;
        pthread_mutex_unlock(&g_mon_params.mtx);

        /* Lê referência yref atual. */
        pthread_mutex_lock(&g_mon_ref.mtx);
        yref = g_mon_ref.yref;
        pthread_mutex_unlock(&g_mon_ref.mtx);

        /* Integra modelo de referência de 1ª ordem no eixo Y. */
        ref_models_step_y(&ymy, yref, a2, T_MODELS_S);

        /* Publica ymy. */
        pthread_mutex_lock(&g_mon_my.mtx);
        g_mon_my.ymy = ymy;
        pthread_mutex_unlock(&g_mon_my.mtx);
    }
    return NULL;
}

/* ===== thread: controle v(t) (50 ms) ===== */
/* Calcula o comando virtual v(t) usando y, ymx, ymy, α e as referências. */
static void *thread_control(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_CTRL_S * 1e9));

    stats_init(&g_stats_ctrl.T_stats);
    stats_init(&g_stats_ctrl.J_stats);
    g_stats_ctrl.period_nom_ms = T_CTRL_S * 1e3;

    uint64_t prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_ctrl,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        /* snapshot de y (ponto frontal) */
        Y2 y;
        pthread_mutex_lock(&g_mon_robot.mtx);
        y.y1 = g_mon_robot.y.yfx;
        y.y2 = g_mon_robot.y.yfy;
        pthread_mutex_unlock(&g_mon_robot.mtx);

        /* ymx, ymy */
        Yref2 ym;
        pthread_mutex_lock(&g_mon_mx.mtx);
        ym.ymx = g_mon_mx.ymx;
        pthread_mutex_unlock(&g_mon_mx.mtx);

        pthread_mutex_lock(&g_mon_my.mtx);
        ym.ymy = g_mon_my.ymy;
        pthread_mutex_unlock(&g_mon_my.mtx);

        /* α1,α2 e ref (xref,yref) */
        Alpha ga;
        pthread_mutex_lock(&g_mon_params.mtx);
        ga = g_mon_params.gains;
        pthread_mutex_unlock(&g_mon_params.mtx);

        Ref2 r;
        pthread_mutex_lock(&g_mon_ref.mtx);
        r.xref = g_mon_ref.xref;
        r.yref = g_mon_ref.yref;
        pthread_mutex_unlock(&g_mon_ref.mtx);

        /* Calcula v(t) pela lei de controle. */
        VVirt v = control_compute(&y, &ym, &r, &ga);

        /* Publica v(t) no monitor de controle. */
        pthread_mutex_lock(&g_mon_ctrl.mtx);
        g_mon_ctrl.v = v;
        pthread_mutex_unlock(&g_mon_ctrl.mtx);
    }
    return NULL;
}

/* ===== thread: linearização u(t) (40 ms) ===== */
/* Converte o comando virtual v(t) em u(t) = {v, ω} usando o modelo cinemático. */
static void *thread_linearize(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_LIN_S * 1e9));

    stats_init(&g_stats_lin.T_stats);
    stats_init(&g_stats_lin.J_stats);
    g_stats_lin.period_nom_ms = T_LIN_S * 1e3;

    uint64_t prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_lin,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        /* lê θ (estado) */
        double theta;
        pthread_mutex_lock(&g_mon_robot.mtx);
        theta = g_mon_robot.x.theta;
        pthread_mutex_unlock(&g_mon_robot.mtx);

        /* e v virtual */
        VVirt v;
        pthread_mutex_lock(&g_mon_ctrl.mtx);
        v = g_mon_ctrl.v;
        pthread_mutex_unlock(&g_mon_ctrl.mtx);

        /* Aplica linearização por realimentação. */
        Input u = linearize_compute(theta, ROBOT_R, &v);

        /* Publica u(t) para a thread do robô. */
        pthread_mutex_lock(&g_mon_lin.mtx);
        g_mon_lin.u = u;
        pthread_mutex_unlock(&g_mon_lin.mtx);
    }
    return NULL;
}

/* ===== thread: robô (30 ms) ===== */
/* Integra numericamente o estado do robô e publica a saída (ponto frontal). */
static void *thread_robot(void *arg) {
    (void)arg;
    Periodic p;
    periodic_init(&p, (uint64_t)(T_ROBOT_S * 1e9));

    stats_init(&g_stats_robot.T_stats);
    stats_init(&g_stats_robot.J_stats);
    g_stats_robot.period_nom_ms = T_ROBOT_S * 1e3;

    State x;
    sim_init(&x);

    uint64_t prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_robot,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        double t_s = (p.last_wakeup_ns - g_t0_ns) / 1e9;

        /* Também verifica o horizonte e encerra a simulação se necessário. */
        if (t_s >= HORIZON_S) {
            atomic_store(&g_stop, 1);
            break;
        }

        Input u;
        pthread_mutex_lock(&g_mon_lin.mtx);
        u = g_mon_lin.u;
        pthread_mutex_unlock(&g_mon_lin.mtx);

        /* integra estado e publica saída */
        sim_step(&x, &u, T_ROBOT_S);
        Output y;
        sim_output(&x, &y);

        pthread_mutex_lock(&g_mon_robot.mtx);
        g_mon_robot.x      = x;
        g_mon_robot.y      = y;
        g_mon_robot.inited = 1;
        pthread_mutex_unlock(&g_mon_robot.mtx);
    }
    return NULL;
}

/* ===== thread: UI/Logger (~100 ms) ===== */

typedef struct {
    UiLogs logs;
} UiArgs;

/* Responsável por coletar snapshots do sistema e gravar CSVs de robô e referências. */
static void *thread_ui(void *arg) {
    UiArgs *ua = (UiArgs*)arg;

    Periodic p;
    periodic_init(&p, (uint64_t)(T_UI_S * 1e9));

    stats_init(&g_stats_ui.T_stats);
    stats_init(&g_stats_ui.J_stats);
    g_stats_ui.period_nom_ms = T_UI_S * 1e3;

    uint64_t prev = 0;

    while (!atomic_load(&g_stop)) {
        periodic_wait(&p);

        if (prev)
            stats_push_TJ(&g_stats_ui,
                          (p.last_wakeup_ns - prev) / 1e6);
        prev = p.last_wakeup_ns;

        double t = (p.last_wakeup_ns - g_t0_ns) / 1e9;

        /* snapshots p/ log (reduz lock contention) */
        Input u;
        pthread_mutex_lock(&g_mon_lin.mtx);
        u = g_mon_lin.u;
        pthread_mutex_unlock(&g_mon_lin.mtx);

        Output y;
        int    inited;
        pthread_mutex_lock(&g_mon_robot.mtx);
        y      = g_mon_robot.y;
        inited = g_mon_robot.inited;
        pthread_mutex_unlock(&g_mon_robot.mtx);

        if (!inited)
            continue; /* evita logar zeros iniciais antes do robô publicar */

        double xr, yr;
        pthread_mutex_lock(&g_mon_ref.mtx);
        xr = g_mon_ref.xref;
        yr = g_mon_ref.yref;
        pthread_mutex_unlock(&g_mon_ref.mtx);

        double ymx, ymy;
        pthread_mutex_lock(&g_mon_mx.mtx);
        ymx = g_mon_mx.ymx;
        pthread_mutex_unlock(&g_mon_mx.mtx);

        pthread_mutex_lock(&g_mon_my.mtx);
        ymy = g_mon_my.ymy;
        pthread_mutex_unlock(&g_mon_my.mtx);

        VVirt v;
        pthread_mutex_lock(&g_mon_ctrl.mtx);
        v = g_mon_ctrl.v;
        pthread_mutex_unlock(&g_mon_ctrl.mtx);

        /* robot.csv (reuso do cabeçalho de io_log.h) */
        if (ua->logs.f_robot)
            log_write_row(ua->logs.f_robot, t, &u, &y);

        /* refs.csv com ui_logger helpers */
        if (ua->logs.f_refs)
            ui_refs_write_row(ua->logs.f_refs, t,
                              xr, yr, ymx, ymy, v.v1, v.v2);
    }
    return NULL;
}

/* ===== helpers: abrir/fechar arquivos e imprimir stats ===== */

/* Abre todos os arquivos de log necessários e escreve cabeçalhos CSV. */
static int open_logs(UiLogs *L) {
    memset(L, 0, sizeof(*L));

    L->f_robot = log_open_csv("out/robot.csv");
    if (L->f_robot)
        log_write_header(L->f_robot); /* t_s,v,omega,yfx,yfy,theta */

    L->f_refs = log_open_csv("out/refs.csv");
    if (L->f_refs)
        ui_refs_write_header(L->f_refs); /* t_s,xref,yref,ymx,ymy,v1,v2 */

    L->f_stats = log_open_csv("out/stats.txt");

    return (L->f_robot && L->f_stats) ? 0 : -1;
}

/* Fecha todos os arquivos de log abertos. */
static void close_logs(UiLogs *L) {
    if (L->f_robot) fclose(L->f_robot);
    if (L->f_refs)  fclose(L->f_refs);
    if (L->f_stats) fclose(L->f_stats);
}

/* Wrapper para coletar e escrever as estatísticas de uma thread específica. */
static void write_all_stats(FILE *f, const char *section,
                            const char *name, const ThreadStats *ts) {
    double Tm   = ts->T_stats.mean;
    double Ts   = stats_std(&ts->T_stats);
    double Tmin = ts->T_stats.minv;
    double Tmax = ts->T_stats.maxv;

    double Jm   = ts->J_stats.mean;
    double Js   = stats_std(&ts->J_stats);
    double Jmin = ts->J_stats.minv;
    double Jmax = ts->J_stats.maxv;

    log_write_stats(f, section, name,
                    ts->period_nom_ms,
                    Tm, Ts, Tmin, Tmax,
                    Jm, Js, Jmin, Jmax);
}

/* ===== main ===== */

int main(int argc, char **argv) {
    /* Processa argumentos de linha de comando:
     * --with-load : ativa carga pesada via stress-ng
     * --rt        : tenta rodar as threads em SCHED_FIFO (RT)
     */
    int with_load = 0;
    int with_rt   = 0;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--with-load")) {
            with_load = 1;
        } else if (!strcmp(argv[i], "--rt")) {
            with_rt = 1;
        }
    }

    /* Inicializa recursos da simulação (matrizes, etc.). */
    if (sim_setup() != 0) {
        fprintf(stderr, "Erro em sim_setup()\n");
        return 1;
    }

    UiLogs logs;
    if (open_logs(&logs) != 0) {
        sim_shutdown();
        return 1;
    }

    /* Em modo RT, tenta bloquear páginas na memória física
     * para reduzir page faults.
     */
    if (with_rt) {
        if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
            perror("mlockall");
            fprintf(stderr,
                    "WARN: não consegui bloquear memória (mlockall) — "
                    "prosseguindo mesmo assim\n");
        }
    }

    /* Configura (opcionalmente) a carga externa via stress-ng (carga pesada fixa). */
    if (with_load) {
        if (start_stress_ng(HORIZON_S) != 0) {
            fprintf(stderr,
                    "WARN: não consegui iniciar stress-ng — seguindo sem carga\n");
            with_load = 0;
        }
    }

    /* Marca o tempo inicial global. */
    g_t0_ns = monotonic_ns();

    pthread_t th_refgen, th_mx, th_my, th_ctrl, th_lin, th_robot, th_ui;
    UiArgs ua = { .logs = logs };

    /* Cria todas as threads do pipeline (ainda com política padrão). */
    pthread_create(&th_refgen, NULL, thread_refgen, NULL);
    pthread_create(&th_mx,     NULL, thread_model_x, NULL);
    pthread_create(&th_my,     NULL, thread_model_y, NULL);
    pthread_create(&th_ctrl,   NULL, thread_control, NULL);
    pthread_create(&th_lin,    NULL, thread_linearize, NULL);
    pthread_create(&th_robot,  NULL, thread_robot, NULL);
    pthread_create(&th_ui,     NULL, thread_ui, &ua);

    /* Se modo RT foi solicitado, tenta promover as threads para SCHED_FIFO
     * com prioridades diferenciadas (robot > lin > ctrl > models > refgen > ui).
     */
    if (with_rt) {
        int prio_max = sched_get_priority_max(SCHED_FIFO);
        int prio_min = sched_get_priority_min(SCHED_FIFO);
        if (prio_max == -1 || prio_min == -1) {
            perror("sched_get_priority_*");
            fprintf(stderr,
                    "WARN: não consegui obter faixa de prioridades RT — "
                    "mantendo modo não-RT\n");
            with_rt = 0;
        } else {
            int prio_robot  = prio_max;     /* mais crítico (loop de planta) */
            int prio_lin    = prio_max - 1; /* linearização */
            int prio_ctrl   = prio_max - 2; /* controle */
            int prio_models = prio_max - 3; /* modelos de referência */
            int prio_refgen = prio_max - 4; /* gerador de referências */
            int prio_ui     = prio_min;     /* logger/UI (menos crítico) */

            /* Garante que não cai abaixo do mínimo. */
            if (prio_lin    < prio_min) prio_lin    = prio_min;
            if (prio_ctrl   < prio_min) prio_ctrl   = prio_min;
            if (prio_models < prio_min) prio_models = prio_min;
            if (prio_refgen < prio_min) prio_refgen = prio_min;

            set_thread_realtime(th_robot,  prio_robot,  "robot");
            set_thread_realtime(th_lin,    prio_lin,    "linearize");
            set_thread_realtime(th_ctrl,   prio_ctrl,   "control");
            set_thread_realtime(th_mx,     prio_models, "model_x");
            set_thread_realtime(th_my,     prio_models, "model_y");
            set_thread_realtime(th_refgen, prio_refgen, "refgen");
            set_thread_realtime(th_ui,     prio_ui,     "ui_logger");
        }
    }

    /* espera o término natural pelo horizonte (refgen/robot) */
    pthread_join(th_refgen, NULL);
    atomic_store(&g_stop, 1);
    pthread_join(th_mx,    NULL);
    pthread_join(th_my,    NULL);
    pthread_join(th_ctrl,  NULL);
    pthread_join(th_lin,   NULL);
    pthread_join(th_robot, NULL);
    pthread_join(th_ui,    NULL);

    /* Se stress-ng foi iniciado, tenta finalizá-lo/aguardá-lo. */
    if (with_load)
        stop_stress_ng();

    /* escrever estatísticas (uma por thread) */
    const char *sec;
    if (with_load && with_rt)       sec = "COM CARGA (RT)";
    else if (with_load && !with_rt) sec = "COM CARGA";
    else if (!with_load && with_rt) sec = "SEM CARGA (RT)";
    else                            sec = "SEM CARGA";

    write_all_stats(logs.f_stats, sec, "RefGen (120 ms)",       &g_stats_refgen);
    write_all_stats(logs.f_stats, sec, "Model X (50 ms)",       &g_stats_mx);
    write_all_stats(logs.f_stats, sec, "Model Y (50 ms)",       &g_stats_my);
    write_all_stats(logs.f_stats, sec, "Control v (50 ms)",     &g_stats_ctrl);
    write_all_stats(logs.f_stats, sec, "Linearize u (40 ms)",   &g_stats_lin);
    write_all_stats(logs.f_stats, sec, "Robot (30 ms)",         &g_stats_robot);
    write_all_stats(logs.f_stats, sec, "UI/Logger (~100 ms)",   &g_stats_ui);

    /* Fecha arquivos e libera recursos. */
    close_logs(&logs);
    sim_shutdown();
    return 0;
}
