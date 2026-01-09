#ifndef DSTRING_H
#define DSTRING_H

#include <stddef.h>

/* Representa uma string dinâmica simples:
 *  - buf: ponteiro para o buffer de chars (terminado em '\0')
 *  - len: comprimento lógico (sem o '\0')
 *  - cap: capacidade alocada em buf
 */
typedef struct {
    char   *buf;
    size_t  len;
    size_t  cap;
} Dstring;

/* Construtores / destrutor */
/* Cria uma nova Dstring a partir de uma string C (pode ser NULL => string vazia). */
Dstring *dstr_new_from_cstr(const char *src_cstr);
/* Cria uma Dstring contendo a representação textual de um inteiro. */
Dstring *dstr_new_from_int(long value);
/* Cria uma Dstring contendo a representação textual de um double, com precisão dada. */
Dstring *dstr_new_from_double(double value, int precision);
/* Retorna uma cópia independente da Dstring de entrada. */
Dstring *dstr_copy(const Dstring *src);
/* Libera o buffer interno e a estrutura Dstring. */
void     dstr_free(Dstring *ds);

/* Concatenação */
/* Concatena o conteúdo de src ao final de dst. */
int      dstr_concat(Dstring *dst, const Dstring *src);
/* Nota: suffix==NULL é tratado como erro (-1), para pegar bugs cedo. */
/* Concatena uma string C ao final da Dstring dst. */
int      dstr_concat_cstr(Dstring *dst, const char *suffix);

/* Acesso somente-leitura */
/* Retorna o ponteiro para o buffer interno (const char*). */
const char *dstr_cstr(const Dstring *ds);
/* Retorna o comprimento lógico da string (sem contar '\0'). */
size_t      dstr_len(const Dstring *ds);

/* Atalho para acessar dstr_cstr(x) de forma mais compacta. */
#define D$(x) dstr_cstr(x)
#if defined(__GNUC__) && !defined(__STRICT_ANSI__)
  /* Atalho abreviado para GCC: $(x) também chama dstr_cstr(x). */
  #define $(x) dstr_cstr(x)
#endif

#endif /* DSTRING_H */
