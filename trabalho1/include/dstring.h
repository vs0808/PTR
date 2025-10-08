#ifndef DSTRING_H
#define DSTRING_H

#include <stddef.h>

/*
 * Dstring
 * ------
 * String dinâmica simples com:
 *  - buf: ponteiro para o buffer NUL-terminado
 *  - len: tamanho lógico (sem contar o '\0')
 *  - cap: capacidade alocada (em bytes, incluindo espaço para '\0')
 */
typedef struct {
    char   *buf;
    size_t  len;
    size_t  cap;
} Dstring;

/* === Construtores / destrutor ================================================= */

/* Cria uma Dstring a partir de uma C-string (pode ser NULL para criar vazia). */
Dstring *dstr_new_from_cstr(const char *src_cstr);

/* Cria a partir de um inteiro longo (ex.: 42 -> "42"). */
Dstring *dstr_new_from_int(long value);

/* Cria a partir de um double com precisão não-negativa (ex.: 2 -> "3.14"). */
Dstring *dstr_new_from_double(double value, int precision);

/* Cópia profunda (deep copy). */
Dstring *dstr_copy(const Dstring *src);

/* Libera o buffer e a estrutura (aceita NULL). */
void     dstr_free(Dstring *ds);

/* === Concatenação ============================================================= */

/* Concatena outra Dstring em dst. Retorna 0 em sucesso, -1 em erro. */
int      dstr_concat(Dstring *dst, const Dstring *src);

/* Concatena uma C-string (sufixo) em dst. Retorna 0 em sucesso, -1 em erro. */
int      dstr_concat_cstr(Dstring *dst, const char *suffix);

/* === Acesso somente-leitura =================================================== */

/* Ponteiro para a C-string interna (ou NULL se ds==NULL). */
const char *dstr_cstr(const Dstring *ds);

/* Comprimento lógico (0 se ds==NULL). */
size_t      dstr_len(const Dstring *ds);

/* === Açúcar sintático opcional =============================================== */
/* Macro "operador" seguro em C17. */
#define D$(x) dstr_cstr(x)

/* (Opcional) habilita $(x) se o compilador suportar '$' em macro. */
#if defined(__GNUC__) && !defined(__STRICT_ANSI__)
  #define $(x) dstr_cstr(x)
#endif

#endif /* DSTRING_H */
