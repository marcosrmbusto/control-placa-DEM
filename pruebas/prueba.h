/**
 * @file prueba.h
 * @brief Macro de comprobacion comun a los programas de prueba.
 *
 * Cada programa de prueba es una sola unidad de compilacion: los contadores
 * son static. Al final, main devuelve Prueba_Resumen("nombre").
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#ifndef PRUEBA_H_
#define PRUEBA_H_

#include <stdio.h>

static int prueba_fallos;
static int prueba_comprobaciones;

/** @brief Comprueba @p cond; si falla, escribe el fichero, la linea y la condicion. */
#define PRUEBA(cond)                                                       \
    do {                                                                   \
        prueba_comprobaciones++;                                           \
        if (!(cond)) {                                                     \
            prueba_fallos++;                                               \
            printf("%s:%d: fallo: %s\n", __FILE__, __LINE__, #cond);       \
        }                                                                  \
    } while (0)

/** @brief Escribe el resumen y devuelve el codigo de salida (0 si no hay fallos). */
static inline int Prueba_Resumen(const char *nombre) {
    printf("%s: %d comprobaciones, %d fallos\n", nombre, prueba_comprobaciones, prueba_fallos);
    return (prueba_fallos == 0) ? 0 : 1;
}

#endif /* PRUEBA_H_ */
