#ifndef INTEGRAL_H
#define INTEGRAL_H

#include <stddef.h>

/*
 * Tipo do integrando:
 *   - x  : ponto de avaliação
 *   - ctx: contexto do usuário (pode ser NULL)
 */
typedef double (*integrand_f)(double x, void *ctx);

/*
 * Métodos compostos no intervalo [a, b] usando n subintervalos.
 * Regras:
 *   - Trapézio: n é ajustado para >= 1 quando necessário.
 *   - Simpson : n é ajustado para ser par e >= 2.
 *
 * Retornam a aproximação numérica da integral ∫_a^b f(x) dx.
 */
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n);
double integral_simpson  (integrand_f f, void *ctx, double a, double b, size_t n);

#endif /* INTEGRAL_H */
