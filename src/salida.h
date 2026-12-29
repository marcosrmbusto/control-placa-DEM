/**
 * @file salida.h
 * @brief Linea de estado de la placa (codigo proporcionado).
 *
 * La placa y el control remoto muestran una linea por cada cambio, con campos
 * clave=valor y como mucho SALIDA_LONGITUD_MAX caracteres:
 *
 * @code
 * t=012300 F1=5 F2=F F3=45 T1=00 T2=12 T3=45 TM=12 L1=0 L2=2 L3=1 SEL=3 SIR=0 BLQ=0 W1=1 W2=0 W3=1
 * @endcode
 *
 * | Campo  | Significado                                                       |
 * |--------|-------------------------------------------------------------------|
 * | t      | tiempo desde el arranque, en ticks de 100 ms                      |
 * | F1-F3  | indicador: potencia 0-9, F (falta olla) o el tiempo en programacion |
 * | T1-T3  | minutos programados en cada fuego (0 si no esta temporizado)      |
 * | TM     | tiempo restante del temporizador que antes vence                  |
 * | L1-L3  | led: 0 apagado, 1 fijo, 2 parpadeando                             |
 * | SEL    | fuego en programacion (0 si ninguno)                              |
 * | SIR    | aviso sonoro (0 o 1)                                              |
 * | BLQ    | bloqueo del teclado (0 o 1)                                       |
 * | W1-W3  | estado, bajo o alto, de cada senal PWM                            |
 *
 * El formato es facil de analizar con sed, grep o awk; por ejemplo, para
 * quitar los campos W de una traza:  sed 's/ W1=.*$//'
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#ifndef SALIDA_H_
#define SALIDA_H_

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SALIDA_NUM_FUEGOS    3    /**< Numero de fuegos. */
#define SALIDA_LONGITUD_MAX  120  /**< Caracteres maximos de una linea (sin '\0'). */
#define SALIDA_TAM_BUFFER    (SALIDA_LONGITUD_MAX + 1) /**< Buffer para una linea. */
#define SALIDA_INDICADOR_F   (-1) /**< Valor del indicador que se muestra como 'F'. */
#define SALIDA_TIEMPO_MAX    90   /**< Minutos maximos de un temporizador. */

/** @brief Valores del led de un fuego. */
typedef enum {
    SALIDA_LED_APAGADO = 0, /**< Fuego no temporizado. */
    SALIDA_LED_FIJO = 1,    /**< Temporizado, no es el que antes vence. */
    SALIDA_LED_PARPADEO = 2 /**< Temporizado y es (uno de) los que antes vencen. */
} T_SALIDA_LED;

/** @brief Campos de una linea de estado. Indices de fuego: 0 a 2 (fuegos 1 a 3). */
typedef struct {
    unsigned long t;                   /**< Ticks de 100 ms desde el arranque. */
    int indicador[SALIDA_NUM_FUEGOS];  /**< 0-90 o SALIDA_INDICADOR_F. */
    int tiempo[SALIDA_NUM_FUEGOS];     /**< Minutos programados, 0-90. */
    int tm;                            /**< Tiempo minimo, 0-90. */
    int led[SALIDA_NUM_FUEGOS];        /**< T_SALIDA_LED. */
    int sel;                           /**< Fuego en programacion, 0-3. */
    int sir;                           /**< Aviso sonoro, 0 o 1. */
    int blq;                           /**< Bloqueo del teclado, 0 o 1. */
    int w[SALIDA_NUM_FUEGOS];          /**< PWM, 0 (bajo) o 1 (alto). */
} T_SALIDA;

/**
 * @brief Escribe la linea de estado (sin salto de linea) en @p buffer.
 * @param[in]  s       Campos. No debe ser NULL.
 * @param[out] buffer  Destino; conviene que tenga SALIDA_TAM_BUFFER bytes.
 * @param[in]  tam     Tamano de @p buffer.
 * @return Numero de caracteres escritos (sin '\0'), o -1 si algun campo esta
 *         fuera de rango, el buffer es insuficiente o la linea superaria
 *         SALIDA_LONGITUD_MAX caracteres.
 */
int Salida_Formatear(const T_SALIDA *s, char *buffer, size_t tam);

/**
 * @brief Compara dos lineas de estado sin tener en cuenta el tiempo @c t.
 *
 * Sirve para emitir una linea solo cuando algo cambia.
 * @param[in] a      Primer estado.
 * @param[in] b      Segundo estado.
 * @param[in] con_w  false para no comparar tampoco los campos W (por ejemplo en
 *                   el modo de prueba, donde la PWM no interviene).
 * @return true si coinciden todos los campos comparados.
 */
bool Salida_Iguales(const T_SALIDA *a, const T_SALIDA *b, bool con_w);

#ifdef __cplusplus
}
#endif

#endif /* SALIDA_H_ */
