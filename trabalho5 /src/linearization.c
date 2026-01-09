#include "linearization.h"
#include <math.h>

// Aplica a linearização por realimentação:
// converte o comando virtual v = {v1,v2} em comandos físicos u = {v, ω},
// usando o ângulo atual theta e o raio frontal R do robô.
Input linearize_compute(double theta, double R, const VVirt *vin) {
    // Inicializa entrada física com zeros.
    Input u = (Input){0,0};
    // Verificação defensiva: se ponteiro nulo ou R inválido, retorna u=0.
    if (!vin || R <= 0.0) return u;

    const double c = cos(theta);
    const double s = sin(theta);

    // Multiplica pela inversa de L(x):
    // v     =  cosθ v1 + sinθ v2
    // ω     = (-sinθ/R) v1 + (cosθ/R) v2
    u.v     =  c * vin->v1 + s * vin->v2;
    u.omega = (-s / R) * vin->v1 + (c / R) * vin->v2;
    return u;
}
