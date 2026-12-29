/**
 * @file protocolo.h
 * @brief Protocolo UDP entre la placa y el control remoto (codigo proporcionado).
 *
 * El control remoto envia a la placa las teclas pulsadas y la placa le envia
 * cada linea de estado. Cada mensaje viaja en un datagrama UDP con una
 * cabecera binaria fija de 12 bytes seguida del contenido:
 *
 * @code
 * offset  0       2      3      4          8       10      12
 *         +-------+------+------+----------+-------+-------+-----------------+
 *         | 'P''I'| ver  | tipo |   seq    |  len  | csum  | contenido       |
 *         +-------+------+------+----------+-------+-------+-----------------+
 * bytes       2      1      1        4         2       2      len
 * @endcode
 *
 * | Campo     | Significado                                                  |
 * |-----------|--------------------------------------------------------------|
 * | 'P' 'I'   | identificador del protocolo (dos caracteres ASCII)           |
 * | ver       | version del protocolo: PROTOCOLO_VERSION                     |
 * | tipo      | T_PROTOCOLO_TIPO: tecla (remoto -> placa) o estado (placa -> remoto) |
 * | seq       | numero de secuencia del emisor                               |
 * | len       | bytes de contenido                                           |
 * | csum      | checksum de Internet (RFC 1071) de todo el datagrama         |
 * | contenido | la tecla (1 byte) o la linea de estado (texto, sin '\\n' ni '\\0') |
 *
 * Los enteros de varios bytes van en **orden de red** (big-endian: primero
 * el byte mas significativo), sea cual sea el orden del procesador.
 *
 * @par Por que no se envia un struct
 * Un struct de C puede llevar bytes de relleno entre campos (padding), que
 * dependen del compilador, y sus enteros estan en el orden de bytes del
 * procesador. Enviar un struct tal cual solo funciona si emisor y receptor
 * se compilaron igual y en la misma arquitectura. Por eso el datagrama se
 * construye y se lee byte a byte en un buffer (Protocolo_Codificar* y
 * Protocolo_Decodificar), con el orden de bytes explicito.
 *
 * @par Por que cada campo esta donde esta
 * Cada campo va antes de todo lo que depende de el, de modo que el receptor
 * valida de izquierda a derecha y descarta el datagrama en cuanto algo falla:
 * - El identificador va primero: es lo que dice "esto es de mi protocolo".
 *   Cualquier otro datagrama que llegue al puerto (un nc de prueba, el
 *   remoto de otro grupo) se descarta con dos comparaciones. Al ser ASCII se
 *   reconoce a simple vista en un volcado hexadecimal o en tcpdump.
 * - La version va justo despues porque define como se interpreta el resto.
 *   Un receptor antiguo debe poder leerla sin conocer el formato nuevo: en
 *   todas las versiones tiene que estar en el mismo sitio, al principio.
 * - El tipo dice que contenido viene; con la version, rellena hasta el
 *   offset 4.
 * - seq, de 4 bytes, queda en un offset multiplo de 4 (su alineacion
 *   natural). El codigo no necesita la alineacion, porque lee byte a byte,
 *   pero el volcado se lee por palabras limpias, como las cabeceras de IP,
 *   TCP y UDP.
 * - len va en la parte fija, en un offset conocido y antes del contenido,
 *   porque es lo que dice cuanto contenido hay (ver mas abajo).
 * - csum va en un offset par porque el checksum suma palabras de 16 bits y
 *   el campo tiene que coincidir con una de ellas. Va en la cabecera, y no
 *   al final, para que su posicion no dependa de la longitud del contenido.
 * - La cabecera mide 12 bytes, multiplo de 4: el contenido empieza alineado.
 *
 * @par Por que hace falta len
 * UDP conserva los limites de los datagramas y recvfrom devuelve cuantos
 * bytes han llegado, asi que len parece redundante. No lo es:
 * - Si el buffer de recvfrom es mas pequeno que el datagrama, lo que no cabe
 *   se pierde en silencio y recvfrom devuelve el tamano del buffer. Con len
 *   el receptor comprueba que 12 + len sea exactamente lo recibido: si no,
 *   el datagrama esta truncado o lleva bytes de mas.
 * - El mensaje describe su propio tamano y no depende del transporte. Sobre
 *   TCP, que es un flujo de bytes sin limites entre mensajes, el receptor
 *   leeria los 12 bytes fijos, sacaria len y leeria exactamente len bytes
 *   mas: es la forma habitual de delimitar mensajes en un flujo.
 * - Se valida contra el tipo: una tecla tiene len 1 y una linea de estado,
 *   de 1 a SALIDA_LONGITUD_MAX.
 * len se comprueba contra el tamano recibido **antes** que el checksum: con
 * un len corrupto se sumarian bytes que no son del datagrama.
 *
 * @par Numero de secuencia
 * UDP no garantiza la entrega, ni el orden, ni que un datagrama no llegue
 * dos veces. Cada emisor numera sus datagramas (seq aumenta en 1 con cada
 * uno) y el receptor descarta los repetidos y los atrasados con
 * Protocolo_EsNuevo. El campo t de la linea de estado no sirve para esto:
 * varias lineas pueden tener el mismo t.
 * - El contador da la vuelta (despues de 0xFFFFFFFF viene 0): por eso no se
 *   compara con '<', sino con la diferencia modulo 2^32, como en TCP.
 * - Cada ejecucion empieza en un valor aleatorio (Protocolo_SecuenciaInicial),
 *   como el numero de secuencia inicial de TCP. Si el remoto se reinicia y
 *   empezara siempre en 0, la placa tomaria sus primeros datagramas por
 *   atrasados respecto a los de la ejecucion anterior y los descartaria.
 * - No hay confirmaciones ni retransmisiones: si se pierde una linea de
 *   estado, la siguiente la corrige; si se pierde una tecla, el usuario
 *   vuelve a pulsarla.
 *
 * @par Checksum
 * Es el checksum de Internet (RFC 1071), el mismo algoritmo que usan IP,
 * ICMP, UDP y TCP; el algoritmo se explica en Protocolo_Checksum.
 * **Es redundante**: la cabecera UDP ya lleva un checksum de 16 bits,
 * calculado con este mismo algoritmo sobre los datos, la cabecera UDP y
 * parte de la cabecera IP, y en 127.0.0.1 los datos no se corrompen. Se
 * incluye como ejemplo de como se valida un mensaje recibido; no quiere
 * decir que UDP no proteja los datos.
 *
 * @par Uso
 * Emisor:
 * @code
 * uint8_t datagrama[PROTOCOLO_TAM_MAX];
 * int n = Protocolo_CodificarEstado(seq++, linea, datagrama, sizeof(datagrama));
 * if (n > 0) sendto(sock, datagrama, (size_t)n, 0, (struct sockaddr *)&remoto, sizeof(remoto));
 * @endcode
 * Receptor:
 * @code
 * uint8_t datagrama[PROTOCOLO_TAM_MAX + 1];   // +1: detecta los que no caben
 * ssize_t n = recvfrom(sock, datagrama, sizeof(datagrama), 0, NULL, NULL);
 * T_MENSAJE m;
 * if (n >= 0 && Protocolo_Decodificar(datagrama, (size_t)n, &m) == PROTOCOLO_OK
 *     && Protocolo_EsNuevo(m.seq, ultimo, hay_ultimo)) {
 *     ultimo = m.seq; hay_ultimo = true;
 *     ... usar m.tecla o m.linea ...
 * }
 * @endcode
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include "salida.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOLO_PUERTO_PLACA   50000        /**< Puerto en el que escucha la placa. */
#define PROTOCOLO_PUERTO_REMOTO  50001        /**< Puerto en el que escucha el control remoto. */
#define PROTOCOLO_DIRECCION      "127.0.0.1"  /**< Direccion por defecto de los dos. */

#define PROTOCOLO_ID_0           'P'          /**< Primer byte del identificador. */
#define PROTOCOLO_ID_1           'I'          /**< Segundo byte del identificador. */
#define PROTOCOLO_VERSION        1            /**< Version de este formato. */
#define PROTOCOLO_TAM_CABECERA   12           /**< Bytes de la cabecera. */
/** @brief Tamano maximo de un datagrama (cabecera y la linea de estado mas larga). */
#define PROTOCOLO_TAM_MAX        (PROTOCOLO_TAM_CABECERA + SALIDA_LONGITUD_MAX)

/**
 * @brief Numero de secuencia por detras del ultimo recibido en el que un
 *        datagrama se considera repetido o atrasado (ver Protocolo_EsNuevo).
 */
#define PROTOCOLO_VENTANA        1024u

/** @brief Tipo de mensaje. */
typedef enum {
    PROTOCOLO_TECLA = 1,    /**< Remoto -> placa: una tecla (1 byte). */
    PROTOCOLO_ESTADO = 2    /**< Placa -> remoto: una linea de estado. */
} T_PROTOCOLO_TIPO;

/** @brief Resultado de Protocolo_Decodificar, en el orden en que se comprueba. */
typedef enum {
    PROTOCOLO_OK = 0,               /**< Datagrama correcto. */
    PROTOCOLO_ERR_CORTO,            /**< Menos bytes que la cabecera. */
    PROTOCOLO_ERR_IDENTIFICADOR,    /**< No empieza por 'P' 'I': no es de este protocolo. */
    PROTOCOLO_ERR_VERSION,          /**< Otra version del protocolo. */
    PROTOCOLO_ERR_TIPO,             /**< Tipo desconocido. */
    PROTOCOLO_ERR_LONGITUD,         /**< 12 + len no es lo recibido (truncado o con bytes de mas). */
    PROTOCOLO_ERR_CONTENIDO,        /**< len o el contenido no valen para el tipo. */
    PROTOCOLO_ERR_CHECKSUM          /**< El checksum no cuadra: datos alterados. */
} T_PROTOCOLO_ERROR;

/** @brief Mensaje decodificado. */
typedef struct {
    T_PROTOCOLO_TIPO tipo;                  /**< Tipo de mensaje. */
    uint32_t seq;                           /**< Numero de secuencia. */
    char tecla;                             /**< PROTOCOLO_TECLA: la tecla. */
    char linea[SALIDA_TAM_BUFFER];          /**< PROTOCOLO_ESTADO: la linea, terminada en '\\0'. */
} T_MENSAJE;

/**
 * @brief Checksum de Internet (RFC 1071) de @p n bytes.
 *
 * Es la suma en complemento a uno de los datos tomados como palabras de 16
 * bits, complementada:
 * 1. Cada par de bytes b[i], b[i+1] es la palabra b[i]*256 + b[i+1]
 *    (big-endian, el orden de red). Si @p n es impar, se anade un byte 0 al
 *    final solo para el calculo; no se transmite.
 * 2. Las palabras se suman en un acumulador de 32 bits, para no perder los
 *    acarreos que salen del bit 15.
 * 3. Los acarreos se pliegan: lo que sobresale de 16 bits se suma a los 16
 *    bits bajos, hasta que no sobresale nada:
 *    @code
 *    while (suma >> 16) suma = (suma & 0xFFFF) + (suma >> 16);
 *    @endcode
 *    Esto convierte la suma binaria en una suma en complemento a uno: el
 *    acarreo que normalmente se descartaria "da la vuelta" y entra por el
 *    bit 0. Es un bucle porque el plegado puede producir otro acarreo.
 * 4. El resultado es el complemento de la suma: ~suma & 0xFFFF.
 *
 * Emisor: pone csum a 0, calcula el checksum de todo el datagrama y lo
 * escribe en csum (byte alto primero). Receptor: calcula el checksum de todo
 * el datagrama tal como llega, csum incluido; si no hay errores sale 0. La
 * razon: si S es la suma de los datos, el emisor envia ~S, y en complemento
 * a uno S + ~S = 0xFFFF (todos los bits a 1), cuyo complemento es 0.
 *
 * Ejemplo: la tecla 'q' con seq = 1. Bytes (13, mas un 0 de relleno):
 * @code
 * 50 49 | 01 01 | 00 00 00 01 | 00 01 | 00 00 | 71 (00)
 *  'PI'  ver,tipo     seq        len     csum   'q' relleno
 *
 *   0x5049 + 0x0101 + 0x0000 + 0x0001 + 0x0001 + 0x0000 + 0x7100 = 0xC24C
 *   csum = ~0xC24C = 0x3DB3   -> se transmiten los bytes 3D B3
 *   Receptor: 0xC24C + 0x3DB3 = 0xFFFF -> checksum 0: correcto
 * @endcode
 * Si por el camino la 'q' (0x71) se convirtiera en 's' (0x73), la palabra
 * 0x7100 pasaria a ser 0x7300 (la 'q' es el byte alto): la suma del receptor
 * seria 0xFFFF + 0x0200 = 0x101FF, plegada 0x0200, y el checksum 0xFDFF,
 * distinto de 0: se descarta.
 * Ejemplo de plegado: 0xC24C + 0x7100 = 0x1334C -> 0x334C + 0x1 = 0x334D.
 *
 * Propiedades:
 * - Detecta cualquier error de un bit y cualquier rafaga de hasta 15 bits.
 * - No detecta que se intercambien dos palabras (la suma es conmutativa), ni
 *   errores que se compensen, ni distingue 0x0000 de 0xFFFF (los dos ceros
 *   del complemento a uno). Por eso Ethernet usa un CRC-32: el checksum de
 *   Internet es una comprobacion rapida, no una garantia.
 * - Se puede actualizar sin recalcularlo entero cuando cambia un campo
 *   (RFC 1624); los routers lo hacen al decrementar el TTL de IP.
 * - Con la suma por palabras little-endian sale el mismo resultado con los
 *   bytes intercambiados; aqui las palabras se forman explicitamente en
 *   big-endian para no depender del procesador.
 *
 * @param[in] b  Datos (no puede ser NULL si @p n > 0).
 * @param[in] n  Numero de bytes. Con menos de 131070 bytes el acumulador de
 *               32 bits no se desborda.
 * @return El checksum, como entero (el llamador lo escribe en orden de red).
 */
uint16_t Protocolo_Checksum(const uint8_t *b, size_t n);

/**
 * @brief Construye el datagrama de una tecla (remoto -> placa).
 * @param[in]  seq    Numero de secuencia.
 * @param[in]  tecla  Caracter imprimible (de ' ' a '~').
 * @param[out] buf    Destino del datagrama.
 * @param[in]  tam    Tamano de @p buf (al menos PROTOCOLO_TAM_CABECERA + 1).
 * @return Bytes del datagrama (13), o -1 si la tecla no es imprimible o no cabe.
 */
int Protocolo_CodificarTecla(uint32_t seq, char tecla, uint8_t *buf, size_t tam);

/**
 * @brief Construye el datagrama de una linea de estado (placa -> remoto).
 * @param[in]  seq    Numero de secuencia.
 * @param[in]  linea  Linea de Salida_Formatear: de 1 a SALIDA_LONGITUD_MAX
 *                    caracteres imprimibles, sin '\\n'. El '\\0' no se envia.
 * @param[out] buf    Destino del datagrama (PROTOCOLO_TAM_MAX bytes bastan).
 * @param[in]  tam    Tamano de @p buf.
 * @return Bytes del datagrama, o -1 si la linea no es valida o no cabe.
 */
int Protocolo_CodificarEstado(uint32_t seq, const char *linea, uint8_t *buf, size_t tam);

/**
 * @brief Valida un datagrama recibido y extrae el mensaje.
 *
 * Comprueba, en este orden y parando en el primer fallo: tamano minimo,
 * identificador, version, tipo, que 12 + len sea el tamano recibido, que len
 * y el contenido valgan para el tipo (caracteres imprimibles) y el checksum.
 * @param[in]  buf  Datagrama tal como lo devuelve recvfrom.
 * @param[in]  n    Bytes recibidos.
 * @param[out] m    Mensaje; solo es valido si se devuelve PROTOCOLO_OK.
 * @return PROTOCOLO_OK o el primer error encontrado.
 */
T_PROTOCOLO_ERROR Protocolo_Decodificar(const uint8_t *buf, size_t n, T_MENSAJE *m);

/**
 * @brief Decide si un datagrama es nuevo o esta repetido o atrasado.
 *
 * Con d = (ultimo - seq) modulo 2^32, la distancia hacia atras desde el
 * ultimo aceptado: si d < PROTOCOLO_VENTANA (incluido d = 0, el mismo
 * datagrama otra vez), es repetido o atrasado y se descarta. Si no, es nuevo:
 * posterior al ultimo, aunque falten datagramas intermedios (perdidos), o de
 * otra ejecucion del emisor (que empieza en un seq aleatorio).
 * La resta de enteros sin signo es modular en C, asi que la comparacion
 * sigue funcionando cuando el contador da la vuelta.
 * @param[in] seq         Numero de secuencia recibido.
 * @param[in] ultimo      Ultimo numero de secuencia aceptado.
 * @param[in] hay_ultimo  false si todavia no se ha aceptado ninguno.
 * @return true si hay que aceptarlo (y guardarlo como ultimo).
 */
bool Protocolo_EsNuevo(uint32_t seq, uint32_t ultimo, bool hay_ultimo);

/**
 * @brief Numero de secuencia inicial, distinto en cada ejecucion.
 *
 * Se obtiene del reloj (nanosegundos) y del identificador del proceso. No es
 * criptografico: solo evita que dos ejecuciones empiecen en el mismo valor.
 */
uint32_t Protocolo_SecuenciaInicial(void);

/** @brief Texto del error, para los mensajes de diagnostico. */
const char *Protocolo_Error(T_PROTOCOLO_ERROR error);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOLO_H_ */
