#ifndef LINEARIZATION_H
#define LINEARIZATION_H
#include "signals.h"
#include "sim.h"

/* Linearização por realimentação (inversão de L(x)):
 * u = L^{-1}(x) v, com
 * L^{-1}(x) = [[cosθ,  sinθ],
 *              [-sinθ/R, cosθ/R]]
 *
 * Aqui:
 *  - theta: heading atual do robô (rad)
 *  - R    : distância do centro até o ponto frontal (m)
 *  - v    : comando virtual {v1,v2} já calculado pelo controle
 *  - retorno: comando físico Input {v,omega}
 */

/* Converte o comando virtual v(t) no comando físico u(t) = {v,omega},
 * dado o heading atual (theta) e o raio frontal R.
 */
Input linearize_compute(double theta, double R, const VVirt *v);

#endif /* LINEARIZATION_H */
