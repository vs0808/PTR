#include "matrix.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Macro para indexar elemento (r,c) na matriz em formato linha-major.
#define MAT_IDX(m,r,c) ((r)*(m)->cols + (c))
// Macro de troca genérica, usada na eliminação gaussiana.
#define SWAP(a,b,T) do { T _tmp=(a); (a)=(b); (b)=_tmp; } while(0)

// Aloca uma matriz r x c inicializada com zeros.
static Matrix *mat_alloc(size_t r, size_t c) {
    Matrix *m = (Matrix*)malloc(sizeof(Matrix));
    if (!m) return NULL;
    m->rows = r;
    m->cols = c;
    m->data = (double*)calloc(r * c, sizeof(double));
    if (!m->data) { free(m); return NULL; }
    return m;
}

// Cria uma matriz vazia (r x c).
Matrix *mat_create(size_t rows, size_t cols) { return mat_alloc(rows, cols); }

// Cria uma matriz a partir de um array de doubles já preenchido.
Matrix *mat_from_array(size_t rows, size_t cols, const double *vals) {
    if (!vals) return NULL;
    Matrix *m = mat_alloc(rows, cols);
    if (!m) return NULL;
    memcpy(m->data, vals, rows * cols * sizeof(double));
    return m;
}

// Libera memória de uma matriz.
void mat_free(Matrix *m) { if (m) { free(m->data); free(m); } }

// Define o valor em (r,c).
int mat_set(Matrix *m, size_t r, size_t c, double v) {
    if (!m || r >= m->rows || c >= m->cols) return -1;
    m->data[MAT_IDX(m, r, c)] = v;
    return 0;
}

// Lê o valor em (r,c) para *out.
int mat_get(const Matrix *m, size_t r, size_t c, double *out) {
    if (!m || r >= m->rows || c >= m->cols || !out) return -1;
    *out = m->data[MAT_IDX(m, r, c)];
    return 0;
}

// Cria uma cópia completa da matriz.
Matrix *mat_copy(const Matrix *m) {
    if (!m) return NULL;
    Matrix *cpy = mat_alloc(m->rows, m->cols);
    if (!cpy) return NULL;
    memcpy(cpy->data, m->data, m->rows * m->cols * sizeof(double));
    return cpy;
}

// Verifica se duas matrizes possuem o mesmo número de linhas e colunas.
int mat_equal_shape(const Matrix *a, const Matrix *b) {
    return a && b && a->rows == b->rows && a->cols == b->cols;
}

// Soma elemento a elemento: res = a + b.
Matrix *mat_add(const Matrix *a, const Matrix *b) {
    if (!mat_equal_shape(a, b)) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;
    const size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++) res->data[i] = a->data[i] + b->data[i];
    return res;
}

// Subtração elemento a elemento: res = a - b.
Matrix *mat_sub(const Matrix *a, const Matrix *b) {
    if (!mat_equal_shape(a, b)) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;
    const size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++) res->data[i] = a->data[i] - b->data[i];
    return res;
}

// Multiplicação de uma matriz por escalar k.
Matrix *mat_mul_scalar(const Matrix *a, double k) {
    if (!a) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;
    const size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++) res->data[i] = a->data[i] * k;
    return res;
}

// Soma escalar em todos os elementos: res = a + k.
Matrix *mat_add_scalar(const Matrix *a, double k) {
    if (!a) return NULL;
    Matrix *res = mat_alloc(a->rows, a->cols);
    if (!res) return NULL;
    const size_t n = a->rows * a->cols;
    for (size_t i = 0; i < n; i++) res->data[i] = a->data[i] + k;
    return res;
}

// Subtrai escalar k usando mat_add_scalar com -k.
Matrix *mat_sub_scalar(const Matrix *a, double k) { return mat_add_scalar(a, -k); }

// Multiplicação matricial padrão (a.rows x a.cols) * (b.rows x b.cols).
Matrix *mat_mul(const Matrix *a, const Matrix *b) {
    if (!a || !b || a->cols != b->rows) return NULL;
    Matrix *res = mat_alloc(a->rows, b->cols);
    if (!res) return NULL;
    for (size_t i = 0; i < a->rows; i++) {
        for (size_t k = 0; k < a->cols; k++) {
            const double aik = a->data[MAT_IDX(a, i, k)];
            for (size_t j = 0; j < b->cols; j++) {
                res->data[MAT_IDX(res, i, j)] += aik * b->data[MAT_IDX(b, k, j)];
            }
        }
    }
    return res;
}

// Transposição de matriz: res = a^T.
Matrix *mat_transpose(const Matrix *a) {
    if (!a) return NULL;
    Matrix *t = mat_alloc(a->cols, a->rows);
    if (!t) return NULL;
    for (size_t i = 0; i < a->rows; i++)
        for (size_t j = 0; j < a->cols; j++)
            t->data[MAT_IDX(t, j, i)] = a->data[MAT_IDX(a, i, j)];
    return t;
}

// Calcula o determinante de uma matriz quadrada usando eliminação gaussiana com pivotamento parcial.
int mat_det(const Matrix *a, double *out_det) {
    if (!a || !out_det || a->rows != a->cols) return -1;
    const size_t n = a->rows;
    Matrix *m = mat_copy(a);
    if (!m) return -1;

    double det_sign = 1.0;
    for (size_t k = 0; k < n; k++) {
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
        for (size_t i = k + 1; i < n; i++) {
            const double factor = m->data[MAT_IDX(m, i, k)] / m->data[MAT_IDX(m, k, k)];
            for (size_t j = k + 1; j < n; j++)
                m->data[MAT_IDX(m, i, j)] -= factor * m->data[MAT_IDX(m, k, j)];
        }
    }
    double det = det_sign;
    for (size_t i = 0; i < n; i++) det *= m->data[MAT_IDX(m, i, i)];
    *out_det = det;
    mat_free(m);
    return 0;
}

// Calcula a inversa de uma matriz quadrada via eliminação gaussiana com pivotamento parcial.
Matrix *mat_inverse(const Matrix *a) {
    if (!a || a->rows != a->cols) return NULL;

    const size_t n = a->rows;
    Matrix *m   = mat_copy(a);
    Matrix *inv = mat_alloc(n, n);
    if (!m || !inv) { mat_free(m); mat_free(inv); return NULL; }

    // Inicializa inv como matriz identidade.
    for (size_t i = 0; i < n; i++) inv->data[MAT_IDX(inv, i, i)] = 1.0;

    // Processo de eliminação/pivotamento.
    for (size_t k = 0; k < n; k++) {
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
        const double diag = m->data[MAT_IDX(m, k, k)];
        for (size_t j = 0; j < n; j++) {
            m->data[MAT_IDX(m, k, j)]     /= diag;
            inv->data[MAT_IDX(inv, k, j)] /= diag;
        }
        for (size_t i = 0; i < n; i++) {
            if (i == k) continue;
            const double factor = m->data[MAT_IDX(m, i, k)];
            for (size_t j = 0; j < n; j++) {
                m->data[MAT_IDX(m, i, j)]     -= factor * m->data[MAT_IDX(m, k, j)];
                inv->data[MAT_IDX(inv, i, j)] -= factor * inv->data[MAT_IDX(inv, k, j)];
            }
        }
    }
    mat_free(m);
    return inv;
}

// Imprime a matriz em formato legível, com nome opcional.
void mat_print(const Matrix *m, const char *name) {
    if (!m) { printf("%s = (null)\n", name ? name : "M"); return; }
    printf("%s = [\n", name ? name : "M");
    for (size_t i = 0; i < m->rows; i++) {
        printf("  ");
        for (size_t j = 0; j < m->cols; j++) printf("% .6f ", m->data[MAT_IDX(m, i, j)]);
        printf("\n");
    }
    printf("]\n");
}
