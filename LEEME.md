# Placa de inducción: material proporcionado

Código que se entrega con el enunciado del trabajo. El documento
*Placa de inducción: material proporcionado* (PDF, en el campus virtual) explica
cómo se usa cada parte y por qué está hecha así.

| Carpeta o fichero  | Contenido |
|--------------------|-----------|
| `src/`             | Cola de eventos, mapa de teclas, línea de estado, terminal y protocolo UDP |
| `remoto/`          | Control remoto (programa aparte) |
| `pruebas/`         | `prueba.h`, pruebas del código proporcionado y `comprobar_traza` |
| `secuencias/`      | Secuencias de eventos para el modo de prueba |
| `CMakeLists.txt`, `cmake/` | Compilación y pruebas con `ctest` |
| `Doxyfile`         | Configuración de Doxygen para generar esta documentación |

## Compilar y probar

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

Los ejecutables quedan en `bin/`. En el proyecto del grupo, la carpeta se incluye
con `add_subdirectory(Proporcionado)` (sección 8.5 del documento).

## Documentación del código

    doxygen

genera `doc/html/index.html`. El código proporcionado no se modifica; si se
encuentra un error, se comunica al profesor.
