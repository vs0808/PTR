#include <stdio.h>
#include "matrix.h"
#include "integral.h"
#include <math.h>

/* Garante M_PI em qualquer compilador */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Exemplo de integrando: f(x) = sin(x).
 * `ctx` não é usado aqui, mas fica como exemplo de assinatura compatível.
 */
static double f_sin(double x, void *ctx) {
    (void)ctx;
    return sin(x);
}

int main(void) {
    printf("== Testes Trabalho 1 ==\n");

    // ===== Matrix =====
    double a_vals[] = {1, 2, 3, 4};
    double b_vals[] = {5, 6, 7, 8};

    Matrix *A  = mat_from_array(2, 2, a_vals);
    Matrix *B  = mat_from_array(2, 2, b_vals);

    Matrix *C   = mat_add(A, B);
    Matrix *D   = mat_mul(A, B);
    Matrix *AT  = mat_transpose(A);
    double detA = 0.0;
    mat_det(A, &detA);
    Matrix *Ainv = mat_inverse(A);

    mat_print(A,   "A");
    mat_print(B,   "B");
    mat_print(C,   "A+B");
    mat_print(D,   "A*B");
    mat_print(AT,  "A^T");
    printf("det(A) = %.6f\n", detA);
    mat_print(Ainv,"A^{-1}");

    mat_free(C);
    mat_free(D);
    mat_free(AT);
    mat_free(Ainv);
    mat_free(A);
    mat_free(B);

    // ===== Integral =====
    double integral_trap = integral_trapezoid(f_sin, NULL, 0.0, M_PI, 1000);
    double integral_simp = integral_simpson (f_sin, NULL, 0.0, M_PI, 1000);

    printf("\nIntegral sin(x) de 0 a pi:\n");
    printf("  Trapézio: %.10f (valor exato = 2)\n", integral_trap);
    printf("  Simpson : %.10f (valor exato = 2)\n", integral_simp);

    return 0;
}
