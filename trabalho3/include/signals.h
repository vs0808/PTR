#ifndef SIGNALS_H
#define SIGNALS_H

/* Vetor de controle virtual v(t) = {v1,v2}, resultado da lei de controle. */
typedef struct { double v1, v2; } VVirt;
/* Par de ganhos do controlador α1, α2. */
typedef struct { double a1, a2; } Alpha;
/* Saída 2D genérica {y1,y2}, usada para o ponto frontal do robô. */
typedef struct { double y1, y2; } Y2;
/* Saída dos modelos de referência: {ymx,ymy}. */
typedef struct { double ymx, ymy; } Yref2;
/* Referências de trajetória no plano: {xref,yref}. */
typedef struct { double xref, yref; } Ref2;

#endif /* SIGNALS_H */
