/* (Opcional) habilita APIs POSIX em toolchains que exigem feature test macro */
/* #ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif */

#include "io_log.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
  #include <direct.h>   /* _mkdir */
#endif

/* mkdir -p para os diretórios-pais de `path` (portável, sem strdup/dirname)
 * Estratégia: duplica path em buffer mutável, varre separadores e cria prefixos.
 * Robustez: ignora EEXIST (diretório já existe).
 */
static int ensure_parent_dir(const char *path) {
    if (!path || !*path) return -1;

    size_t len = strlen(path);
    /* Copiamos para um buffer mutável */
    char *buf = (char*)malloc(len + 1);
    if (!buf) return -1;
    memcpy(buf, path, len + 1);

    /* Encontra último separador para isolar a parte de diretórios */
    char *last_sep = NULL;
    for (char *p = buf; *p; ++p) {
        if (*p == '/' || *p == '\\') last_sep = p;
    }
    if (!last_sep) { free(buf); return 0; } /* não há diretório-pai */

    *last_sep = '\0'; /* buf agora contém apenas a parte de diretórios */
    if (buf[0] == '\0') { free(buf); return 0; }

    /* Cria recursivamente cada componente:
       Percorremos buf e, a cada separador, criamos o prefixo até ali. */
    for (char *p = buf; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char saved = *p;
            *p = '\0';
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
    /* Cria o diretório completo também */
#ifdef _WIN32
    (void)_mkdir(buf);
#else
    if (mkdir(buf, 0775) != 0 && errno != EEXIST) { free(buf); return -1; }
#endif

    free(buf);
    return 0;
}

FILE *log_open_csv(const char *path) {
    if (ensure_parent_dir(path) != 0) {
        fprintf(stderr, "WARN: não consegui criar diretórios de '%s': %s\n",
                path, strerror(errno));
    }
    FILE *f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "ERRO: não consegui abrir '%s' para escrita: %s\n",
                path, strerror(errno));
    }
    return f;
}

void log_write_header(FILE *f) {
    if (!f) return;
    fprintf(f, "t_s,v,omega,yfx,yfy,theta\n");
}

void log_write_row(FILE *f, double t_s, const Input *u, const Output *y) {
    if (!f || !u || !y) return;
    fprintf(f, "%.6f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            t_s, u->v, u->omega, y->yfx, y->yfy, y->theta);
}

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
