#ifndef SIM_H
#define SIM_H

#include <stddef.h>

/* Estado contínuo (discretizado por Euler no passo de simulação). */
typedef struct {
    double xc, yc, theta;
} State;

/* Entrada do sistema: v (m/s), omega (rad/s). */
typedef struct {
    double v, omega;
} Input;

/* Saída: ponto frontal do robô (yfx,yfy) e heading theta (rad). */
typedef struct {
    double yfx, yfy, theta;
} Output;

/* Diâmetro do robô (m). No enunciado, D=30 cm. */
#ifndef ROBOT_DIAMETER_M
#define ROBOT_DIAMETER_M 0.30
#endif

void sim_init(State *x);
int  sim_setup(void);
void sim_shutdown(void);

/* x_{k+1} = x_k + dt * G(x_k) * u_k, com G(x) = [[sinθ,0],[cosθ,0],[0,1]]
 * Observação: a implementação usa a convenção usual G = [[cosθ,0],[sinθ,0],[0,1]].
 */
void sim_step(State *x, const Input *u, double dt_s);

/* Saída: ponto à frente (metade do diâmetro) e heading. */
void sim_output(const State *x, Output *y);

#endif /* SIM_H */
