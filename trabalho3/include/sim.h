#ifndef SIM_H
#define SIM_H

#include <stddef.h>

/* Estado contínuo (discretizado por Euler no passo de simulação).
 *   xc, yc : posição do centro do robô no plano (m)
 *   theta  : heading/orientação em radianos
 */
typedef struct {
    double xc, yc, theta;
} State;

/* Entrada do sistema: v (m/s), omega (rad/s).
 *   v     : velocidade linear na direção do heading
 *   omega : velocidade angular (rad/s)
 */
typedef struct {
    double v, omega;
} Input;

/* Saída: ponto frontal do robô (yfx,yfy) e heading theta (rad).
 * O ponto frontal está a R = D/2 do centro, na direção de theta.
 */
typedef struct {
    double yfx, yfy, theta;
} Output;

/* Diâmetro do robô (m) — enunciado: D = 0.60 m => R = 0.30 m.
 * Pode ser sobrescrito em tempo de compilação, se necessário.
 */
#ifndef ROBOT_DIAMETER_M
#define ROBOT_DIAMETER_M 0.60
#endif

/* Inicializa o estado do robô na origem com heading 0. */
void sim_init(State *x);

/* Aloca e inicializa recursos internos da simulação (matrizes, etc.).
 * Retorna 0 em sucesso, -1 em caso de erro.
 */
int  sim_setup(void);

/* Libera recursos internos alocados por sim_setup(). */
void sim_shutdown(void);

/* x_{k+1} = x_k + dt * G(x_k) * u_k, com a convenção usual:
 *   G(x) = [[cosθ, 0],
 *           [sinθ, 0],
 *           [  0 , 1]]
 * Esta função implementa a integração de Euler explícita da cinemática do robô.
 */
void sim_step(State *x, const Input *u, double dt_s);

/* Saída: posição do ponto à frente (a R = D/2 do centro) e heading.
 * A partir do estado do centro (xc,yc,theta), calcula (yfx,yfy).
 */
void sim_output(const State *x, Output *y);

#endif /* SIM_H */
