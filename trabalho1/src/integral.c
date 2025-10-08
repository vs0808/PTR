#include "integral.h"
#include <stddef.h>

/*
 * Regra do Trapézio composta.
 * - `f`: integrando (pode usar `ctx`)
 * - [a,b]: intervalo
 * - n: número de subintervalos (ajustado para >=1)
 */
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n == 0) n = 1;

    double h = (b - a) / (double)n;                 // largura do subintervalo
    double acc = 0.5 * (f(a, ctx) + f(b, ctx));     // extremos contam metade

    for (size_t i = 1; i < n; i++) {
        double xi = a + h * (double)i;
        acc += f(xi, ctx);
    }
    return acc * h;
}

/*
 * Regra de Simpson composta.
 * - n é ajustado para ser par e >= 2.
 */
double integral_simpson(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n < 2) n = 2;
    if (n % 2) n++; // Simpson requer n par

    double h = (b - a) / (double)n;
    double acc = f(a, ctx) + f(b, ctx);

    for (size_t i = 1; i < n; i++) {
        double xi = a + h * (double)i;
        acc += (i % 2 ? 4.0 : 2.0) * f(xi, ctx);    // pesos 4,2,4,2,...
    }
    return acc * h / 3.0;
}
