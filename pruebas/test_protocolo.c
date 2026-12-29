/**
 * @file test_protocolo.c
 * @brief Pruebas del protocolo UDP (codigo proporcionado).
 *
 * Termina con 0 si todo es correcto y con 1 si falla alguna comprobacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "protocolo.h"
#include "prueba.h"

#include <string.h>

/* El ejemplo de la documentacion: la tecla 'q' con seq = 1. */
static void Prueba_Ejemplo(void) {
    static const uint8_t esperado[] = {
        0x50, 0x49, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x3D, 0xB3, 0x71
    };
    uint8_t buf[PROTOCOLO_TAM_MAX];
    T_MENSAJE m;
    int n = Protocolo_CodificarTecla(1, 'q', buf, sizeof(buf));

    PRUEBA(n == (int)sizeof(esperado));
    PRUEBA(memcmp(buf, esperado, sizeof(esperado)) == 0);
    PRUEBA(Protocolo_Checksum(buf, (size_t)n) == 0);   /* receptor: 0 si es correcto */
    PRUEBA(Protocolo_Decodificar(buf, (size_t)n, &m) == PROTOCOLO_OK);
    PRUEBA(m.tipo == PROTOCOLO_TECLA && m.seq == 1 && m.tecla == 'q');

    buf[12] = 's';                                      /* 0x71 -> 0x73 */
    PRUEBA(Protocolo_Checksum(buf, (size_t)n) == 0xFDFF);
    PRUEBA(Protocolo_Decodificar(buf, (size_t)n, &m) == PROTOCOLO_ERR_CHECKSUM);
}

static void Prueba_Checksum(void) {
    static const uint8_t par[] = { 0xC2, 0x4C, 0x71, 0x00 };   /* plegado: 0x334D */
    static const uint8_t impar[] = { 0xC2, 0x4C, 0x71 };       /* el relleno no cambia nada */

    PRUEBA(Protocolo_Checksum(par, sizeof(par)) == (uint16_t)~0x334Du);
    PRUEBA(Protocolo_Checksum(impar, sizeof(impar)) == (uint16_t)~0x334Du);
    PRUEBA(Protocolo_Checksum(NULL, 0) == 0xFFFF);
}

static void Prueba_Estado(void) {
    const char *linea = "t=012300 F1=5 F2=F F3=45 T1=00 T2=12 T3=45 TM=12 L1=0 L2=2 L3=1 SEL=3 SIR=0 BLQ=0 W1=1 W2=0 W3=1";
    char larga[SALIDA_LONGITUD_MAX + 2];
    uint8_t buf[PROTOCOLO_TAM_MAX];
    T_MENSAJE m;
    int n = Protocolo_CodificarEstado(0xFFFFFFFFu, linea, buf, sizeof(buf));

    PRUEBA(n == (int)(PROTOCOLO_TAM_CABECERA + strlen(linea)));
    PRUEBA(buf[8] == 0 && buf[9] == strlen(linea));    /* len en orden de red */
    PRUEBA(Protocolo_Decodificar(buf, (size_t)n, &m) == PROTOCOLO_OK);
    PRUEBA(m.tipo == PROTOCOLO_ESTADO && m.seq == 0xFFFFFFFFu && strcmp(m.linea, linea) == 0);

    /* La linea mas larga cabe justo en PROTOCOLO_TAM_MAX; una mas, no. */
    memset(larga, 'x', SALIDA_LONGITUD_MAX);
    larga[SALIDA_LONGITUD_MAX] = '\0';
    PRUEBA(Protocolo_CodificarEstado(1, larga, buf, sizeof(buf)) == PROTOCOLO_TAM_MAX);
    larga[SALIDA_LONGITUD_MAX] = 'x';
    larga[SALIDA_LONGITUD_MAX + 1] = '\0';
    PRUEBA(Protocolo_CodificarEstado(1, larga, buf, sizeof(buf)) == -1);

    PRUEBA(Protocolo_CodificarEstado(1, "", buf, sizeof(buf)) == -1);
    PRUEBA(Protocolo_CodificarEstado(1, "linea\n", buf, sizeof(buf)) == -1);
    PRUEBA(Protocolo_CodificarEstado(1, NULL, buf, sizeof(buf)) == -1);
    PRUEBA(Protocolo_CodificarEstado(1, "abc", buf, PROTOCOLO_TAM_CABECERA + 2) == -1);
    PRUEBA(Protocolo_CodificarTecla(1, '\n', buf, sizeof(buf)) == -1);
    PRUEBA(Protocolo_CodificarTecla(1, 'q', buf, PROTOCOLO_TAM_CABECERA) == -1);
}

/* Cada error de Protocolo_Decodificar, sobre una copia de un datagrama correcto. */
static void Prueba_Errores(void) {
    uint8_t bueno[PROTOCOLO_TAM_MAX + 1];
    uint8_t buf[PROTOCOLO_TAM_MAX + 1];
    T_MENSAJE m;
    int n = Protocolo_CodificarEstado(7, "abc", bueno, sizeof(bueno));
    size_t t = (size_t)n;

    PRUEBA(Protocolo_Decodificar(bueno, PROTOCOLO_TAM_CABECERA - 1, &m) == PROTOCOLO_ERR_CORTO);

    memcpy(buf, bueno, t);
    buf[1] = 'X';
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_IDENTIFICADOR);

    memcpy(buf, bueno, t);
    buf[2] = 2;
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_VERSION);

    memcpy(buf, bueno, t);
    buf[3] = 9;
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_TIPO);

    /* Truncado (recvfrom con un buffer pequeno) y con un byte de mas. */
    PRUEBA(Protocolo_Decodificar(bueno, t - 1, &m) == PROTOCOLO_ERR_LONGITUD);
    memcpy(buf, bueno, t);
    buf[t] = 'z';
    PRUEBA(Protocolo_Decodificar(buf, t + 1, &m) == PROTOCOLO_ERR_LONGITUD);

    /* Una tecla con len 3: la longitud cuadra con lo recibido, pero no vale para el tipo. */
    memcpy(buf, bueno, t);
    buf[3] = PROTOCOLO_TECLA;
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_CONTENIDO);

    /* Contenido no imprimible. */
    memcpy(buf, bueno, t);
    buf[PROTOCOLO_TAM_CABECERA] = '\n';
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_CONTENIDO);

    /* Un bit cambiado en seq: solo lo detecta el checksum. */
    memcpy(buf, bueno, t);
    buf[7] ^= 0x10;
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_ERR_CHECKSUM);

    /* Limite conocido: intercambiar dos palabras de 16 bits no se detecta. */
    memcpy(buf, bueno, t);
    buf[4] = bueno[6]; buf[5] = bueno[7]; buf[6] = bueno[4]; buf[7] = bueno[5];
    PRUEBA(Protocolo_Decodificar(buf, t, &m) == PROTOCOLO_OK && m.seq == 0x00070000u);

    PRUEBA(Protocolo_Decodificar(bueno, t, &m) == PROTOCOLO_OK);
    PRUEBA(strcmp(Protocolo_Error(PROTOCOLO_ERR_CHECKSUM), "checksum incorrecto") == 0);
}

static void Prueba_Secuencia(void) {
    PRUEBA(Protocolo_EsNuevo(12345, 0, false));            /* el primero */
    PRUEBA(Protocolo_EsNuevo(101, 100, true));             /* el siguiente */
    PRUEBA(Protocolo_EsNuevo(150, 100, true));             /* se perdieron algunos */
    PRUEBA(!Protocolo_EsNuevo(100, 100, true));            /* repetido */
    PRUEBA(!Protocolo_EsNuevo(99, 100, true));             /* atrasado */
    PRUEBA(!Protocolo_EsNuevo(100 - PROTOCOLO_VENTANA + 1, 100, true));
    PRUEBA(Protocolo_EsNuevo(0, 0xFFFFFFFFu, true));       /* el contador da la vuelta */
    PRUEBA(!Protocolo_EsNuevo(0xFFFFFFFFu, 0, true));      /* atrasado a traves de la vuelta */
    PRUEBA(Protocolo_EsNuevo(0x80000000u, 100, true));     /* otra ejecucion del emisor */
    PRUEBA(Protocolo_SecuenciaInicial() != Protocolo_SecuenciaInicial() ||
           Protocolo_SecuenciaInicial() != Protocolo_SecuenciaInicial());
}

int main(void) {
    Prueba_Ejemplo();
    Prueba_Checksum();
    Prueba_Estado();
    Prueba_Errores();
    Prueba_Secuencia();
    return Prueba_Resumen("test_protocolo");
}
