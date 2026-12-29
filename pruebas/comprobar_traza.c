/**
 * @file comprobar_traza.c
 * @brief Comprueba la traza del modo de prueba contra las comprobaciones de una secuencia.
 *
 * Uso:
 * @code
 * comprobar_traza secuencia.txt traza.txt
 * ./placa -f secuencia.txt | comprobar_traza secuencia.txt -
 * @endcode
 *
 * La secuencia es el mismo fichero de eventos que lee el modo de prueba
 * (ordenes tecla, olla y ticks). Las comprobaciones son comentarios que
 * empiezan por "#=", asi que la placa las ignora:
 * @code
 * tecla qqq
 * ticks 5
 * #= F1=3 W1=0      # en este instante, F1 vale 3 (y lo que sigue a '#' no cuenta)
 * olla 1 0
 * ticks 25
 * #= F1=F
 * @endcode
 * Cada comprobacion se refiere al instante T, la suma de las ordenes ticks
 * anteriores. El estado en T es la ultima linea de la traza con t <= T (la
 * traza solo tiene una linea por cambio). Se comparan solo los campos
 * indicados, como texto, con el formato de la linea de estado (T1=05,
 * no T1=5). La traza puede tener otras lineas: solo cuentan las que empiezan
 * por "t=".
 *
 * Condiciones:
 * - t en la traza es el numero de ticks despachados desde el arranque.
 * - Despues de una comprobacion, la orden siguiente tiene que ser ticks (o el
 *   final del fichero). Si fuera una tecla, sus lineas tendrian el mismo t
 *   que el instante de la comprobacion y no se podrian distinguir del estado
 *   que se quiere comprobar.
 * - Las comprobaciones se ponen lejos de los cambios (unos ticks despues):
 *   asi no dependen de la latencia de cada diseno, que el enunciado no fija.
 *
 * Termina con 0 si se cumplen todas las comprobaciones, 1 si falla alguna y
 * 2 si hay un error en los ficheros o en los argumentos.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAM_LINEA     256
#define TAM_VALOR     8
#define MAX_PENDIENTES 64

/* Campos de la linea de estado, en su orden. */
static const char *const CAMPOS[] = {
    "F1", "F2", "F3", "T1", "T2", "T3", "TM", "L1", "L2", "L3", "SEL", "SIR", "BLQ", "W1", "W2", "W3"
};
#define NUM_CAMPOS ((int)(sizeof(CAMPOS) / sizeof(CAMPOS[0])))

/** @brief Una linea de la traza. */
typedef struct {
    unsigned long t;
    char valor[NUM_CAMPOS][TAM_VALOR];
} T_ESTADO;

/** @brief La traza completa. */
typedef struct {
    T_ESTADO *estado;
    size_t num;
    size_t capacidad;
} T_TRAZA;

/** @brief Una comprobacion pendiente de evaluar. */
typedef struct {
    unsigned long num_linea;
    char texto[TAM_LINEA];
} T_COMPROBACION;

static int BuscarCampo(const char *nombre) {
    int i;

    for (i = 0; i < NUM_CAMPOS; i++) {
        if (strcmp(CAMPOS[i], nombre) == 0) {
            return i;
        }
    }
    return -1;
}

/* Separa "clave=valor"; devuelve false si no tiene esa forma. */
static bool Separar(char *par, char **clave, char **valor) {
    char *igual = strchr(par, '=');

    if ((igual == NULL) || (igual == par) || (igual[1] == '\0')) {
        return false;
    }
    *igual = '\0';
    *clave = par;
    *valor = igual + 1;
    return true;
}

/* Lee una linea "t=... F1=... W3=..."; devuelve false si no es una linea de estado. */
static bool LeerEstado(char *linea, T_ESTADO *e) {
    char *par = strtok(linea, " \t\r\n");
    char *clave, *valor, *fin;
    int i;

    if ((par == NULL) || (strncmp(par, "t=", 2) != 0)) {
        return false;
    }
    e->t = strtoul(par + 2, &fin, 10);
    if ((fin == par + 2) || (*fin != '\0')) {
        return false;
    }
    for (i = 0; i < NUM_CAMPOS; i++) {
        e->valor[i][0] = '\0';
    }
    while ((par = strtok(NULL, " \t\r\n")) != NULL) {
        if (Separar(par, &clave, &valor) && ((i = BuscarCampo(clave)) >= 0)) {
            snprintf(e->valor[i], TAM_VALOR, "%s", valor);
        }
    }
    return true;
}

static bool LeerTraza(FILE *f, const char *nombre, T_TRAZA *traza) {
    char linea[TAM_LINEA];
    unsigned long num = 0;

    while (fgets(linea, sizeof(linea), f) != NULL) {
        T_ESTADO e;

        num++;
        if (!LeerEstado(linea, &e)) {
            continue;                       /* comentarios y otras salidas */
        }
        if ((traza->num > 0) && (e.t < traza->estado[traza->num - 1].t)) {
            fprintf(stderr, "%s:%lu: t va hacia atras (%lu)\n", nombre, num, e.t);
            return false;
        }
        if (traza->num == traza->capacidad) {
            size_t nueva = (traza->capacidad == 0) ? 256 : 2 * traza->capacidad;
            T_ESTADO *p = realloc(traza->estado, nueva * sizeof(*p));

            if (p == NULL) {
                fprintf(stderr, "no hay memoria\n");
                return false;
            }
            traza->estado = p;
            traza->capacidad = nueva;
        }
        traza->estado[traza->num++] = e;
    }
    return true;
}

/* Ultima linea con t <= T, o NULL si no hay ninguna. */
static const T_ESTADO *EstadoEn(const T_TRAZA *traza, unsigned long T) {
    const T_ESTADO *e = NULL;
    size_t i;

    for (i = 0; (i < traza->num) && (traza->estado[i].t <= T); i++) {
        e = &traza->estado[i];
    }
    return e;
}

/* Evalua una comprobacion en T. Devuelve el numero de campos que fallan, o -1
 * si la comprobacion esta mal escrita. */
static int Evaluar(const T_TRAZA *traza, unsigned long T, const T_COMPROBACION *c, const char *nombre) {
    char texto[TAM_LINEA];
    const T_ESTADO *e = EstadoEn(traza, T);
    char *par, *clave, *valor;
    int fallos = 0;
    int campos = 0;

    snprintf(texto, sizeof(texto), "%s", c->texto);
    for (par = strtok(texto, " \t\r\n"); par != NULL; par = strtok(NULL, " \t\r\n")) {
        int i;

        if (!Separar(par, &clave, &valor)) {
            fprintf(stderr, "%s:%lu: se esperaba CAMPO=valor: %s\n", nombre, c->num_linea, par);
            return -1;
        }
        if ((i = BuscarCampo(clave)) < 0) {
            fprintf(stderr, "%s:%lu: campo desconocido %s (F1..F3, T1..T3, TM, L1..L3, SEL, SIR, "
                            "BLQ, W1..W3)\n", nombre, c->num_linea, clave);
            return -1;
        }
        campos++;
        if (e == NULL) {
            continue;
        }
        if (strcmp(e->valor[i], valor) != 0) {
            printf("%s:%lu: en t=%06lu se esperaba %s=%s y la traza tiene %s=%s (linea de t=%06lu)\n",
                   nombre, c->num_linea, T, clave, valor,
                   clave, (e->valor[i][0] != '\0') ? e->valor[i] : "(nada)", e->t);
            fallos++;
        }
    }
    if (campos == 0) {
        fprintf(stderr, "%s:%lu: comprobacion vacia\n", nombre, c->num_linea);
        return -1;
    }
    if (e == NULL) {
        printf("%s:%lu: en t=%06lu la traza aun no tiene ninguna linea\n", nombre, c->num_linea, T);
        return 1;
    }
    return fallos;
}

int main(int argc, char *argv[]) {
    T_TRAZA traza = { NULL, 0, 0 };
    T_COMPROBACION pendiente[MAX_PENDIENTES];
    int num_pendientes = 0;
    FILE *fsec, *ftraza;
    char linea[TAM_LINEA];
    unsigned long num = 0;
    unsigned long T = 0;
    int comprobaciones = 0, fallidas = 0;
    int resultado = 0;
    bool fin_fichero = false;

    if (argc != 3) {
        fprintf(stderr, "Uso: %s secuencia.txt traza.txt   ('-': la traza por la entrada estandar)\n",
                argv[0]);
        return 2;
    }
    fsec = fopen(argv[1], "r");
    if (fsec == NULL) {
        perror(argv[1]);
        return 2;
    }
    ftraza = (strcmp(argv[2], "-") == 0) ? stdin : fopen(argv[2], "r");
    if (ftraza == NULL) {
        perror(argv[2]);
        fclose(fsec);
        return 2;
    }
    if (!LeerTraza(ftraza, argv[2], &traza)) {
        resultado = 2;
    }
    if (ftraza != stdin) {
        fclose(ftraza);
    }

    while ((resultado != 2) && !fin_fichero) {
        char orden[16];
        long n;
        int i;

        if (fgets(linea, sizeof(linea), fsec) == NULL) {
            fin_fichero = true;
            orden[0] = '\0';
        } else {
            num++;
            if (strncmp(linea, "#=", 2) == 0) {
                char *comentario;

                if (num_pendientes == MAX_PENDIENTES) {
                    fprintf(stderr, "%s:%lu: demasiadas comprobaciones seguidas\n", argv[1], num);
                    resultado = 2;
                    break;
                }
                comentario = strchr(linea + 2, '#');
                if (comentario != NULL) {
                    *comentario = '\0';
                }
                pendiente[num_pendientes].num_linea = num;
                snprintf(pendiente[num_pendientes].texto, TAM_LINEA, "%s", linea + 2);
                num_pendientes++;
                continue;
            }
            if (sscanf(linea, " %15s", orden) != 1) {
                continue;                   /* linea vacia */
            }
            if (orden[0] == '#') {
                continue;                   /* comentario */
            }
            if ((strcmp(orden, "tecla") != 0) && (strcmp(orden, "olla") != 0) &&
                (strcmp(orden, "ticks") != 0)) {
                fprintf(stderr, "%s:%lu: orden desconocida: %s\n", argv[1], num, orden);
                resultado = 2;
                break;
            }
        }

        /* Las comprobaciones pendientes se evaluan antes de la orden siguiente,
         * que tiene que ser ticks o el final del fichero. */
        if (num_pendientes > 0) {
            if (!fin_fichero && (strcmp(orden, "ticks") != 0)) {
                fprintf(stderr, "%s:%lu: despues de una comprobacion la orden siguiente "
                                "tiene que ser ticks\n", argv[1], num);
                resultado = 2;
                break;
            }
            for (i = 0; i < num_pendientes; i++) {
                int f = Evaluar(&traza, T, &pendiente[i], argv[1]);

                if (f < 0) {
                    resultado = 2;
                    break;
                }
                comprobaciones++;
                fallidas += (f > 0) ? 1 : 0;
            }
            num_pendientes = 0;
        }

        if (!fin_fichero && (resultado != 2) && (strcmp(orden, "ticks") == 0)) {
            if ((sscanf(linea, " %*s %ld", &n) != 1) || (n < 1)) {
                fprintf(stderr, "%s:%lu: se esperaba ticks <n>\n", argv[1], num);
                resultado = 2;
                break;
            }
            T += (unsigned long)n;
        }
    }
    fclose(fsec);
    free(traza.estado);

    if (resultado == 2) {
        return 2;
    }
    printf("%s: %d comprobaciones, %d fallidas\n", argv[1], comprobaciones, fallidas);
    return (fallidas == 0) ? 0 : 1;
}
