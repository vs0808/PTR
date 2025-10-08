#include "dstring.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* aumenta capacidade para >= min_required (potências de 2)
 * Estratégia: crescimento exponencial reduz realocações (amortizado O(1) por append).
 * Mantém invariantes: cap atualizado e buf NUL-terminado ao final das operações públicas.
 */
static int dstr_grow(Dstring *ds, size_t min_required) {
    if (ds->cap >= min_required) return 0;
    size_t new_capacity = ds->cap ? ds->cap : 16; /* capacidade mínima inicial */
    while (new_capacity < min_required) new_capacity *= 2;
    char *new_buf = (char*)realloc(ds->buf, new_capacity);
    if (!new_buf) return -1;
    ds->buf = new_buf;
    ds->cap = new_capacity;
    return 0;
}

Dstring *dstr_new_from_cstr(const char *src_cstr) {
    Dstring *ds = (Dstring*)calloc(1, sizeof(Dstring)); /* zera cap/len/buf */
    if (!ds) return NULL;
    size_t src_len = src_cstr ? strlen(src_cstr) : 0;
    if (dstr_grow(ds, src_len + 1)) { free(ds); return NULL; }
    if (src_cstr) memcpy(ds->buf, src_cstr, src_len);
    ds->buf[src_len] = '\0'; /* garante NUL */
    ds->len = src_len;
    return ds;
}

Dstring *dstr_new_from_int(long value) {
    char tmp[64]; /* suficiente para qualquer long em decimal */
    snprintf(tmp, sizeof(tmp), "%ld", value);
    return dstr_new_from_cstr(tmp);
}

Dstring *dstr_new_from_double(double value, int precision) {
    if (precision < 0) precision = 0;
    char fmt[16], tmp[128];
    snprintf(fmt, sizeof(fmt), "%%.%df", precision);
    snprintf(tmp, sizeof(tmp), fmt, value);
    return dstr_new_from_cstr(tmp);
}

Dstring *dstr_copy(const Dstring *src) {
    /* Semântica: NULL -> NULL para praticidade do chamador. */
    return src ? dstr_new_from_cstr(src->buf) : NULL;
}

void dstr_free(Dstring *ds) {
    if (ds) { free(ds->buf); free(ds); }
}

int dstr_concat(Dstring *dst, const Dstring *src) {
    /* Concatena tratando src==NULL como string vazia (no-op). */
    return src ? dstr_concat_cstr(dst, src->buf) : 0;
}

int dstr_concat_cstr(Dstring *dst, const char *suffix) {
    if (!dst || !suffix) return -1;
    size_t add_len = strlen(suffix);
    if (dstr_grow(dst, dst->len + add_len + 1)) return -1;
    memcpy(dst->buf + dst->len, suffix, add_len + 1); /* copia também o '\0' final */
    dst->len += add_len;
    return 0;
}

const char *dstr_cstr(const Dstring *ds) { return ds ? ds->buf : NULL; }
size_t dstr_len(const Dstring *ds)       { return ds ? ds->len : 0; }
