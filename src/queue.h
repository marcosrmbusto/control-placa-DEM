/**
 * @file queue.h
 * @brief Interfaz público de la estructura de datos Cola (Queue) FIFO Genérica
 * 
 * Este archivo define la API pública para trabajar con colas (queues) de tipo FIFO
 * (First In, First Out) GENÉRICAS que pueden almacenar cualquier tipo de dato
 * mediante punteros void*.
 * 
 * La cola utiliza callbacks proporcionados por el usuario para operaciones
 * específicas de tipo (imprimir y liberar memoria). La implementación interna
 * está oculta mediante una estructura opaca (struct Queue).
 * 
 * RESPONSABILIDADES DEL USUARIO:
 * - Crear datos dinámicos (malloc) antes de Queue_Push()
 * - Proporcionar callbacks válidos en Queue_Create()
 * - Liberar datos después de Queue_Pop() O dejar que Queue_Destroy() lo haga
 * - No mezclar diferentes tipos de datos en la misma cola
 * 
 * @author ColaGenerica Project
 * @date 2026
 * @version 2.0
 */

#ifndef QUEUE_H
#define QUEUE_H

#include <stddef.h>
#include <stdio.h>  // Para FILE* en callbacks
#include <stdbool.h>  // Para bool

/**
 * @brief Callback para imprimir un elemento de la cola
 * 
 * El usuario debe implementar esta función para imprimir elementos de su tipo
 * específico. La función recibe un puntero void* que debe ser casteado al
 * tipo correcto.
 * 
 * @param data Puntero al dato a imprimir (nunca NULL)
 * @param stream Stream de salida (stdout, stderr, o archivo)
 * 
 * @code
 * // Ejemplo para enteros:
 * void print_int(const void* data, FILE* stream) {
 *     fprintf(stream, "%d", *(const int*)data);
 * }
 * 
 * // Ejemplo para strings:
 * void print_string(const void* data, FILE* stream) {
 *     fprintf(stream, "\"%s\"", (const char*)data);
 * }
 * @endcode
 */
typedef void (*Queue_PrintCallback)(const void* data, FILE* stream);

/**
 * @brief Callback para liberar memoria de un elemento
 * 
 * El usuario debe implementar esta función para liberar correctamente la
 * memoria de sus elementos. Puede ser NULL si los elementos no requieren
 * liberación (datos estáticos, stack, etc.).
 * 
 * @param data Puntero al dato a liberar (nunca NULL)
 * 
 * @note Para tipos simples (int*, double*), basta con free(data)
 * @note Para structs complejos, debe liberar miembros dinámicos primero
 * 
 * @code
 * // Ejemplo para tipos simples:
 * void free_simple(void* data) {
 *     free(data);
 * }
 * 
 * // Ejemplo para structs complejos:
 * void free_persona(void* data) {
 *     Persona* p = (Persona*)data;
 *     free(p->nombre);   // Liberar miembros dinámicos
 *     free(p->hobbies);
 *     free(p);           // Liberar la estructura
 * }
 * @endcode
 */
typedef void (*Queue_FreeCallback)(void* data);

/**
 * @brief Estructura opaca que representa una cola genérica
 * 
 * Los detalles internos de la estructura Queue están ocultos al usuario
 * para mantener la encapsulación. El usuario solo trabaja con punteros
 * a Queue sin conocer su implementación interna.
 * 
 * Internamente almacena:
 * - Array de void* (punteros a datos de usuario)
 * - Callbacks para print y free
 * - Índices y contadores según la implementación
 */
typedef struct Queue Queue;

/* ========================================================================== */
/*                        FUNCIONES DE CREACIÓN Y DESTRUCCIÓN                */
/* ========================================================================== */

/**
 * @brief Crea una nueva cola genérica con capacidad y callbacks especificados
 * 
 * Reserva memoria dinámica para la estructura Queue y para el buffer interno
 * de punteros void*. Almacena los callbacks proporcionados para operaciones
 * específicas de tipo.
 * 
 * @param max_size Capacidad máxima de la cola (número máximo de elementos).
 *                 Debe ser mayor que 0.
 * @param print_cb Callback para imprimir elementos. REQUERIDO (no puede ser NULL).
 * @param free_cb Callback para liberar elementos. Puede ser NULL si los datos
 *                no requieren liberación (ej: datos estáticos).
 * 
 * @return Puntero a la cola creada si tuvo éxito, NULL si:
 *         - max_size es 0
 *         - print_cb es NULL
 *         - Falla la asignación de memoria (malloc)
 * 
 * @note El usuario DEBE llamar a Queue_Destroy() cuando termine de usar la cola
 *       para evitar memory leaks.
 * 
 * @warning No verificar el valor de retorno puede causar NULL pointer dereference
 * 
 * @see Queue_Destroy(), Queue_PrintCallback, Queue_FreeCallback
 * 
 * @code
 * // Ejemplo con enteros dinámicos:
 * Queue* q = Queue_Create(100, print_int, free_simple);
 * if (q == NULL) {
 *     fprintf(stderr, "Error: no se pudo crear la cola\n");
 *     return -1;
 * }
 * 
 * // Ejemplo con datos estáticos (free_cb = NULL):
 * Queue* q2 = Queue_Create(50, print_int, NULL);
 * 
 * // ... usar la cola ...
 * Queue_Destroy(q);
 * @endcode
 */
Queue* Queue_Create(size_t max_size, 
                    Queue_PrintCallback print_cb,
                    Queue_FreeCallback free_cb);

/**
 * @brief Destruye una cola y libera toda la memoria asociada
 * 
 * Ejecuta el callback free_cb para cada elemento en la cola (si free_cb != NULL),
 * luego libera la memoria del buffer interno y de la estructura Queue.
 * 
 * Después de llamar a esta función, el puntero queda inválido y NO debe
 * ser usado nuevamente.
 * 
 * @param q Puntero a la cola a destruir. Si es NULL, la función no hace nada
 *          (comportamiento seguro).
 * 
 * @note Si free_cb es NULL, los elementos NO se liberan (responsabilidad del usuario)
 * @note Llamar a Queue_Destroy(NULL) es seguro y no causa errores
 * @note Después de destruir, el usuario debería establecer q = NULL
 * 
 * @see Queue_Create()
 * 
 * @code
 * Queue* q = Queue_Create(50, print_int, free_simple);
 * 
 * int* x = malloc(sizeof(int)); *x = 10;
 * Queue_Push(q, x);
 * 
 * // Destroy libera automáticamente el elemento 'x' usando free_simple
 * Queue_Destroy(q);
 * q = NULL;  // Buena práctica
 * @endcode
 */
void Queue_Destroy(Queue* q);

/* ========================================================================== */
/*                           OPERACIONES BÁSICAS FIFO                         */
/* ========================================================================== */

/**
 * @brief Inserta un elemento al final de la cola (enqueue)
 * 
 * Añade el puntero 'data' al final (rear) de la cola. Esta operación
 * respeta el orden FIFO: el elemento insertado será el último en salir.
 * 
 * IMPORTANTE: La cola NO copia el dato, solo almacena el puntero.
 * El usuario debe asegurar que el dato permanece válido hasta:
 * - Queue_Pop() lo retorna, O
 * - Queue_Destroy() lo libera (si free_cb está definido)
 * 
 * @param q Puntero a la cola donde insertar
 * @param data Puntero al dato a insertar. NO debe ser NULL.
 * 
 * @return 
 *   - true  : Éxito - elemento insertado correctamente
 *   - false : Error - no se pudo insertar. Causas posibles:
 *             * Cola llena (Queue_IsFull(q) == true)
 *             * Puntero q es NULL
 *             * Puntero data es NULL
 * 
 * @note Tiempo de ejecución: O(1)
 * @note Antes de insertar, puedes verificar con Queue_IsFull()
 * 
 * @see Queue_Pop(), Queue_IsFull()
 * 
 * @code
 * Queue* q = Queue_Create(5, print_int, free_simple);
 * 
 * int* val = malloc(sizeof(int));
 * *val = 42;
 * 
 * if (Queue_Push(q, val)) {
 *     printf("Elemento insertado exitosamente\n");
 * } else {
 *     printf("Error: no se pudo insertar\n");
 *     free(val);  // Liberar si Push falla
 * }
 * @endcode
 */
bool Queue_Push(Queue* q, void* data);

/**
 * @brief Extrae y retorna el elemento del frente de la cola (dequeue)
 * 
 * Elimina el elemento del frente (front) de la cola y lo retorna.
 * Esta operación respeta el orden FIFO: el primer elemento insertado
 * es el primero en salir.
 * 
 * RESPONSABILIDAD DEL USUARIO: Liberar el dato retornado si es dinámico
 * (Pop NO llama a free_cb, solo Destroy lo hace).
 * 
 * @param q Puntero a la cola de donde extraer
 * 
 * @return 
 *   - Puntero al dato extraído si éxito
 *   - NULL si error:
 *     * Cola vacía (Queue_IsEmpty(q) == true)
 *     * Puntero q es NULL
 * 
 * @note Tiempo de ejecución: 
 *       - Implementación circular: O(1)
 *       - Implementación lineal: O(n) - requiere desplazamiento
 * 
 * @see Queue_Push(), Queue_IsEmpty()
 * 
 * @code
 * Queue* q = Queue_Create(5, print_int, free_simple);
 * 
 * int* x = malloc(sizeof(int)); *x = 10;
 * Queue_Push(q, x);
 * 
 * int* val = (int*)Queue_Pop(q);
 * if (val != NULL) {
 *     printf("Extraído: %d\n", *val);
 *     free(val);  // Usuario debe liberar
 * } else {
 *     printf("Error: cola vacía\n");
 * }
 * @endcode
 */
void* Queue_Pop(Queue* q);

/* ========================================================================== */
/*                          FUNCIONES DE CONSULTA                             */
/* ========================================================================== */

/**
 * @brief Retorna el número de elementos actualmente en la cola
 * 
 * @param q Puntero a la cola a consultar
 * 
 * @return Número de elementos en la cola (0 si vacía o q es NULL)
 * 
 * @note Tiempo de ejecución: O(1)
 * @note Retorna 0 si q es NULL (comportamiento seguro)
 * 
 * @code
 * Queue* q = Queue_Create(10, print_int, NULL);
 * printf("Tamaño: %zu\n", Queue_Size(q));  // Imprime: Tamaño: 0
 * 
 * int* x = malloc(sizeof(int)); *x = 5;
 * Queue_Push(q, x);
 * printf("Tamaño: %zu\n", Queue_Size(q));  // Imprime: Tamaño: 1
 * @endcode
 */
size_t Queue_Size(const Queue* q);

/**
 * @brief Retorna la capacidad máxima de la cola
 * 
 * Retorna el valor de max_size especificado en Queue_Create().
 * Este valor no cambia durante el ciclo de vida de la cola.
 * 
 * @param q Puntero a la cola a consultar
 * 
 * @return Capacidad máxima de la cola (0 si q es NULL)
 * 
 * @note Tiempo de ejecución: O(1)
 * 
 * @code
 * Queue* q = Queue_Create(100, print_int, NULL);
 * printf("Capacidad: %zu\n", Queue_MaxSize(q));  // Imprime: Capacidad: 100
 * @endcode
 */
size_t Queue_MaxSize(const Queue* q);

/**
 * @brief Verifica si la cola está vacía
 * 
 * @param q Puntero a la cola a verificar
 * 
 * @return 
 *   - true  : La cola está vacía (size == 0)
 *   - false : La cola tiene al menos un elemento
 * 
 * @note Equivalente a: Queue_Size(q) == 0
 * @note Retorna true (vacía) si q es NULL
 * @note Tiempo de ejecución: O(1)
 * 
 * @see Queue_IsFull()
 * 
 * @code
 * Queue* q = Queue_Create(5, print_int, NULL);
 * if (Queue_IsEmpty(q)) {
 *     printf("Cola vacía - no se puede hacer Pop\n");
 * }
 * @endcode
 */
bool Queue_IsEmpty(const Queue* q);

/**
 * @brief Verifica si la cola está llena
 * 
 * @param q Puntero a la cola a verificar
 * 
 * @return 
 *   - true  : La cola está llena (size == max_size)
 *   - false : La cola aún tiene espacio disponible
 * 
 * @note Equivalente a: Queue_Size(q) == Queue_MaxSize(q)
 * @note Retorna false (no llena) si q es NULL
 * @note Tiempo de ejecución: O(1)
 * 
 * @see Queue_IsEmpty()
 * 
 * @code
 * Queue* q = Queue_Create(3, print_int, NULL);
 * 
 * int *x1 = malloc(sizeof(int)), *x2 = malloc(sizeof(int)), *x3 = malloc(sizeof(int));
 * *x1 = 1; *x2 = 2; *x3 = 3;
 * 
 * Queue_Push(q, x1);
 * Queue_Push(q, x2);
 * Queue_Push(q, x3);
 * 
 * if (Queue_IsFull(q)) {
 *     printf("Cola llena - no se pueden insertar más elementos\n");
 * }
 * @endcode
 */
bool Queue_IsFull(const Queue* q);

/**
 * @brief Imprime todos los elementos de la cola al stream especificado
 * 
 * Utiliza el callback print_cb proporcionado en Queue_Create() para imprimir
 * cada elemento. El formato de salida es: [elem1, elem2, ..., elemN]
 * 
 * Esta función NO modifica la cola (no extrae elementos).
 * 
 * @param q Puntero a la cola a imprimir
 * @param stream Stream de salida (stdout, stderr, o archivo abierto)
 * 
 * @note Si la cola está vacía, imprime: []
 * @note Si q o stream son NULL, no hace nada
 * @note Tiempo de ejecución: O(n)
 * 
 * @code
 * Queue* q = Queue_Create(5, print_int, free_simple);
 * 
 * int *x = malloc(sizeof(int)), *y = malloc(sizeof(int));
 * *x = 10; *y = 20;
 * Queue_Push(q, x);
 * Queue_Push(q, y);
 * 
 * Queue_Print(q, stdout);  // Imprime: [10, 20]
 * @endcode
 */
void Queue_Print(const Queue* q, FILE* stream);

/* ========================================================================== */
/*                          FUNCIONES DE TESTING                              */
/* ========================================================================== */

#ifdef ENABLE_TESTS
/**
 * @brief Ejecuta todos los tests unitarios de la implementación
 * 
 * Esta función ejecuta una suite completa de pruebas para verificar el
 * correcto funcionamiento de todas las operaciones de la cola genérica.
 * Utiliza assert() para validaciones, por lo que el programa abortará si
 * algún test falla.
 * 
 * Los tests verifican:
 * - Creación y destrucción correctas con callbacks
 * - Operaciones Push y Pop con datos dinámicos
 * - Invariante FIFO (orden de salida)
 * - Comportamiento con cola llena
 * - Comportamiento con cola vacía
 * - Actualización correcta de size
 * - Liberación correcta de memoria (vía free_cb)
 * - Funcionalidad de Queue_Print()
 * 
 * @note Solo disponible si se compila con -DENABLE_TESTS
 * @note Usa assert(), por lo que aborta el programa si un test falla
 * @note Incluye salida a stdout con resultados de cada test
 * @note Todos los tests usan callbacks de enteros (print_int, free_simple)
 * 
 * @code
 * // Compilar con: gcc -DENABLE_TESTS ...
 * int main() {
 *     Queue_RunUnitTests();
 *     printf("✓ Todos los tests pasaron exitosamente\n");
 *     return 0;
 * }
 * @endcode
 */
void Queue_RunUnitTests(void);
#endif

#endif /* QUEUE_H */