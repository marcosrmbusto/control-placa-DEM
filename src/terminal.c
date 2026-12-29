/**
 * @file terminal.c
 * @brief Lectura de teclas sin pulsar Return: implementacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "terminal.h"

#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

static struct termios original;     /* modo que habia al empezar */
static bool cambiado = false;
static bool registrado = false;

bool Terminal_ModoTeclas(void) {
    struct termios teclas;

    if (cambiado) {
        return true;
    }
    if (!isatty(STDIN_FILENO) || (tcgetattr(STDIN_FILENO, &original) != 0)) {
        return false;
    }
    teclas = original;
    teclas.c_lflag &= (tcflag_t)~(ICANON | ECHO);  /* sin esperar a Return, sin eco */
    teclas.c_cc[VMIN] = 1;                          /* read() vuelve con 1 byte */
    teclas.c_cc[VTIME] = 0;                         /* sin plazo */
    if (tcsetattr(STDIN_FILENO, TCSANOW, &teclas) != 0) {
        return false;
    }
    cambiado = true;
    if (!registrado && (atexit(Terminal_Restaurar) == 0)) {
        registrado = true;
    }
    return true;
}

void Terminal_Restaurar(void) {
    if (cambiado) {
        (void)tcsetattr(STDIN_FILENO, TCSANOW, &original);
        cambiado = false;
    }
}
