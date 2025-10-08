#ifndef IO_LOG_H
#define IO_LOG_H

#include <stdio.h>
#include "sim.h"

/* Abre arquivo garantindo diretórios-pais (mkdir -p). Retorna FILE* ou NULL.
 * Caminho pode conter separadores '/' e '\' (tratados para criar pastas em cascata).
 */
FILE *log_open_csv(const char *path);

/* Cabeçalho CSV: t_s,v,omega,yfx,yfy,theta */
void  log_write_header(FILE *f);

/* Escreve uma linha: t_s, v, omega, yfx, yfy, theta
 * Unidades:
 *  - t_s em segundos
 *  - v em m/s
 *  - omega em rad/s
 *  - theta em rad
 */
void  log_write_row(FILE *f, double t_s, const Input *u, const Output *y);

/* Escreve métricas em texto simples (para leitura humana).
 * section: rótulo "COM CARGA"/"SEM CARGA" (ou afim).
 * thread_name: descrição da thread.
 * period_nom_ms: período nominal (ms).
 * T_*: estatística do período observado.
 * J_*: estatística do jitter (T - T_nom).
 */
void  log_write_stats(FILE *f, const char *section,
                      const char *thread_name,
                      double period_nom_ms,
                      double T_mean_ms, double T_std_ms, double T_min_ms, double T_max_ms,
                      double J_mean_ms, double J_std_ms, double J_min_ms, double J_max_ms);

#endif /* IO_LOG_H */
