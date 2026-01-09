#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

/* Estrutura de matriz densa em ponto flutuante (double), em formato linha-major:
 *  - rows: número de linhas
 *  - cols: número de colunas
 *  - data: ponteiro para rows*cols elementos (armazenados linha a linha)
 */
typedef struct {
    size_t rows;
    size_t cols;
    double *data;
} Matrix;

/* Cria uma matriz vazia (inicializada com zeros) de dimensão rows x cols. */
Matrix *mat_create(size_t rows, size_t cols);
/* Cria uma matriz a partir de um array de doubles já preenchido (copiado para dentro). */
Matrix *mat_from_array(size_t rows, size_t cols, const double *vals);
/* Libera a matriz e seu buffer de dados. */
void    mat_free(Matrix *m);

/* Define o valor v na posição (r,c). Retorna 0 em sucesso, -1 se fora dos limites. */
int     mat_set(Matrix *m, size_t r, size_t c, double v);
/* Lê o valor em (r,c) para out_value. Retorna 0 em sucesso, -1 em erro. */
int     mat_get(const Matrix *m, size_t r, size_t c, double *out_value);

/* Cria uma cópia completa da matriz m. */
Matrix *mat_copy(const Matrix *m);
/* Verifica se a e b possuem mesma forma (rows x cols). */
int     mat_equal_shape(const Matrix *a, const Matrix *b);

/* Operações elementares entre matrizes de mesma dimensão:
 *  - mat_add:  res = a + b
 *  - mat_sub:  res = a - b
 *  - mat_mul:  res = a * b  (multiplicação matricial convencional)
 */
Matrix *mat_add(const Matrix *a, const Matrix *b);
Matrix *mat_sub(const Matrix *a, const Matrix *b);
Matrix *mat_mul(const Matrix *a, const Matrix *b);

/* Operações com escalar:
 *  - mat_add_scalar: res = a + k
 *  - mat_sub_scalar: res = a - k
 *  - mat_mul_scalar: res = a * k
 */
Matrix *mat_add_scalar(const Matrix *a, double k);
Matrix *mat_sub_scalar(const Matrix *a, double k);
Matrix *mat_mul_scalar(const Matrix *a, double k);

/* Retorna a transposta de a: res = a^T. */
Matrix *mat_transpose(const Matrix *a);

/* Calcula o determinante de uma matriz quadrada a e escreve em out_det.
 * Retorna 0 em sucesso, -1 em caso de parâmetros inválidos.
 */
int     mat_det(const Matrix *a, double *out_det);
/* Retorna a matriz inversa de a, ou NULL se não for inversível ou em erro. */
Matrix *mat_inverse(const Matrix *a);

/* Imprime a matriz m em stdout com um nome opcional. */
void    mat_print(const Matrix *m, const char *name);

#endif /* MATRIX_H */
