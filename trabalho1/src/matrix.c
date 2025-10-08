#include "matrix.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Indexação linear (linha-major): (r,c) ↦ r*cols + c */
#define MAT_IDX(m,r,c) ((r)*(m)->cols + (c))
/* Troca segura de variáveis do mesmo tipo. */
#define SWAP(a,b,T) do { T _tmp=(a); (a)=(b); (b)=_tmp; } while(0)

/* Aloca matriz r×c inicializada com zeros. */
static Matrix *mat_alloc(size_t r, size_t c) {
    Matrix *m = (Matrix*)malloc(sizeof(Matrix));
    if (!m) return NULL;
    m->rows = r;
    m->cols = c;
    m->data = (double*)calloc(r * c, sizeof(double));
    if (!m->data) { free(m); return NULL; }
    return m;
}

/* Cria matriz r×c zerada. */
Matrix *mat_create(size_t rows, size_t cols) {
    return mat_alloc(rows, cols);
}

/* Cria matriz a partir de array (tamanho rows*cols). */
Matrix *mat_from_array(size_t rows, size_t cols, const double *vals) {
    Matrix *m = mat_alloc(rows, cols);
    if (!m) return NULL;
    memcpy(m->data, vals, rows * cols * sizeof(double));
    return m;
}

/* Libera memória; aceita NULL. */
void mat_free(Matrix *m) {
    if (m) { free(m->data); free(m); }
}

/* Atribui elemento (r,c). */
int mat_set(Matrix *m, size_t r, size_t c, double v) {
    if (!m || r >= m->rows || c >= m->cols) return -1;
    m->data[MAT_IDX(m, r, c)] = v;
    return 0;
}

/* Lê elemento (r,c) em *out. */
int mat_get(const Matrix *m, size_t r, size_t c, double *out) {
    if (!m || r >= m->rows || c >= m->cols || !out) return -1;
    *out = m->data[MAT_IDX(m, r, c)];
    return 0;
}

/* Cópia profunda. */
Matrix *mat_copy(const Matrix *m) {
    if (!m) return NULL;
    Matrix *cpy = mat_alloc(m->rows, m->cols);
    if (!cpy) return NULL;
    memcpy(cpy->data, m->data, m->rows * m->cols * sizeof(double));
    return cpy;
}

/* Verifica compatibilidade de forma. */
int mat_equal_shape(const Matrix *a, const Matrix *b) {
    return a && b && a->rows == b->rows && a->cols == b->cols;
}

/* Soma elemento a elemento. */
Matrix *mat_add(const Matrix *a, const Matrix *b) {
    if (!mat_equal_shape(a, b)) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;

    size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++)
        res->data[i] = a->data[i] + b->data[i];

    return res;
}

/* Subtração elemento a elemento. */
Matrix *mat_sub(const Matrix *a, const Matrix *b) {
    if (!mat_equal_shape(a, b)) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;

    size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++)
        res->data[i] = a->data[i] - b->data[i];

    return res;
}

/* Multiplicação escalar. */
Matrix *mat_mul_scalar(const Matrix *a, double k) {
    if (!a) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;

    size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++)
        res->data[i] = a->data[i] * k;

    return res;
}

/* Soma escalar (adiciona k a todos os elementos). */
Matrix *mat_add_scalar(const Matrix *a, double k) {
    if (!a) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;

    size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++)
        res->data[i] = a->data[i] + k;

    return res;
}

Matrix *mat_sub_scalar(const Matrix *a, double k) { return mat_add_scalar(a, -k); }

/* Multiplicação matricial (a.rows×a.cols)·(b.rows×b.cols). */
Matrix *mat_mul(const Matrix *a, const Matrix *b) {
    if (!a || !b || a->cols != b->rows) return NULL;

    Matrix *res = mat_alloc(a->rows, b->cols);
    if (!res) return NULL;

    for (size_t i = 0; i < a->rows; i++) {
        for (size_t k = 0; k < a->cols; k++) {
            double aik = a->data[MAT_IDX(a, i, k)];
            for (size_t j = 0; j < b->cols; j++) {
                res->data[MAT_IDX(res, i, j)] += aik * b->data[MAT_IDX(b, k, j)];
            }
        }
    }
    return res;
}

/* Transposta. */
Matrix *mat_transpose(const Matrix *a) {
    if (!a) return NULL;

    Matrix *t = mat_alloc(a->cols, a->rows);
    if (!t) return NULL;

    for (size_t i = 0; i < a->rows; i++)
        for (size_t j = 0; j < a->cols; j++)
            t->data[MAT_IDX(t, j, i)] = a->data[MAT_IDX(a, i, j)];

    return t;
}

/* Determinante por LU com pivoteamento parcial.
 * - Retorna 0 em sucesso; -1 em erro de uso/memória.
 * - Em sucesso, escreve o determinante em *out_det.
 */
int mat_det(const Matrix *a, double *out_det) {
    if (!a || !out_det || a->rows != a->cols) return -1;

    size_t n = a->rows;
    Matrix *m = mat_copy(a);
    if (!m) return -1;

    double det_sign = 1.0;

    for (size_t k = 0; k < n; k++) {
        /* Escolha do pivô (parcial) na coluna k */
        size_t piv = k;
        double max_abs = fabs(m->data[MAT_IDX(m, k, k)]);
        for (size_t i = k + 1; i < n; i++) {
            double val = fabs(m->data[MAT_IDX(m, i, k)]);
            if (val > max_abs) { max_abs = val; piv = i; }
        }

        if (max_abs == 0.0) { *out_det = 0.0; mat_free(m); return 0; }

        if (piv != k) {
            for (size_t j = 0; j < n; j++)
                SWAP(m->data[MAT_IDX(m, k, j)], m->data[MAT_IDX(m, piv, j)], double);
            det_sign *= -1.0;
        }

        /* Eliminação abaixo do pivô */
        for (size_t i = k + 1; i < n; i++) {
            double factor = m->data[MAT_IDX(m, i, k)] / m->data[MAT_IDX(m, k, k)];
            for (size_t j = k + 1; j < n; j++)
                m->data[MAT_IDX(m, i, j)] -= factor * m->data[MAT_IDX(m, k, j)];
        }
    }

    /* Produto da diagonal superior (U) vezes o sinal das trocas. */
    double det = det_sign;
    for (size_t i = 0; i < n; i++) det *= m->data[MAT_IDX(m, i, i)];

    *out_det = det;
    mat_free(m);
    return 0;
}

/* Inversa por Gauss–Jordan com pivoteamento parcial. */
Matrix *mat_inverse(const Matrix *a) {
    if (!a || a->rows != a->cols) return NULL;

    size_t n = a->rows;
    Matrix *m   = mat_copy(a);
    Matrix *inv = mat_alloc(n, n);
    if (!m || !inv) { mat_free(m); mat_free(inv); return NULL; }

    /* inv := identidade */
    for (size_t i = 0; i < n; i++) inv->data[MAT_IDX(inv, i, i)] = 1.0;

    for (size_t k = 0; k < n; k++) {
        /* Pivoteamento parcial na coluna k */
        size_t piv = k;
        double max_abs = fabs(m->data[MAT_IDX(m, k, k)]);
        for (size_t i = k + 1; i < n; i++) {
            double val = fabs(m->data[MAT_IDX(m, i, k)]);
            if (val > max_abs) { max_abs = val; piv = i; }
        }
        if (max_abs == 0.0) { mat_free(m); mat_free(inv); return NULL; }

        if (piv != k) {
            for (size_t j = 0; j < n; j++) {
                SWAP(m->data[MAT_IDX(m, k, j)],   m->data[MAT_IDX(m, piv, j)],   double);
                SWAP(inv->data[MAT_IDX(inv, k, j)], inv->data[MAT_IDX(inv, piv, j)], double);
            }
        }

        /* Normaliza linha k para deixar pivô = 1 */
        double diag = m->data[MAT_IDX(m, k, k)];
        for (size_t j = 0; j < n; j++) {
            m->data[MAT_IDX(m, k, j)]    /= diag;
            inv->data[MAT_IDX(inv, k, j)]/= diag;
        }

        /* Zera as outras linhas na coluna k */
        for (size_t i = 0; i < n; i++) {
            if (i == k) continue;
            double factor = m->data[MAT_IDX(m, i, k)];
            for (size_t j = 0; j < n; j++) {
                m->data[MAT_IDX(m, i, j)]    -= factor * m->data[MAT_IDX(m, k, j)];
                inv->data[MAT_IDX(inv, i, j)]-= factor * inv->data[MAT_IDX(inv, k, j)];
            }
        }
    }

    mat_free(m);
    return inv;
}

/* Impressão amigável (nome opcional). */
void mat_print(const Matrix *m, const char *name) {
    if (!m) { printf("%s = (null)\n", name ? name : "M"); return; }

    printf("%s = [\n", name ? name : "M");
    for (size_t i = 0; i < m->rows; i++) {
        printf("  ");
        for (size_t j = 0; j < m->cols; j++) {
            printf("% .6f ", m->data[MAT_IDX(m, i, j)]);
        }
        printf("\n");
    }
    printf("]\n");
}
