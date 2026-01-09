#include "refgen.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Gera a referência (xref,yref) em função do tempo t_s.
// A trajetória é circular, com inversão de sentido em y após 10 segundos.
Ref2 refgen_eval(double t_s) {
    const double w = 0.2 * M_PI;
    const double k = 5.0 / M_PI;

    Ref2 r;
    // xref(t) = k cos(ω t)
    r.xref = k * cos(w * t_s);

    // yref(t) = k sin(ω t), trocando o sinal após 10 s.
    const double y = k * sin(w * t_s);
    r.yref  = (t_s < 10.0) ? y : -y;
    return r;
}
