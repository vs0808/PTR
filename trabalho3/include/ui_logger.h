#ifndef UI_LOGGER_H
#define UI_LOGGER_H

#include <stdio.h>
#include "sim.h"

/* Estrutura que agrega os arquivos de log utilizados pela UI/Logger:
 *  - f_robot : CSV com dados do robô (robot.csv)
 *  - f_refs  : CSV com referências e sinais virtuais (refs.csv)
 *  - f_stats : arquivo texto com estatísticas de período/jitter (stats.txt)
 */
typedef struct {
    FILE *f_robot;  /* out/robot.csv : usa cabeçalho do io_log.h */
    FILE *f_refs;   /* out/refs.csv  : cabeçalho/linhas abaixo  */
    FILE *f_stats;  /* out/stats.txt : métricas de T e jitter   */
} UiLogs;

/* Escreve o cabeçalho do arquivo de referências (refs.csv). */
static inline void ui_refs_write_header(FILE *f) {
    if (f) fprintf(f, "t_s,xref,yref,ymx,ymy,v1,v2\n");
}

/* Escreve uma linha de refs.csv com:
 *  - t_s   : tempo em segundos
 *  - xref,yref : referências no plano
 *  - ymx,ymy   : saídas dos modelos de referência
 *  - v1,v2     : componentes do comando virtual v(t)
 */
static inline void ui_refs_write_row(FILE *f,
                                     double t_s,
                                     double xref, double yref,
                                     double ymx,  double ymy,
                                     double v1,   double v2) {
    if (!f) return;
    fprintf(f, "%.6f,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f\n",
            t_s, xref, yref, ymx, ymy, v1, v2);
}

#endif /* UI_LOGGER_H */
