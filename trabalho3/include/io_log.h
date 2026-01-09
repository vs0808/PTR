#ifndef IO_LOG_H
#define IO_LOG_H

#include <stdio.h>
#include "sim.h"

/* Abre um arquivo CSV para log, garantindo que diretórios pais existam.
 * Retorna ponteiro FILE* pronto para escrita (modo "w") ou NULL em erro.
 */
FILE *log_open_csv(const char *path);

/* Escreve o cabeçalho padrão de robot.csv:
 * t_s,v,omega,yfx,yfy,theta
 */
void  log_write_header(FILE *f);

/* Escreve uma linha de log da simulação do robô:
 * tempo (s), comando de entrada (u) e saída (y).
 */
void  log_write_row(FILE *f, double t_s, const Input *u, const Output *y);

/* Escreve um bloco de estatísticas (período e jitter) para uma thread:
 *  - section     : rótulo geral (e.g., "SEM CARGA", "COM CARGA")
 *  - thread_name : nome amigável da thread
 *  - period_nom_ms : período nominal em ms
 *  - T_*         : métricas do período medido
 *  - J_*         : métricas do jitter (T - T_nom)
 */
void  log_write_stats(FILE *f, const char *section,
                      const char *thread_name,
                      double period_nom_ms,
                      double T_mean_ms, double T_std_ms, double T_min_ms, double T_max_ms,
                      double J_mean_ms, double J_std_ms, double J_min_ms, double J_max_ms);

#endif /* IO_LOG_H */
