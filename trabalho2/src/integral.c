#include "integral.h"

/* Regra do trapézio composta.
 * Normalização: n==0 -> n=1 para evitar divisão por zero.
 * Custo: O(n) avaliações de f.
 */
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n == 0) n = 1;
    double h = (b - a) / (double)n;
    double acc = 0.5 * (f(a, ctx) + f(b, ctx));
    for (size_t i = 1; i < n; i++) {
        double xi = a + h * (double)i;
        acc += f(xi, ctx);
    }
    return acc * h;
}

/* Regra de Simpson composta (n deve ser par).
 * Normalização: n<2 -> 2; se n ímpar -> n++ (para paridade).
 * Pesos: 1,4,2,...,4,1.
 */
double integral_simpson(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n < 2) n = 2;
    if (n % 2) n++;
    double h = (b - a) / (double)n;
    double acc = f(a, ctx) + f(b, ctx);
    for (size_t i = 1; i < n; i++) {
        double xi = a + h * (double)i;
        acc += (i % 2 ? 4.0 : 2.0) * f(xi, ctx);
    }
    return acc * h / 3.0;
}
