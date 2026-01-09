#include "integral.h"

// Integra numericamente usando a regra do trapézio em [a,b] com n subintervalos.
// f: função integrando; ctx: contexto passado de volta a f.
double integral_trapezoid(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n == 0) n = 1;
    const double h = (b - a) / (double)n;
    double acc = 0.5 * (f(a, ctx) + f(b, ctx));
    for (size_t i = 1; i < n; i++) acc += f(a + h * (double)i, ctx);
    return acc * h;
}

// Integra numericamente usando a regra de Simpson em [a,b].
// Garante n par e maior ou igual a 2.
double integral_simpson(integrand_f f, void *ctx, double a, double b, size_t n) {
    if (n < 2) n = 2;
    if (n % 2) n++;
    const double h = (b - a) / (double)n;
    double acc = f(a, ctx) + f(b, ctx);
    for (size_t i = 1; i < n; i++) acc += (i % 2 ? 4.0 : 2.0) * f(a + h * (double)i, ctx);
    return acc * h / 3.0;
}
