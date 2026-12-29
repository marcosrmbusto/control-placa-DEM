/**
 * @file salida.c
 * @brief Linea de estado de la placa: implementacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "salida.h"

#include <stdio.h>

static bool EnRango(int v, int min, int max) {
    return (v >= min) && (v <= max);
}

static bool CamposValidos(const T_SALIDA *s) {
    int k;

    for (k = 0; k < SALIDA_NUM_FUEGOS; k++) {
        if ((s->indicador[k] != SALIDA_INDICADOR_F)
            && !EnRango(s->indicador[k], 0, SALIDA_TIEMPO_MAX)) {
            return false;
        }
        if (!EnRango(s->tiempo[k], 0, SALIDA_TIEMPO_MAX)
            || !EnRango(s->led[k], SALIDA_LED_APAGADO, SALIDA_LED_PARPADEO)
            || !EnRango(s->w[k], 0, 1)) {
            return false;
        }
    }

    return EnRango(s->tm, 0, SALIDA_TIEMPO_MAX)
        && EnRango(s->sel, 0, SALIDA_NUM_FUEGOS)
        && EnRango(s->sir, 0, 1)
        && EnRango(s->blq, 0, 1);
}

/* Texto del indicador: "F" o el numero, sin ceros a la izquierda. */
static void TextoIndicador(int valor, char texto[4]) {
    if (valor == SALIDA_INDICADOR_F) {
        snprintf(texto, 4, "F");
    } else {
        snprintf(texto, 4, "%d", valor);
    }
}

int Salida_Formatear(const T_SALIDA *s, char *buffer, size_t tam) {
    char f1[4], f2[4], f3[4];
    int n;

    if ((s == NULL) || (buffer == NULL) || (tam == 0) || !CamposValidos(s)) {
        return -1;
    }

    TextoIndicador(s->indicador[0], f1);
    TextoIndicador(s->indicador[1], f2);
    TextoIndicador(s->indicador[2], f3);

    n = snprintf(buffer, tam,
                 "t=%06lu F1=%s F2=%s F3=%s T1=%02d T2=%02d T3=%02d TM=%02d "
                 "L1=%d L2=%d L3=%d SEL=%d SIR=%d BLQ=%d W1=%d W2=%d W3=%d",
                 s->t, f1, f2, f3,
                 s->tiempo[0], s->tiempo[1], s->tiempo[2], s->tm,
                 s->led[0], s->led[1], s->led[2],
                 s->sel, s->sir, s->blq,
                 s->w[0], s->w[1], s->w[2]);

    if ((n < 0) || ((size_t)n >= tam) || (n > SALIDA_LONGITUD_MAX)) {
        return -1;
    }
    return n;
}

bool Salida_Iguales(const T_SALIDA *a, const T_SALIDA *b, bool con_w) {
    int k;

    if ((a == NULL) || (b == NULL)) {
        return false;
    }

    for (k = 0; k < SALIDA_NUM_FUEGOS; k++) {
        if ((a->indicador[k] != b->indicador[k])
            || (a->tiempo[k] != b->tiempo[k])
            || (a->led[k] != b->led[k])) {
            return false;
        }
        if (con_w && (a->w[k] != b->w[k])) {
            return false;
        }
    }

    return (a->tm == b->tm) && (a->sel == b->sel)
        && (a->sir == b->sir) && (a->blq == b->blq);
}
