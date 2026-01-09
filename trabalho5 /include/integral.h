#ifndef INTEGRAL_H
#define INTEGRAL_H

#include <stddef.h>

/* Tipo de função integrando: f(x,ctx) -> double.
 * O ponteiro ctx permite passar parâmetros extras para a função.
 */
typedef double (*integrand_f)(double x, void *ctx);

/* Integração numérica pelo método do trapézio em [a,b] com n subintervalos. */
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n);
/* Integração numérica pelo método de Simpson em [a,b] com n subintervalos (ajustado para ser par). */
double integral_simpson  (integrand_f f, void *ctx, double a, double b, size_t n);

#endif /* INTEGRAL_H */
