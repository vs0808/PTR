#ifndef REFGEN_H
#define REFGEN_H
#include "signals.h"

/* Gera as referências do lab3 no tempo t (s).
 * A trajetória é senoidal/circular com mudança de sinal em y após 10 s.
 * Retorna:
 *   Ref2 {xref, yref}
 */
Ref2 refgen_eval(double t_s);

#endif /* REFGEN_H */
