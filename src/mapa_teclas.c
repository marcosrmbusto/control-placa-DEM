/**
 * @file mapa_teclas.c
 * @brief Mapa de teclas de la placa de induccion: implementacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "mapa_teclas.h"

#include <stddef.h>

/** @brief Entrada de la tabla de teclas. */
typedef struct {
    T_TECLA tecla;            /**< Caracter. */
    const char *descripcion;  /**< Texto para la ayuda. */
    bool solo_local;          /**< true si no se acepta del control remoto. */
} T_ENTRADA_TECLA;

static const T_ENTRADA_TECLA tabla[] = {
    { TECLA_MAS_F1,      "+ fuego 1",                   false },
    { TECLA_MENOS_F1,    "- fuego 1",                   false },
    { TECLA_MAS_F2,      "+ fuego 2",                   false },
    { TECLA_MENOS_F2,    "- fuego 2",                   false },
    { TECLA_MAS_F3,      "+ fuego 3",                   false },
    { TECLA_MENOS_F3,    "- fuego 3",                   false },
    { TECLA_RELOJ,       "reloj",                       false },
    { TECLA_BLOQUEO,     "bloqueo",                     false },
    { TECLA_APAGAR,      "apagado",                     false },
    { TECLA_PULSAR_BLOQ, "pulsar bloqueo (A1)",         false },
    { TECLA_SOLTAR_BLOQ, "soltar bloqueo (A1)",         false },
    { TECLA_OLLA_F1,     "olla fuego 1 (conmuta)",      true  },
    { TECLA_OLLA_F2,     "olla fuego 2 (conmuta)",      true  },
    { TECLA_OLLA_F3,     "olla fuego 3 (conmuta)",      true  },
};

static const size_t NUM_TECLAS = sizeof(tabla) / sizeof(tabla[0]);

static const T_ENTRADA_TECLA *Buscar(int c) {
    size_t i;

    for (i = 0; i < NUM_TECLAS; i++) {
        if ((int)tabla[i].tecla == c) {
            return &tabla[i];
        }
    }
    return NULL;
}

bool Tecla_EsBoton(int c) {
    const T_ENTRADA_TECLA *entrada = Buscar(c);

    return (entrada != NULL) && !entrada->solo_local;
}

bool Tecla_EsMasMenos(int c, int *fuego, bool *mas) {
    int f;
    bool m;

    switch (c) {
        case TECLA_MAS_F1:   f = 1; m = true;  break;
        case TECLA_MENOS_F1: f = 1; m = false; break;
        case TECLA_MAS_F2:   f = 2; m = true;  break;
        case TECLA_MENOS_F2: f = 2; m = false; break;
        case TECLA_MAS_F3:   f = 3; m = true;  break;
        case TECLA_MENOS_F3: f = 3; m = false; break;
        default:
            return false;
    }

    if (fuego != NULL) {
        *fuego = f;
    }
    if (mas != NULL) {
        *mas = m;
    }
    return true;
}

bool Tecla_EsSensorOlla(int c, int *fuego) {
    int f;

    switch (c) {
        case TECLA_OLLA_F1: f = 1; break;
        case TECLA_OLLA_F2: f = 2; break;
        case TECLA_OLLA_F3: f = 3; break;
        default:
            return false;
    }

    if (fuego != NULL) {
        *fuego = f;
    }
    return true;
}

const char *Tecla_Descripcion(int c) {
    const T_ENTRADA_TECLA *entrada = Buscar(c);

    return (entrada != NULL) ? entrada->descripcion : "desconocida";
}

void Tecla_ImprimirAyuda(FILE *flujo, bool remoto) {
    size_t i;

    if (flujo == NULL) {
        return;
    }

    fprintf(flujo, "Teclas:\n");
    for (i = 0; i < NUM_TECLAS; i++) {
        if (remoto && tabla[i].solo_local) {
            continue;
        }
        fprintf(flujo, "  %c  %s\n", (char)tabla[i].tecla, tabla[i].descripcion);
    }
}
