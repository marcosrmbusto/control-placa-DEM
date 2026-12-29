/**
 * @file mapa_teclas.h
 * @brief Mapa de teclas de la placa de induccion (codigo proporcionado).
 *
 * Una tecla del terminal (o un datagrama de 1 byte del control remoto) se
 * identifica por su caracter. Este modulo fija que caracter corresponde a cada
 * boton y a cada sensor de olla simulado, y ofrece consultas para clasificar
 * una tecla. Que evento genera cada tecla lo decide la aplicacion.
 *
 * | Tecla      | Accion                                        | Origen          |
 * |------------|-----------------------------------------------|-----------------|
 * | q / a      | '+' / '-' del fuego 1                         | local y remoto  |
 * | w / s      | '+' / '-' del fuego 2                         | local y remoto  |
 * | e / d      | '+' / '-' del fuego 3                         | local y remoto  |
 * | t          | reloj (temporizador)                          | local y remoto  |
 * | b          | bloqueo                                       | local y remoto  |
 * | x          | apagado                                       | local y remoto  |
 * | 1 / 2 / 3  | conmuta el sensor de olla del fuego 1 / 2 / 3 | solo local      |
 * | p / o      | pulsar / soltar el boton de bloqueo (A1)      | local y remoto  |
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#ifndef MAPA_TECLAS_H_
#define MAPA_TECLAS_H_

#include <stdbool.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Numero de fuegos de la placa. */
#define MAPA_NUM_FUEGOS 3

/** @brief Caracter de cada tecla. */
typedef enum {
    TECLA_MAS_F1      = 'q', /**< '+' del fuego 1. */
    TECLA_MENOS_F1    = 'a', /**< '-' del fuego 1. */
    TECLA_MAS_F2      = 'w', /**< '+' del fuego 2. */
    TECLA_MENOS_F2    = 's', /**< '-' del fuego 2. */
    TECLA_MAS_F3      = 'e', /**< '+' del fuego 3. */
    TECLA_MENOS_F3    = 'd', /**< '-' del fuego 3. */
    TECLA_RELOJ       = 't', /**< Boton del reloj (temporizador). */
    TECLA_BLOQUEO     = 'b', /**< Boton de bloqueo (pulsacion simple). */
    TECLA_APAGAR      = 'x', /**< Boton de apagado. */
    TECLA_OLLA_F1     = '1', /**< Conmuta el sensor de olla del fuego 1 (solo local). */
    TECLA_OLLA_F2     = '2', /**< Conmuta el sensor de olla del fuego 2 (solo local). */
    TECLA_OLLA_F3     = '3', /**< Conmuta el sensor de olla del fuego 3 (solo local). */
    TECLA_PULSAR_BLOQ = 'p', /**< Pulsa el boton de bloqueo (ampliacion A1). */
    TECLA_SOLTAR_BLOQ = 'o'  /**< Suelta el boton de bloqueo (ampliacion A1). */
} T_TECLA;

/**
 * @brief Indica si @p c es un boton de la placa (no un sensor de olla).
 *
 * Los botones pueden llegar del teclado local o del control remoto.
 * @param[in] c Caracter leido.
 * @return true si es uno de los botones del mapa.
 */
bool Tecla_EsBoton(int c);

/**
 * @brief Indica si @p c es '+' o '-' de un fuego.
 * @param[in]  c     Caracter leido.
 * @param[out] fuego Fuego (1 a 3), si la tecla lo es. Puede ser NULL.
 * @param[out] mas   true para '+', false para '-', si la tecla lo es. Puede ser NULL.
 * @return true si es '+' o '-' de un fuego.
 */
bool Tecla_EsMasMenos(int c, int *fuego, bool *mas);

/**
 * @brief Indica si @p c conmuta un sensor de olla (solo teclado local).
 * @param[in]  c     Caracter leido.
 * @param[out] fuego Fuego (1 a 3), si la tecla lo es. Puede ser NULL.
 * @return true si es una tecla de sensor de olla.
 */
bool Tecla_EsSensorOlla(int c, int *fuego);

/**
 * @brief Descripcion breve de una tecla, para la ayuda y las trazas.
 * @param[in] c Caracter.
 * @return Cadena constante (nunca NULL); "desconocida" si no esta en el mapa.
 */
const char *Tecla_Descripcion(int c);

/**
 * @brief Escribe la tabla de teclas en @p flujo.
 * @param[in] flujo   Flujo de salida (por ejemplo stdout).
 * @param[in] remoto  true para omitir las teclas que solo valen en local.
 */
void Tecla_ImprimirAyuda(FILE *flujo, bool remoto);

#ifdef __cplusplus
}
#endif

#endif /* MAPA_TECLAS_H_ */
