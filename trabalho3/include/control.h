#ifndef CONTROL_H
#define CONTROL_H
#include "signals.h"

/* Lei de controle (lab3):
 * v1 = y_mx_dot + a1*(y_mx - y1)
 * v2 = y_my_dot + a2*(y_my - y2)
 * onde y_mx_dot = a1*(xref - y_mx) e y_my_dot = a2*(yref - y_my).
 *
 * Aqui, (y1,y2) são as saídas reais do robô (ponto frontal),
 * (y_mx, y_my) são as saídas dos modelos de referência,
 * (xref,yref) são as referências desejadas e (a1,a2) são os ganhos.
 */

/* Calcula o vetor de controle virtual v(t) = {v1,v2} a partir:
 *  - y  : posição atual do ponto frontal do robô
 *  - ym : saídas dos modelos de referência (ymx,ymy)
 *  - r  : referências (xref,yref)
 *  - g  : ganhos α1,α2
 * Esta função é chamada periodicamente pela thread de controle.
 */
VVirt control_compute(const Y2 *y, const Yref2 *ym, const Ref2 *r, const Alpha *g);

#endif /* CONTROL_H */
