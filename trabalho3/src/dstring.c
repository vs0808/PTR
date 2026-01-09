#include "dstring.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Função interna para garantir que o buffer tenha capacidade mínima.
// Se necessário, realoca aumentando a capacidade em potências de 2.
static int dstr_grow(Dstring *ds, size_t min_required) {
    if (ds->cap >= min_required) return 0;
    size_t new_capacity = ds->cap ? ds->cap : 16;
    while (new_capacity < min_required) new_capacity *= 2;
    char *new_buf = (char*)realloc(ds->buf, new_capacity);
    if (!new_buf) return -1;
    ds->buf = new_buf;
    ds->cap = new_capacity;
    return 0;
}

// Cria uma Dstring a partir de uma string C (terminada em '\0').
Dstring *dstr_new_from_cstr(const char *src_cstr) {
    Dstring *ds = (Dstring*)calloc(1, sizeof(Dstring));
    if (!ds) return NULL;
    const size_t src_len = src_cstr ? strlen(src_cstr) : 0;
    if (dstr_grow(ds, src_len + 1)) { free(ds); return NULL; }
    if (src_cstr) memcpy(ds->buf, src_cstr, src_len);
    ds->buf[src_len] = '\0';
    ds->len = src_len;
    return ds;
}

// Cria uma Dstring a partir de um inteiro, convertendo-o para texto.
Dstring *dstr_new_from_int(long value) {
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%ld", value);
    return dstr_new_from_cstr(tmp);
}

// Cria uma Dstring a partir de um double com precisão configurável.
Dstring *dstr_new_from_double(double value, int precision) {
    if (precision < 0) precision = 0;
    char fmt[16], tmp[128];
    snprintf(fmt, sizeof(fmt), "%%.%df", precision);
    snprintf(tmp, sizeof(tmp), fmt, value);
    return dstr_new_from_cstr(tmp);
}

// Cria uma cópia de uma Dstring existente.
Dstring *dstr_copy(const Dstring *src) {
    return src ? dstr_new_from_cstr(src->buf) : NULL;
}

// Libera a memória associada à Dstring.
void dstr_free(Dstring *ds) {
    if (ds) { free(ds->buf); free(ds); }
}

// Concatena outra Dstring em dst, reaproveitando dstr_concat_cstr.
int dstr_concat(Dstring *dst, const Dstring *src) {
    return src ? dstr_concat_cstr(dst, src->buf) : 0;
}

// Concatena uma string C ao final do buffer dinâmico.
int dstr_concat_cstr(Dstring *dst, const char *suffix) {
    if (!dst || !suffix) return -1;
    const size_t add_len = strlen(suffix);
    if (dstr_grow(dst, dst->len + add_len + 1)) return -1;
    memcpy(dst->buf + dst->len, suffix, add_len + 1); /* copia também o '\0' */
    dst->len += add_len;
    return 0;
}

// Retorna o ponteiro para a string interna (somente leitura).
const char *dstr_cstr(const Dstring *ds) { return ds ? ds->buf : NULL; }
// Retorna o comprimento lógico da string (sem contar o '\0').
size_t dstr_len(const Dstring *ds)       { return ds ? ds->len : 0; }
