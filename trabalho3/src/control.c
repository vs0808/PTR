#include "control.h"

// Implementa a lei de controle virtual v(t) para o controlador por modelo de referência.
// Usa as saídas do robô (y), dos modelos de referência (ym),
// a referência original (r) e os ganhos α1, α2 (g).
VVirt control_compute(const Y2 *y, const Yref2 *ym, const Ref2 *r, const Alpha *g) {
    // Inicializa o vetor virtual com zeros como valor "seguro" em caso de erro.
    VVirt v = (VVirt){0,0};
    // Verificação defensiva: se qualquer ponteiro for nulo, retorna v = 0.
    if (!y || !ym || !r || !g) return v;

    const double a1 = g->a1;
    const double a2 = g->a2;

    /* Derivadas dos modelos (analíticas) */
    // Como os modelos de referência são de 1ª ordem, calcula-se ẏ_mx e ẏ_my diretamente.
    const double ymx_dot = a1 * (r->xref - ym->ymx);
    const double ymy_dot = a2 * (r->yref - ym->ymy);

    /* Lei de controle por modelo de referência */
    // v1 = ẏ_mx + α1(ymx - y1)
    // v2 = ẏ_my + α2(ymy - y2)
    // Essa forma garante que a trajetória real siga a dinâmica imposta pelo modelo de referência.
    v.v1 = ymx_dot + a1 * (ym->ymx - y->y1);
    v.v2 = ymy_dot + a2 * (ym->ymy - y->y2);

    return v;
}
