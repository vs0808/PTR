#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

/* Estrutura matricial densa (row-major).
 * Invariantes:
 *  - data tem rows*cols elementos (double)
 *  - índices válidos: 0<=r<rows, 0<=c<cols
 */
typedef struct {
    size_t rows;
    size_t cols;
    double *data;
} Matrix;

/* === Criação & destruição ===================================================== */
Matrix *mat_create(size_t rows, size_t cols);
Matrix *mat_from_array(size_t rows, size_t cols, const double *vals);
void    mat_free(Matrix *m);

/* === Acesso =================================================================== */
int     mat_set(Matrix *m, size_t r, size_t c, double v);
int     mat_get(const Matrix *m, size_t r, size_t c, double *out_value);

/* === Utilidades =============================================================== */
Matrix *mat_copy(const Matrix *m);
int     mat_equal_shape(const Matrix *a, const Matrix *b);

/* === Operações binárias ======================================================= */
Matrix *mat_add(const Matrix *a, const Matrix *b);
Matrix *mat_sub(const Matrix *a, const Matrix *b);
Matrix *mat_mul(const Matrix *a, const Matrix *b);

/* === Operações com escalar ==================================================== */
Matrix *mat_add_scalar(const Matrix *a, double k);
Matrix *mat_sub_scalar(const Matrix *a, double k);
Matrix *mat_mul_scalar(const Matrix *a, double k);

/* === Transposta =============================================================== */
Matrix *mat_transpose(const Matrix *a);

/* === Determinante & Inversa =================================================== */
int     mat_det(const Matrix *a, double *out_det);
Matrix *mat_inverse(const Matrix *a);

/* === Debug / Impressão ======================================================== */
void    mat_print(const Matrix *m, const char *name);

#endif /* MATRIX_H */
