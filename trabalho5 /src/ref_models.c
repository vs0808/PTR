#include "ref_models.h"

// Integra um passo do modelo de referência no eixo X:
// ẏ_mx = a1 (xref - ymx)
void ref_models_step_x(double *ymx, double xref, double a1, double dt_s) {
    if (!ymx) return;
    const double ydot = a1 * (xref - *ymx);
    *ymx += dt_s * ydot;
}

// Integra um passo do modelo de referência no eixo Y:
// ẏ_my = a2 (yref - ymy)
void ref_models_step_y(double *ymy, double yref, double a2, double dt_s) {
    if (!ymy) return;
    const double ydot = a2 * (yref - *ymy);
    *ymy += dt_s * ydot;
}
