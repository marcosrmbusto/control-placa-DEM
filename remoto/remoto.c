/**
 * @file remoto.c
 * @brief Control remoto de la placa (codigo proporcionado).
 *
 * Simula, por ejemplo, un telefono: envia a la placa las teclas que se pulsan
 * y muestra cada linea de estado que recibe de ella, con el protocolo de
 * protocolo.h sobre UDP.
 *
 * Uso:
 * @code
 * remoto [-u puerto_local] [-r direccion:puerto_placa]
 * @endcode
 * Por defecto escucha en el puerto 50001 y la placa esta en 127.0.0.1:50000.
 * Termina con Ctrl-C o Ctrl-D. La tecla de apagado (x) apaga la placa, no el
 * remoto.
 *
 * Estructura (un solo hilo):
 * - Un socket UDP enlazado (bind) al puerto local: por el recibe las lineas
 *   de estado y por el envia las teclas (sendto con la direccion de la placa).
 * - select espera a la vez el teclado y el socket, sin hilos: vuelve cuando
 *   hay algo que leer en cualquiera de los dos.
 * - Ctrl-C: el manejador de SIGINT solo activa una bandera (volatile
 *   sig_atomic_t, lo unico que se puede tocar con seguridad en un manejador).
 *   La senal interrumpe select (EINTR, porque no se usa SA_RESTART) y el
 *   bucle ve la bandera y termina restaurando el terminal.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "mapa_teclas.h"
#include "protocolo.h"
#include "terminal.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define CTRL_D 4    /* sin modo canonico, Ctrl-D llega como un caracter mas */

static volatile sig_atomic_t terminar = 0;

static void Manejador(int senal) {
    (void)senal;
    terminar = 1;
}

static void Uso(const char *programa) {
    fprintf(stderr, "Uso: %s [-u puerto_local] [-r direccion:puerto_placa]\n", programa);
}

static bool LeerPuerto(const char *texto, uint16_t *puerto) {
    char *fin;
    long v;

    errno = 0;
    v = strtol(texto, &fin, 10);
    if ((errno != 0) || (fin == texto) || (*fin != '\0') || (v < 1) || (v > 65535)) {
        return false;
    }
    *puerto = (uint16_t)v;
    return true;
}

/* -r direccion:puerto -> struct sockaddr_in. */
static bool LeerDireccion(const char *texto, struct sockaddr_in *dir) {
    char ip[64];
    const char *dos_puntos = strrchr(texto, ':');
    uint16_t puerto;
    size_t n;

    if (dos_puntos == NULL) {
        return false;
    }
    n = (size_t)(dos_puntos - texto);
    if ((n == 0) || (n >= sizeof(ip)) || !LeerPuerto(dos_puntos + 1, &puerto)) {
        return false;
    }
    memcpy(ip, texto, n);
    ip[n] = '\0';
    memset(dir, 0, sizeof(*dir));
    dir->sin_family = AF_INET;
    dir->sin_port = htons(puerto);                  /* orden de red */
    return inet_pton(AF_INET, ip, &dir->sin_addr) == 1;
}

/* Socket UDP enlazado al puerto local, en todas las interfaces. */
static int AbrirSocket(uint16_t puerto) {
    struct sockaddr_in local;
    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        perror("socket");
        return -1;
    }
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_port = htons(puerto);
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (const struct sockaddr *)&local, sizeof(local)) != 0) {
        fprintf(stderr, "bind al puerto %u: %s (pruebe con -u)\n", puerto, strerror(errno));
        close(sock);
        return -1;
    }
    return sock;
}

/* Envia una tecla a la placa. */
static void EnviarTecla(int sock, const struct sockaddr_in *placa, uint32_t *seq, char tecla) {
    uint8_t datagrama[PROTOCOLO_TAM_MAX];
    int n = Protocolo_CodificarTecla((*seq)++, tecla, datagrama, sizeof(datagrama));

    if ((n > 0) &&
        (sendto(sock, datagrama, (size_t)n, 0, (const struct sockaddr *)placa, sizeof(*placa)) < 0) &&
        (errno != ECONNREFUSED)) {      /* la placa no esta en marcha: no es un error */
        perror("sendto");
    }
}

/* Recibe un datagrama y, si es una linea de estado nueva, la muestra. */
static void RecibirEstado(int sock, uint32_t *ultimo, bool *hay_ultimo) {
    uint8_t datagrama[PROTOCOLO_TAM_MAX + 1];       /* +1: detecta los que no caben */
    ssize_t n = recvfrom(sock, datagrama, sizeof(datagrama), 0, NULL, NULL);
    T_PROTOCOLO_ERROR error;
    T_MENSAJE m;

    if (n < 0) {
        if ((errno != EINTR) && (errno != ECONNREFUSED)) {
            perror("recvfrom");
        }
        return;
    }
    error = Protocolo_Decodificar(datagrama, (size_t)n, &m);
    if (error != PROTOCOLO_OK) {
        fprintf(stderr, "aviso: datagrama descartado: %s\n", Protocolo_Error(error));
        return;
    }
    if ((m.tipo != PROTOCOLO_ESTADO) || !Protocolo_EsNuevo(m.seq, *ultimo, *hay_ultimo)) {
        return;                         /* no es una linea, o es repetida o atrasada */
    }
    *ultimo = m.seq;
    *hay_ultimo = true;
    printf("%s\n", m.linea);
    fflush(stdout);
}

int main(int argc, char *argv[]) {
    struct sockaddr_in placa;
    struct sigaction accion;
    uint16_t puerto = PROTOCOLO_PUERTO_REMOTO;
    uint32_t seq = Protocolo_SecuenciaInicial();
    uint32_t ultimo = 0;
    bool hay_ultimo = false;
    bool teclado = true;
    int sock, opcion;

    /* Direccion de la placa por defecto. */
    memset(&placa, 0, sizeof(placa));
    placa.sin_family = AF_INET;
    placa.sin_port = htons(PROTOCOLO_PUERTO_PLACA);
    (void)inet_pton(AF_INET, PROTOCOLO_DIRECCION, &placa.sin_addr);
    while ((opcion = getopt(argc, argv, "u:r:h")) != -1) {
        if ((opcion == 'u') && LeerPuerto(optarg, &puerto)) {
            continue;
        }
        if ((opcion == 'r') && LeerDireccion(optarg, &placa)) {
            continue;
        }
        Uso(argv[0]);
        return 1;
    }
    if (optind != argc) {
        Uso(argv[0]);
        return 1;
    }

    /* Ctrl-C y SIGTERM: solo una bandera. Sin SA_RESTART, select vuelve con EINTR. */
    memset(&accion, 0, sizeof(accion));
    accion.sa_handler = Manejador;
    sigemptyset(&accion.sa_mask);
    accion.sa_flags = 0;
    if ((sigaction(SIGINT, &accion, NULL) != 0) || (sigaction(SIGTERM, &accion, NULL) != 0)) {
        perror("sigaction");
        return 1;
    }

    sock = AbrirSocket(puerto);
    if (sock < 0) {
        return 1;
    }
    (void)Terminal_ModoTeclas();
    Tecla_ImprimirAyuda(stderr, true);
    fprintf(stderr, "Ctrl-C o Ctrl-D: salir del remoto.\n");

    while (!terminar) {
        fd_set lectura;
        int max = sock;

        FD_ZERO(&lectura);
        FD_SET(sock, &lectura);
        if (teclado) {
            FD_SET(STDIN_FILENO, &lectura);
            if (STDIN_FILENO > max) {
                max = STDIN_FILENO;
            }
        }
        if (select(max + 1, &lectura, NULL, NULL, NULL) < 0) {
            if (errno == EINTR) {
                continue;               /* una senal: el bucle mira la bandera */
            }
            perror("select");
            break;
        }
        if (teclado && FD_ISSET(STDIN_FILENO, &lectura)) {
            unsigned char c;
            ssize_t n = read(STDIN_FILENO, &c, 1);

            if ((n == 0) || ((n == 1) && (c == CTRL_D))) {
                teclado = false;        /* fin de la entrada: se sigue mostrando la placa */
                if (n == 1) {
                    break;              /* Ctrl-D en el terminal: salir */
                }
            } else if (n < 0) {
                if (errno != EINTR) {
                    perror("read");
                    break;
                }
            } else if (Tecla_EsBoton(c)) {
                EnviarTecla(sock, &placa, &seq, (char)c);
            }
        }
        if (FD_ISSET(sock, &lectura)) {
            RecibirEstado(sock, &ultimo, &hay_ultimo);
        }
    }

    close(sock);
    Terminal_Restaurar();
    return 0;
}
