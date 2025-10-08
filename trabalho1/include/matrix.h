#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

/*
 * Matriz em ordem de linhas (row-major):
 *  - rows, cols: dimensões
 *  - data      : vetor linear com tamanho rows*cols
 *                Elemento (r,c) em data[r*cols + c]
 */
typedef struct {
    size_t rows;
    size_t cols;
    double *data;
} Matrix;

/* === Criação & destruição ===================================================== */

/* Cria matriz rows×cols zerada. */
Matrix *mat_create(size_t rows, size_t cols);

/* Cria a partir de um array (copia `vals`, tamanho rows*cols). */
Matrix *mat_from_array(size_t rows, size_t cols, const double *vals);

/* Libera memória da matriz (aceita NULL). */
void    mat_free(Matrix *m);

/* === Acesso =================================================================== */

/* Atribui v ao elemento (r,c). Retorna 0 em sucesso, -1 em erro de índice/uso. */
int     mat_set(Matrix *m, size_t r, size_t c, double v);

/* Lê elemento (r,c) em *out_value. Retorna 0 em sucesso, -1 em erro. */
int     mat_get(const Matrix *m, size_t r, size_t c, double *out_value);

/* === Utilidades =============================================================== */

/* Cópia profunda. */
Matrix *mat_copy(const Matrix *m);

/* Verifica se a e b possuem mesmas dimensões (retorna 1/0). */
int     mat_equal_shape(const Matrix *a, const Matrix *b);

/* === Operações binárias ======================================================= */

/* Soma elemento a elemento (retorna nova matriz ou NULL). */
Matrix *mat_add(const Matrix *a, const Matrix *b);

/* Subtração elemento a elemento (a - b). */
Matrix *mat_sub(const Matrix *a, const Matrix *b);

/* Produto matricial clássico (a.rows×a.cols)·(b.rows×b.cols). */
Matrix *mat_mul(const Matrix *a, const Matrix *b);

/* === Operações com escalar ==================================================== */

/* Soma escalar: a + k. */
Matrix *mat_add_scalar(const Matrix *a, double k);

/* Subtração escalar: a - k (atalho para a + (-k)). */
Matrix *mat_sub_scalar(const Matrix *a, double k);

/* Multiplicação escalar: k * a. */
Matrix *mat_mul_scalar(const Matrix *a, double k);

/* === Transposta =============================================================== */

/* Retorna a transposta de `a`. */
Matrix *mat_transpose(const Matrix *a);

/* === Determinante & Inversa =================================================== */

/*
 * Determinante via LU com pivoteamento parcial.
 * - Em sucesso, escreve o valor em *out_det e retorna 0.
 * - Retorna -1 em erro de uso/memória ou se a matriz não for quadrada.
 */
int     mat_det(const Matrix *a, double *out_det);

/*
 * Inversa via Gauss–Jordan com pivoteamento parcial.
 * - Retorna nova matriz com a inversa ou NULL em caso de singularidade/erro.
 */
Matrix *mat_inverse(const Matrix *a);

/* === Debug / Impressão ======================================================== */

/* Imprime a matriz no stdout com um rótulo opcional `name`. */
void    mat_print(const Matrix *m, const char *name);

#endif /* MATRIX_H */
