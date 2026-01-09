#include "io_log.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
  #include <direct.h>
#endif

// Garante que o diretório pai do arquivo exista, criando subdiretórios se necessário.
// Suporta separadores '/' e '\' para funcionar tanto em Unix quanto em Windows.
static int ensure_parent_dir(const char *path) {
    if (!path || !*path) return -1;

    size_t len = strlen(path);
    char *buf = (char*)malloc(len + 1);
    if (!buf) return -1;
    memcpy(buf, path, len + 1);

    // Localiza o último separador de diretório.
    char *last_sep = NULL;
    for (char *p = buf; *p; ++p) if (*p == '/' || *p == '\\') last_sep = p;
    if (!last_sep) { free(buf); return 0; }

    *last_sep = '\0';
    if (buf[0] == '\0') { free(buf); return 0; }

    // Percorre e cria cada nível de diretório encontrado.
    for (char *p = buf; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char saved = *p; *p = '\0';
            if (buf[0] != '\0') {
#ifdef _WIN32
                (void)_mkdir(buf);
#else
                if (mkdir(buf, 0775) != 0 && errno != EEXIST) { free(buf); return -1; }
#endif
            }
            *p = saved;
        }
    }
#ifdef _WIN32
    (void)_mkdir(buf);
#else
    if (mkdir(buf, 0775) != 0 && errno != EEXIST) { free(buf); return -1; }
#endif
    free(buf);
    return 0;
}

// Abre um arquivo CSV para escrita, garantindo que o diretório exista.
// Em caso de erro, imprime mensagens em stderr.
FILE *log_open_csv(const char *path) {
    if (ensure_parent_dir(path) != 0) {
        fprintf(stderr, "WARN: não consegui criar diretórios de '%s': %s\n",
                path, strerror(errno));
    }
    FILE *f = fopen(path, "w");
    if (!f) fprintf(stderr, "ERRO: não consegui abrir '%s': %s\n", path, strerror(errno));
    return f;
}

// Escreve o cabeçalho padrão para o arquivo robot.csv.
void log_write_header(FILE *f) {
    if (!f) return;
    fprintf(f, "t_s,v,omega,yfx,yfy,theta\n");
}

// Escreve uma linha de dados de simulação do robô (tempo, entrada e saída).
void log_write_row(FILE *f, double t_s, const Input *u, const Output *y) {
    if (!f || !u || !y) return;
    fprintf(f, "%.6f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            t_s, u->v, u->omega, y->yfx, y->yfy, y->theta);
}

// Escreve um bloco de estatísticas de tempo (período e jitter) por thread.
void log_write_stats(FILE *f, const char *section,
                     const char *thread_name,
                     double period_nom_ms,
                     double T_mean_ms, double T_std_ms, double T_min_ms, double T_max_ms,
                     double J_mean_ms, double J_std_ms, double J_min_ms, double J_max_ms) {
    if (!f) return;
    fprintf(f,
        "[%s] %s\n"
        "  T_nom (ms):    %.3f\n"
        "  T mean (ms):   %.6f | std: %.6f | min: %.6f | max: %.6f\n"
        "  J mean (ms):   %.6f | std: %.6f | min: %.6f | max: %.6f\n\n",
        section, thread_name,
        period_nom_ms,
        T_mean_ms, T_std_ms, T_min_ms, T_max_ms,
        J_mean_ms, J_std_ms, J_min_ms, J_max_ms);
}
