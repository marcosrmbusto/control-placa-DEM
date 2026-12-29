/**
 * @file terminal.h
 * @brief Lectura de teclas sin pulsar Return (codigo proporcionado).
 *
 * Normalmente el terminal trabaja en modo canonico: guarda lo que se escribe
 * hasta que se pulsa Return (para poder corregir con la tecla de borrar) y lo
 * muestra en pantalla (eco). Terminal_ModoTeclas desactiva las dos cosas,
 * asi que read() devuelve cada tecla en cuanto se pulsa y sin eco.
 *
 * Ctrl-C sigue generando SIGINT (no se toca ISIG): el programa puede
 * terminar de forma ordenada al recibirla.
 *
 * El modo original se restaura con Terminal_Restaurar, que tambien se
 * registra con atexit: se restaura aunque el programa termine con exit()
 * (por ejemplo, desde Error_Fatal). Si el programa muere por una senal no
 * atendida, el terminal queda sin eco: se arregla con la orden 'reset' o
 * 'stty sane'.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#ifndef TERMINAL_H_
#define TERMINAL_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Pone la entrada estandar en modo de teclas: sin esperar a Return y sin eco.
 * @return true si se ha cambiado el modo; false si la entrada estandar no es
 *         un terminal (por ejemplo, si se redirige desde un fichero) o hay un
 *         error. En ese caso no se cambia nada y read() funciona como siempre.
 */
bool Terminal_ModoTeclas(void);

/** @brief Restaura el modo que tenia el terminal. Se puede llamar varias veces. */
void Terminal_Restaurar(void);

#ifdef __cplusplus
}
#endif

#endif /* TERMINAL_H_ */
