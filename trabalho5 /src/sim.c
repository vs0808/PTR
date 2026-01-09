#include "sim.h"
#include "matrix.h"
#include <math.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Matrizes reservadas para futuras extensões matriciais da dinâmica.
static Matrix *G    = NULL; /* 3x2, reservadas para futuras extensões */
static Matrix *uvec = NULL; /* 2x1 */
static Matrix *dx   = NULL; /* 3x1 */

// Inicializa o estado do robô na origem, com orientação zero.
void sim_init(State *x) {
    if (!x) return;
    x->xc = 0.0;
    x->yc = 0.0;
    x->theta = 0.0;
}

// Aloca e inicializa as matrizes usadas na simulação.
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

// Libera recursos alocados para a simulação.
void sim_shutdown(void) {
    mat_free(G);    G = NULL;
    mat_free(uvec); uvec = NULL;
    mat_free(dx);   dx = NULL;
}

// Integra a dinâmica cinemática do robô por um passo de tempo dt_s,
// usando o modelo diferencial ẋ = G(x) u.
void sim_step(State *x, const Input *u, double dt_s) {
    if (!x || !u || !G || !uvec || !dx) return;

    const double s = sin(x->theta);
    const double c = cos(x->theta);

    /* G(x) (guardado para futuras composições matriciais) */
    mat_set(G, 0, 0, c);  mat_set(G, 0, 1, 0.0);
    mat_set(G, 1, 0, s);  mat_set(G, 1, 1, 0.0);
    mat_set(G, 2, 0, 0.0);mat_set(G, 2, 1, 1.0);

    mat_set(uvec, 0, 0, u->v);
    mat_set(uvec, 1, 0, u->omega);

    /* dx = G*u (computado diretamente e só refletido nas matrizes) */
    const double dxc = c * u->v;   /* ẋ = v cosθ */
    const double dyc = s * u->v;   /* ẏ = v sinθ */
    const double dth =       u->omega;

    mat_set(dx, 0, 0, dxc);
    mat_set(dx, 1, 0, dyc);
    mat_set(dx, 2, 0, dth);

    /* Euler explícito */
    x->xc    += dt_s * dxc;
    x->yc    += dt_s * dyc;
    x->theta += dt_s * dth;

    /* Normalização de theta para [-pi, pi] */
    if (x->theta > M_PI || x->theta < -M_PI) {
        x->theta = fmod(x->theta + M_PI, 2.0*M_PI);
        if (x->theta < 0) x->theta += 2.0*M_PI;
        x->theta -= M_PI;
    }
}

// Converte o estado do centro de massa para o ponto frontal do robô (saída y_f).
void sim_output(const State *x, Output *y) {
    if (!x || !y) return;
    const double R = 0.5 * ROBOT_DIAMETER_M;
    y->yfx   = x->xc + R * cos(x->theta);
    y->yfy   = x->yc + R * sin(x->theta);
    y->theta = x->theta;
}
