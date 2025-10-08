#include "sim.h"
#include "matrix.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Matrizes pré-alocadas (mantidas para evolução futura do projeto)
 * Nota: a etapa atual não requer multiplicação matricial geral; mantemos a estrutura
 * para extensões futuras (controladores, modelos alternativos etc.).
 */
static Matrix *G    = NULL; /* 3x2 */
static Matrix *uvec = NULL; /* 2x1 */
static Matrix *dx   = NULL; /* 3x1 */

void sim_init(State *x) {
    if (!x) return;
    x->xc = 0.0;
    x->yc = 0.0;
    x->theta = 0.0;
}

int sim_setup(void) {
    G    = mat_create(3, 2);
    uvec = mat_create(2, 1);
    dx   = mat_create(3, 1);
    if (!G || !uvec || !dx) {
        mat_free(G);    G = NULL;
        mat_free(uvec); uvec = NULL;
        mat_free(dx);   dx = NULL;
        return -1;
    }
    return 0;
}

void sim_shutdown(void) {
    mat_free(G);    G = NULL;
    mat_free(uvec); uvec = NULL;
    mat_free(dx);   dx = NULL;
}

/* Integração explícita de Euler.
 * Pré-condições: x,u != NULL; sim_setup() já chamado.
 * Normalização de ângulo para [-pi,pi] para evitar crescimento não limitado.
 */
void sim_step(State *x, const Input *u, double dt_s) {
    if (!x || !u || !G || !uvec || !dx) return;

    const double s = sin(x->theta);
    const double c = cos(x->theta);

    /* Convenção padrão: G(x) = [[cosθ, 0],
     *                           [sinθ, 0],
     *                           [  0 , 1]]
     * Embora G/u/dx sejam guardados em matrizes para futura extensão, nesta etapa
     * computamos dx diretamente por eficiência (sem alocar temporários).
     */
    mat_set(G, 0, 0, c);  mat_set(G, 0, 1, 0.0);
    mat_set(G, 1, 0, s);  mat_set(G, 1, 1, 0.0);
    mat_set(G, 2, 0, 0.0);mat_set(G, 2, 1, 1.0);

    /* u */
    mat_set(uvec, 0, 0, u->v);
    mat_set(uvec, 1, 0, u->omega);

    /* dx = G*u (sem alocar matriz temporária) */
    double dxc = c * u->v;  /* ẋ = v cosθ */
    double dyc = s * u->v;  /* ẏ = v sinθ */
    double dth =       u->omega;
    mat_set(dx, 0, 0, dxc);
    mat_set(dx, 1, 0, dyc);
    mat_set(dx, 2, 0, dth);

    /* Euler explícito: x_{k+1} = x_k + dt * dx */
    double dyc_rd, dth_rd;
    mat_get(dx, 1, 0, &dyc_rd);
    mat_get(dx, 2, 0, &dth_rd);

    x->xc    += dt_s * dxc;
    x->yc    += dt_s * dyc_rd;
    x->theta += dt_s * dth_rd;

    /* Normalização de theta para [-pi, pi] */
    if (x->theta > M_PI || x->theta < -M_PI) {
        x->theta = fmod(x->theta + M_PI, 2.0*M_PI);
        if (x->theta < 0) x->theta += 2.0*M_PI;
        x->theta -= M_PI;
    }
}

/* Saída: posição do ponto à frente do robô a meio diâmetro. */
void sim_output(const State *x, Output *y) {
    if (!x || !y) return;
    const double halfD = 0.5 * ROBOT_DIAMETER_M;
    y->yfx   = x->xc + halfD * cos(x->theta);
    y->yfy   = x->yc + halfD * sin(x->theta);
    y->theta = x->theta;
}
