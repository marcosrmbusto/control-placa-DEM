/**
 * @file protocolo.c
 * @brief Protocolo UDP entre la placa y el control remoto: implementacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "protocolo.h"

#include <string.h>
#include <time.h>
#include <unistd.h>

/* Posiciones de los campos en la cabecera (ver protocolo.h). */
#define OFF_ID         0
#define OFF_VERSION    2
#define OFF_TIPO       3
#define OFF_SEQ        4
#define OFF_LEN        8
#define OFF_CSUM       10
#define OFF_CONTENIDO  PROTOCOLO_TAM_CABECERA

/* Escritura y lectura de enteros en orden de red (big-endian), byte a byte:
 * el mismo codigo vale en cualquier procesador. Equivalen a htons/htonl y
 * ntohs/ntohl seguidos de una copia al buffer. */
static void Poner16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xFFu);
}

static void Poner32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8) & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
}

static uint16_t Leer16(const uint8_t *p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

static uint32_t Leer32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static bool EsImprimible(uint8_t c) {
    return (c >= ' ') && (c <= '~');    /* ASCII imprimible, sin depender del locale */
}

uint16_t Protocolo_Checksum(const uint8_t *b, size_t n) {
    uint32_t suma = 0;
    size_t i;

    for (i = 0; i + 1 < n; i += 2) {
        suma += ((uint32_t)b[i] << 8) | b[i + 1];      /* palabra big-endian */
    }
    if ((n % 2) != 0) {
        suma += (uint32_t)b[n - 1] << 8;                /* relleno con un byte 0 */
    }
    while ((suma >> 16) != 0) {
        suma = (suma & 0xFFFFu) + (suma >> 16);         /* acarreo circular */
    }
    return (uint16_t)(~suma & 0xFFFFu);
}

/* Cabecera, contenido y checksum. Devuelve los bytes escritos o -1. */
static int Codificar(T_PROTOCOLO_TIPO tipo, uint32_t seq, const uint8_t *contenido, size_t len,
                     uint8_t *buf, size_t tam) {
    size_t total = PROTOCOLO_TAM_CABECERA + len;

    if ((buf == NULL) || (total > tam)) {
        return -1;
    }
    buf[OFF_ID] = PROTOCOLO_ID_0;
    buf[OFF_ID + 1] = PROTOCOLO_ID_1;
    buf[OFF_VERSION] = PROTOCOLO_VERSION;
    buf[OFF_TIPO] = (uint8_t)tipo;
    Poner32(&buf[OFF_SEQ], seq);
    Poner16(&buf[OFF_LEN], (uint16_t)len);
    Poner16(&buf[OFF_CSUM], 0);                         /* a 0 mientras se calcula */
    memcpy(&buf[OFF_CONTENIDO], contenido, len);
    Poner16(&buf[OFF_CSUM], Protocolo_Checksum(buf, total));
    return (int)total;
}

int Protocolo_CodificarTecla(uint32_t seq, char tecla, uint8_t *buf, size_t tam) {
    uint8_t c = (uint8_t)tecla;

    if (!EsImprimible(c)) {
        return -1;
    }
    return Codificar(PROTOCOLO_TECLA, seq, &c, 1, buf, tam);
}

int Protocolo_CodificarEstado(uint32_t seq, const char *linea, uint8_t *buf, size_t tam) {
    size_t len, i;

    if (linea == NULL) {
        return -1;
    }
    len = strlen(linea);
    if ((len == 0) || (len > SALIDA_LONGITUD_MAX)) {
        return -1;
    }
    for (i = 0; i < len; i++) {
        if (!EsImprimible((uint8_t)linea[i])) {
            return -1;
        }
    }
    return Codificar(PROTOCOLO_ESTADO, seq, (const uint8_t *)linea, len, buf, tam);
}

T_PROTOCOLO_ERROR Protocolo_Decodificar(const uint8_t *buf, size_t n, T_MENSAJE *m) {
    size_t len, i;
    uint8_t tipo;

    if ((buf == NULL) || (m == NULL) || (n < PROTOCOLO_TAM_CABECERA)) {
        return PROTOCOLO_ERR_CORTO;
    }
    if ((buf[OFF_ID] != PROTOCOLO_ID_0) || (buf[OFF_ID + 1] != PROTOCOLO_ID_1)) {
        return PROTOCOLO_ERR_IDENTIFICADOR;
    }
    if (buf[OFF_VERSION] != PROTOCOLO_VERSION) {
        return PROTOCOLO_ERR_VERSION;
    }
    tipo = buf[OFF_TIPO];
    if ((tipo != PROTOCOLO_TECLA) && (tipo != PROTOCOLO_ESTADO)) {
        return PROTOCOLO_ERR_TIPO;
    }
    /* len antes que el checksum: con un len erroneo se sumarian bytes ajenos. */
    len = Leer16(&buf[OFF_LEN]);
    if (PROTOCOLO_TAM_CABECERA + len != n) {
        return PROTOCOLO_ERR_LONGITUD;
    }
    if ((tipo == PROTOCOLO_TECLA) ? (len != 1) : ((len == 0) || (len > SALIDA_LONGITUD_MAX))) {
        return PROTOCOLO_ERR_CONTENIDO;
    }
    for (i = 0; i < len; i++) {
        if (!EsImprimible(buf[OFF_CONTENIDO + i])) {
            return PROTOCOLO_ERR_CONTENIDO;
        }
    }
    if (Protocolo_Checksum(buf, n) != 0) {             /* con csum dentro: 0 si es correcto */
        return PROTOCOLO_ERR_CHECKSUM;
    }

    memset(m, 0, sizeof(*m));
    m->tipo = (T_PROTOCOLO_TIPO)tipo;
    m->seq = Leer32(&buf[OFF_SEQ]);
    if (tipo == PROTOCOLO_TECLA) {
        m->tecla = (char)buf[OFF_CONTENIDO];
    } else {
        memcpy(m->linea, &buf[OFF_CONTENIDO], len);    /* el memset deja el '\0' */
    }
    return PROTOCOLO_OK;
}

bool Protocolo_EsNuevo(uint32_t seq, uint32_t ultimo, bool hay_ultimo) {
    uint32_t atras = ultimo - seq;      /* modulo 2^32: vale aunque el contador de la vuelta */

    return !hay_ultimo || (atras >= PROTOCOLO_VENTANA);
}

uint32_t Protocolo_SecuenciaInicial(void) {
    struct timespec ahora;
    uint32_t semilla = (uint32_t)getpid();

    if (clock_gettime(CLOCK_REALTIME, &ahora) == 0) {
        semilla ^= (uint32_t)ahora.tv_nsec ^ ((uint32_t)ahora.tv_sec << 16);
    }
    /* Mezcla de bits (xorshift) para que valores de partida parecidos no den
     * numeros de secuencia parecidos. */
    semilla ^= semilla << 13;
    semilla ^= semilla >> 17;
    semilla ^= semilla << 5;
    return semilla;
}

const char *Protocolo_Error(T_PROTOCOLO_ERROR error) {
    switch (error) {
        case PROTOCOLO_OK:                 return "correcto";
        case PROTOCOLO_ERR_CORTO:          return "mas corto que la cabecera";
        case PROTOCOLO_ERR_IDENTIFICADOR:  return "no es de este protocolo";
        case PROTOCOLO_ERR_VERSION:        return "version desconocida";
        case PROTOCOLO_ERR_TIPO:           return "tipo desconocido";
        case PROTOCOLO_ERR_LONGITUD:       return "len no coincide con lo recibido";
        case PROTOCOLO_ERR_CONTENIDO:      return "contenido no valido para el tipo";
        case PROTOCOLO_ERR_CHECKSUM:       return "checksum incorrecto";
        default:                           return "error desconocido";
    }
}
