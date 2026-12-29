/**
 * @file test_proporcionado.c
 * @brief Pruebas del codigo proporcionado: cola, mapa de teclas y linea de estado.
 *
 * Sirven para comprobar que el codigo proporcionado sigue funcionando y como
 * ejemplo de pruebas unitarias con prueba.h. Las del protocolo UDP estan en
 * test_protocolo.c.
 *
 * Termina con 0 si todo es correcto y con 1 si falla alguna comprobacion.
 *
 * @author Rafael C. Gonzalez de los Reyes
 * @date 2026
 */

#include "mapa_teclas.h"
#include "prueba.h"
#include "queue.h"
#include "salida.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==========================================================================
 * Cola
 * ========================================================================== */

static void ImprimirEntero(const void *dato, FILE *flujo) {
    fprintf(flujo, "%d", *(const int *)dato);
}

static int *NuevoEntero(int valor) {
    int *p = malloc(sizeof(*p));

    if (p != NULL) {
        *p = valor;
    }
    return p;
}

static void Prueba_Cola(void) {
    Queue *cola = Queue_Create(3, ImprimirEntero, free);
    int *dato;
    int *extra;

    PRUEBA(cola != NULL);
    if (cola == NULL) {
        return;
    }
    PRUEBA(Queue_IsEmpty(cola) && Queue_MaxSize(cola) == 3);

    PRUEBA(Queue_Push(cola, NuevoEntero(1)));
    PRUEBA(Queue_Push(cola, NuevoEntero(2)));
    PRUEBA(Queue_Push(cola, NuevoEntero(3)));
    PRUEBA(Queue_IsFull(cola) && Queue_Size(cola) == 3);

    /* Llena: no se guarda y el dato sigue siendo de quien lo creo. */
    extra = NuevoEntero(4);
    PRUEBA(!Queue_Push(cola, extra));
    free(extra);

    /* FIFO: sale primero el primero que entro; quien lo saca lo libera. */
    dato = Queue_Pop(cola);
    PRUEBA(dato != NULL && *dato == 1);
    free(dato);

    /* Circular: tras sacar uno, cabe otro. */
    PRUEBA(Queue_Push(cola, NuevoEntero(5)));
    dato = Queue_Pop(cola);
    PRUEBA(dato != NULL && *dato == 2);
    free(dato);
    PRUEBA(Queue_Size(cola) == 2);

    /* Queue_Destroy libera los que queden con el callback (3 y 5). */
    Queue_Destroy(cola);
}

/* ==========================================================================
 * Mapa de teclas
 * ========================================================================== */

static void Prueba_MapaTeclas(void) {
    int f = 0;
    bool mas = false;

    PRUEBA(Tecla_EsBoton('q') && Tecla_EsBoton('t') && Tecla_EsBoton('x'));
    PRUEBA(Tecla_EsBoton('p') && Tecla_EsBoton('o'));
    PRUEBA(!Tecla_EsBoton('1'));                    /* la olla no es un boton */
    PRUEBA(!Tecla_EsBoton('z'));

    PRUEBA(Tecla_EsMasMenos('w', &f, &mas) && f == 2 && mas);
    PRUEBA(Tecla_EsMasMenos('d', &f, &mas) && f == 3 && !mas);
    PRUEBA(!Tecla_EsMasMenos('t', &f, &mas));

    PRUEBA(Tecla_EsSensorOlla('2', &f) && f == 2);
    PRUEBA(!Tecla_EsSensorOlla('q', &f));

    PRUEBA(strcmp(Tecla_Descripcion('b'), "bloqueo") == 0);
    PRUEBA(strcmp(Tecla_Descripcion('?'), "desconocida") == 0);
}

/* ==========================================================================
 * Salida
 * ========================================================================== */

static T_SALIDA EjemploEnunciado(void) {
    T_SALIDA s = {
        .t = 12300UL,
        .indicador = { 5, SALIDA_INDICADOR_F, 45 },
        .tiempo = { 0, 12, 45 },
        .tm = 12,
        .led = { 0, 2, 1 },
        .sel = 3,
        .sir = 0,
        .blq = 0,
        .w = { 1, 0, 1 },
    };
    return s;
}

static void Prueba_SalidaFormato(void) {
    char linea[SALIDA_TAM_BUFFER];
    const char *esperada =
        "t=012300 F1=5 F2=F F3=45 T1=00 T2=12 T3=45 TM=12 "
        "L1=0 L2=2 L3=1 SEL=3 SIR=0 BLQ=0 W1=1 W2=0 W3=1";
    T_SALIDA s = EjemploEnunciado();
    int n;

    n = Salida_Formatear(&s, linea, sizeof(linea));
    PRUEBA(n == (int)strlen(esperada));
    PRUEBA(strcmp(linea, esperada) == 0);

    /* Caso mas largo posible: sigue cabiendo en 120 caracteres. */
    s.t = 4294967295UL;
    s.indicador[0] = 90;
    s.indicador[1] = 90;
    s.indicador[2] = 90;
    n = Salida_Formatear(&s, linea, sizeof(linea));
    PRUEBA(n > 0 && n <= SALIDA_LONGITUD_MAX);

    /* Campos fuera de rango y buffer insuficiente. */
    s = EjemploEnunciado();
    s.indicador[0] = 91;
    PRUEBA(Salida_Formatear(&s, linea, sizeof(linea)) == -1);
    s = EjemploEnunciado();
    s.led[2] = 3;
    PRUEBA(Salida_Formatear(&s, linea, sizeof(linea)) == -1);
    s = EjemploEnunciado();
    s.sel = 4;
    PRUEBA(Salida_Formatear(&s, linea, sizeof(linea)) == -1);
    s = EjemploEnunciado();
    PRUEBA(Salida_Formatear(&s, linea, 20) == -1);
    PRUEBA(Salida_Formatear(NULL, linea, sizeof(linea)) == -1);
}

static void Prueba_SalidaIguales(void) {
    T_SALIDA a = EjemploEnunciado();
    T_SALIDA b = EjemploEnunciado();

    b.t = a.t + 1;
    PRUEBA(Salida_Iguales(&a, &b, true));           /* t no cuenta */

    b.w[1] = 1;
    PRUEBA(!Salida_Iguales(&a, &b, true));
    PRUEBA(Salida_Iguales(&a, &b, false));          /* sin W */

    b = EjemploEnunciado();
    b.sir = 1;
    PRUEBA(!Salida_Iguales(&a, &b, false));
}

int main(void) {
    Prueba_Cola();
    Prueba_MapaTeclas();
    Prueba_SalidaFormato();
    Prueba_SalidaIguales();
    return Prueba_Resumen("test_proporcionado");
}
