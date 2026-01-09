#ifndef REF_MODELS_H
#define REF_MODELS_H
#include "signals.h"

/* y_mx_dot = a1 * (xref - y_mx) — integração de Euler (dt_s)
 * Esta função integra o modelo de referência de 1ª ordem no eixo X:
 *   ẏ_mx = a1 (xref - y_mx)
 *   y_mx(k+1) = y_mx(k) + dt_s * ẏ_mx
 */
void ref_models_step_x(double *ymx, double xref, double a1, double dt_s);

/* y_my_dot = a2 * (yref - y_my) — integração de Euler (dt_s)
 * Análogo ao eixo X, mas para o eixo Y.
 */
void ref_models_step_y(double *ymy, double yref, double a2, double dt_s);

#endif /* REF_MODELS_H */
