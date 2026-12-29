/**
 * @file queue_circular.c
 * @brief Implementación de cola GENÉRICA mediante buffer circular (circular buffer)
 * 
 * Esta implementación usa un array dinámico de punteros void* como buffer circular
 * donde los índices "dan la vuelta" al llegar al final del array mediante aritmética
 * modular (operador %).
 * 
 * Los punteros NO están necesariamente contiguos. El frente (front) y el
 * final (rear) se mueven circularmente por el array a medida que se insertan
 * y extraen elementos.
 * 
 * Complejidad temporal:
 * - Queue_Create(): O(1) - solo asignación de memoria
 * - Queue_Destroy(): O(n) - debe invocar free_cb para cada elemento
 * - Queue_Push(): O(1) - cálculo de índice + asignación
 * - Queue_Pop(): O(1) - cálculo de índice + lectura (SIN desplazamiento)
 * - Queue_Size(): O(1) - consulta de campo
 * - Queue_IsEmpty/IsFull(): O(1) - comparaciones simples
 * - Queue_Print(): O(n) - recorre todos los elementos
 * 
 * Ventajas:
 * - Todas las operaciones son O(1) - eficiencia óptima
 * - Reutiliza espacios liberados sin desplazamientos
 * - Implementación profesional usada en producción
 * 
 * Desventajas:
 * - Conceptualmente más complejo (índices circulares)
 * - Requiere entender aritmética modular
 * - Más difícil de visualizar/debuggear
 * 
 * Gestión de memoria:
 * - La cola almacena punteros void*, no copia datos
 * - Queue_Destroy() usa free_cb para liberar cada elemento
 * - Queue_Pop() NO libera el elemento (responsabilidad del usuario)
 * 
 * Uso pedagógico:
 * Esta implementación demuestra el uso de void* y callbacks para crear
 * estructuras de datos genéricas. Se puede comparar con ColaSimple para
 * mostrar la evolución de tipos específicos a genéricos.
 * 
 * @author ColaGenerica Project
 * @date 2026
 * @version 2.0
 */

#include "queue.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* ========================================================================== */
/*                           ESTRUCTURA INTERNA                               */
/* ========================================================================== */

/**
 * @brief Estructura interna de la cola genérica (implementación circular)
 * 
 * Los punteros pueden estar en cualquier posición del array. Los índices
 * front y rear indican dónde está el primer y último elemento respectivamente,
 * y circulan mediante el operador módulo (%).
 * 
 * Representación visual:
 * @code
 * max_size = 5, size = 3, front = 2, rear = 4
 * 
 * data: [__, __, ptr1, ptr2, ptr3]
 *         0   1   ^2    ^3    ^4
 *                 front       rear
 * 
 * Después de Pop() y Push(ptr4):
 * data: [ptr4, __, __, ptr2, ptr3]
 *        ^0        ^3(front) ^4(rear)
 *        rear envolvió al inicio
 * 
 * Vista circular:
 *       [0]
 *      ↗ ptr4 ↘
 *   [1]       [2]
 *    __        __
 *      ↖    ↗
 *   [4]  [3]
 *   ptr3 ptr2
 *    ↑    ↑
 *   rear front
 * @endcode
 */
struct Queue {
    void** data;                    /**< Array de punteros a datos de usuario */
    size_t max_size;                /**< Capacidad máxima de la cola */
    size_t size;                    /**< Número actual de elementos */
    size_t front;                   /**< Índice del primer elemento */
    size_t rear;                    /**< Índice del último elemento */
    Queue_PrintCallback print_cb;   /**< Callback para imprimir elemento */
    Queue_FreeCallback free_cb;     /**< Callback para liberar elemento */
};

/* ========================================================================== */
/*                      FUNCIONES PÚBLICAS - API                              */
/* ========================================================================== */

Queue* Queue_Create(size_t max_size, 
                    Queue_PrintCallback print_cb,
                    Queue_FreeCallback free_cb) {
    // Validar parámetros
    if (max_size == 0 || print_cb == NULL) {
        return NULL;
    }
    
    // Asignar estructura Queue
    Queue* q = (Queue*)malloc(sizeof(Queue));
    if (q == NULL) {
        return NULL;  // Fallo de asignación
    }
    
    // Asignar array de punteros void*
    q->data = (void**)malloc(sizeof(void*) * max_size);
    if (q->data == NULL) {
        free(q);  // Liberar la estructura si falla el array
        return NULL;
    }
    
    // Inicializar campos
    q->max_size = max_size;
    q->size = 0;
    q->front = 0;
    q->rear = max_size - 1;  // rear está "antes" de front cuando vacía
    q->print_cb = print_cb;
    q->free_cb = free_cb;
    
    return q;
}

void Queue_Destroy(Queue* q) {
    if (q == NULL) {
        return;  // Comportamiento seguro con NULL
    }
    
    // Liberar cada elemento usando el callback (si está definido)
    if (q->free_cb != NULL && q->data != NULL) {
        for (size_t i = 0; i < q->size; i++) {
            size_t index = (q->front + i) % q->max_size;
            q->free_cb(q->data[index]);
        }
    }
    
    // Liberar array de punteros
    if (q->data != NULL) {
        free(q->data);
    }
    
    // Liberar estructura
    free(q);
}

bool Queue_Push(Queue* q, void* data) {
    // Validar parámetros
    if (q == NULL || data == NULL) {
        return false;
    }
    
    // Verificar si hay espacio
    if (Queue_IsFull(q)) {
        return false;  // Cola llena
    }
    
    // Avanzar rear circularmente
    q->rear = (q->rear + 1) % q->max_size;
    
    // Insertar elemento en la nueva posición de rear
    q->data[q->rear] = data;
    q->size++;
    
    return true;  // Éxito
}

void* Queue_Pop(Queue* q) {
    // Validar parámetros
    if (q == NULL) {
        return NULL;
    }
    
    // Verificar si hay elementos
    if (Queue_IsEmpty(q)) {
        return NULL;  // Cola vacía
    }
    
    // Extraer elemento en posición front
    void* popped_data = q->data[q->front];
    
    // Avanzar front circularmente (NO hay desplazamiento de datos)
    q->front = (q->front + 1) % q->max_size;
    q->size--;
    
    return popped_data;  // Retornar el puntero extraído
}

size_t Queue_Size(const Queue* q) {
    if (q == NULL) {
        return 0;
    }
    return q->size;
}

size_t Queue_MaxSize(const Queue* q) {
    if (q == NULL) {
        return 0;
    }
    return q->max_size;
}

bool Queue_IsEmpty(const Queue* q) {
    if (q == NULL) {
        return true;  // NULL se considera vacía
    }
    return q->size == 0;
}

bool Queue_IsFull(const Queue* q) {
    if (q == NULL) {
        return false;  // NULL no se considera llena
    }
    return q->size == q->max_size;
}

/* ========================================================================== */
/*                        FUNCIONES PRIVADAS - TESTING                        */
/* ========================================================================== */

void Queue_Print(const Queue* q, FILE* stream) {
    if (q == NULL || stream == NULL) {
        return;
    }
    
    fprintf(stream, "[");
    
    for (size_t i = 0; i < q->size; i++) {
        size_t index = (q->front + i) % q->max_size;
        q->print_cb(q->data[index], stream);
        if (i < q->size - 1) {
            fprintf(stream, ", ");
        }
    }
    
    fprintf(stream, "]");
}

/* ========================================================================== */
/*                           TESTS UNITARIOS                                  */
/* ========================================================================== */

#ifdef ENABLE_TESTS

static void test_print_int(const void* data, FILE* stream) {
    fprintf(stream, "%d", *(const int*)data);
}

static void test_free_int(void* data) {
    free(data);
}

/**
 * @brief Función auxiliar para crear un puntero a entero dinámico
 */
static int* make_int(int value) {
    int* ptr = (int*)malloc(sizeof(int));
    assert(ptr != NULL);
    *ptr = value;
    return ptr;
}

/**
 * @brief Test: Crear y destruir cola vacía
 * @private
 * 
 * Verifica que:
 * - Queue_Create() retorna puntero válido (no NULL)
 * - Cola recién creada tiene size = 0
 * - Queue_IsEmpty() retorna true
 * - Queue_Destroy() no causa crash
 */
static void test_create_destroy(void) {
    Queue* q = Queue_Create(10, test_print_int, test_free_int);
    
    assert(q != NULL);
    assert(Queue_Size(q) == 0);
    assert(Queue_MaxSize(q) == 10);
    assert(Queue_IsEmpty(q) == true);
    assert(Queue_IsFull(q) == false);
    
    Queue_Destroy(q);
    printf("✓ Test create_destroy passed\n");
}

/**
 * @brief Test: Push y Pop básicos con verificación FIFO
 * @private
 * 
 * Verifica que:
 * - Queue_Push() inserta correctamente
 * - Queue_Size() se actualiza
 * - Queue_Pop() extrae en orden FIFO
 * - Los valores extraídos coinciden con los insertados en orden
 */
static void test_push_pop(void) {
    Queue* q = Queue_Create(5, test_print_int, test_free_int);
    
    // Push elementos
    int* x1 = make_int(10);
    assert(Queue_Push(q, x1) == true);
    assert(Queue_Size(q) == 1);
    
    int* x2 = make_int(20);
    assert(Queue_Push(q, x2) == true);
    assert(Queue_Size(q) == 2);
    
    int* x3 = make_int(30);
    assert(Queue_Push(q, x3) == true);
    assert(Queue_Size(q) == 3);
    
    // Verificar estado visual
    printf("  Estado después de 3 Push: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    // Pop elementos y verificar FIFO
    int* p1 = (int*)Queue_Pop(q);
    assert(p1 != NULL);
    assert(*p1 == 10);  // FIFO: primero que entró, primero que sale
    assert(Queue_Size(q) == 2);
    free(p1);
    
    int* p2 = (int*)Queue_Pop(q);
    assert(p2 != NULL);
    assert(*p2 == 20);  // Segundo que entró
    assert(Queue_Size(q) == 1);
    free(p2);
    
    printf("  Estado después de 2 Pop: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    int* p3 = (int*)Queue_Pop(q);
    assert(p3 != NULL);
    assert(*p3 == 30);  // Tercero que entró
    assert(Queue_Size(q) == 0);
    assert(Queue_IsEmpty(q) == true);
    free(p3);
    
    Queue_Destroy(q);
    printf("✓ Test push_pop passed\n");
}

/**
 * @brief Test: Comportamiento con cola llena
 * @private
 * 
 * Verifica que:
 * - Se puede llenar la cola hasta max_size
 * - Queue_IsFull() detecta correctamente
 * - Queue_Push() en cola llena retorna error (false)
 * - Cola no se corrompe al intentar overflow
 */
static void test_full_queue(void) {
    Queue* q = Queue_Create(3, test_print_int, test_free_int);
    
    // Llenar completamente
    int *x1 = make_int(10), *x2 = make_int(20), *x3 = make_int(30);
    assert(Queue_Push(q, x1) == true);
    assert(Queue_Push(q, x2) == true);
    assert(Queue_Push(q, x3) == true);
    
    assert(Queue_Size(q) == 3);
    assert(Queue_IsFull(q) == true);
    
    printf("  Cola llena: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    // Intentar push en cola llena (debe fallar)
    int* x4 = make_int(40);
    assert(Queue_Push(q, x4) == false);
    free(x4);  // Liberar porque Push falló
    
    // Verificar que no se corrompió
    assert(Queue_Size(q) == 3);
    assert(Queue_IsFull(q) == true);
    
    Queue_Destroy(q);  // free_cb libera x1, x2, x3
    printf("✓ Test full_queue passed\n");
}

/**
 * @brief Test: Comportamiento con cola vacía
 * @private
 * 
 * Verifica que:
 * - Queue_IsEmpty() detecta cola vacía correctamente
 * - Queue_Pop() en cola vacía retorna NULL
 */
static void test_empty_queue(void) {
    Queue* q = Queue_Create(5, test_print_int, test_free_int);
    
    assert(Queue_IsEmpty(q) == true);
    assert(Queue_Size(q) == 0);
    
    // Intentar pop en cola vacía (debe retornar NULL)
    void* data = Queue_Pop(q);
    assert(data == NULL);
    
    Queue_Destroy(q);
    printf("✓ Test empty_queue passed\n");
}

/**
 * @brief Test: Wraparound circular (específico de esta implementación)
 * @private
 * 
 * Verifica que:
 * - Los índices circulan correctamente al llegar al final del array
 * - El orden FIFO se mantiene después del wraparound
 * - No hay corrupción de datos al envolver
 * 
 * Este test es CRÍTICO para la implementación circular y detecta
 * errores en el cálculo de índices con módulo (%).
 */
static void test_circular_wraparound(void) {
    Queue* q = Queue_Create(5, test_print_int, test_free_int);
    
    // Llenar completamente
    int* ptrs[5];
    for (int i = 0; i < 5; i++) {
        ptrs[i] = make_int(i);
        assert(Queue_Push(q, ptrs[i]) == true);
    }
    // Estado: [0, 1, 2, 3, 4] (front=0, rear=4)
    
    printf("  Cola llena inicial: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    // Hacer 3 Pop (libera espacio al inicio)
    for (int i = 0; i < 3; i++) {
        int* p = (int*)Queue_Pop(q);
        assert(p != NULL);
        assert(*p == i);
        free(p);
    }
    // Estado: [__, __, __, 3, 4] (front=3, rear=4, size=2)
    
    printf("  Después de 3 Pop: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    // Hacer 3 Push (debe envolver al inicio del array)
    int* x1 = make_int(10);
    assert(Queue_Push(q, x1) == true);  // rear=0 (wraparound!)
    int* x2 = make_int(11);
    assert(Queue_Push(q, x2) == true);  // rear=1
    int* x3 = make_int(12);
    assert(Queue_Push(q, x3) == true);  // rear=2
    // Estado: [10, 11, 12, 3, 4] (front=3, rear=2, size=5)
    
    printf("  Después de wraparound: ");
    Queue_Print(q, stdout);
    printf(" (size=%zu)\n", Queue_Size(q));
    
    // Verificar que salen en orden FIFO correcto
    int* p1 = (int*)Queue_Pop(q);
    assert(p1 != NULL);
    assert(*p1 == 3);  // Primero: estaba antes del wraparound
    free(p1);
    
    int* p2 = (int*)Queue_Pop(q);
    assert(p2 != NULL);
    assert(*p2 == 4);  // Segundo: estaba antes del wraparound
    free(p2);
    
    int* p3 = (int*)Queue_Pop(q);
    assert(p3 != NULL);
    assert(*p3 == 10);  // Tercero: insertado después del wraparound
    free(p3);
    
    int* p4 = (int*)Queue_Pop(q);
    assert(p4 != NULL);
    assert(*p4 == 11);
    free(p4);
    
    int* p5 = (int*)Queue_Pop(q);
    assert(p5 != NULL);
    assert(*p5 == 12);
    free(p5);
    
    assert(Queue_IsEmpty(q) == true);
    
    Queue_Destroy(q);
    printf("✓ Test circular_wraparound passed\n");
}

/**
 * @brief Ejecuta todos los tests unitarios
 * 
 * Punto de entrada público para ejecutar la suite completa de tests.
 * Incluye el test adicional de wraparound específico de implementación circular.
 */
void Queue_RunUnitTests(void) {
    printf("\n");
    printf("========================================\n");
    printf("  Tests Unitarios - Implementación Circular Genérica\n");
    printf("========================================\n");
    
    test_create_destroy();
    test_push_pop();
    test_full_queue();
    test_empty_queue();
    test_circular_wraparound();  // Test adicional específico de circular
    
    printf("========================================\n");
    printf("  ✓ Todos los tests pasaron exitosamente\n");
    printf("========================================\n");
    printf("\n");
}

#endif /* ENABLE_TESTS */
