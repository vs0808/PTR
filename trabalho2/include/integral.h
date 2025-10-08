#ifndef INTEGRAL_H
#define INTEGRAL_H

#include <stddef.h>

/* Assinatura do integrando com contexto opaco (void*).
 * Permite funções com parâmetros extras sem globais.
 */
typedef double (*integrand_f)(double x, void *ctx);

/* Regras compostas em [a,b] com n subintervalos.
 * Pré-condições:
 *  - a e b podem estar em qualquer ordem (algoritmo assume b>=a; se b<a, h<0).
 *  - n == 0 é normalizado para o mínimo válido por implementação (ver .c).
 * Observação: o integrando é avaliado em pontos inclusivos conforme cada regra.
 */
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n);
double integral_simpson  (integrand_f f, void *ctx, double a, double b, size_t n);

#endif /* INTEGRAL_H */
