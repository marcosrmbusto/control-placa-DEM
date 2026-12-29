# Codigo proporcionado: biblioteca, control remoto, pruebas y comprobador de trazas.
#
# Se compila solo (cmake -S Proporcionado -B build) o desde el proyecto de cada
# grupo con add_subdirectory(Proporcionado); en ese caso hereda las opciones
# del proyecto que lo incluye.
cmake_minimum_required(VERSION 3.16)
project(PlacaProporcionado C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    # Compilado solo: las mismas opciones que se usan en el trabajo.
    set(CMAKE_C_STANDARD 11)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
    add_compile_definitions(_POSIX_C_SOURCE=200809L)
    if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
    endif()
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-Wall -Wextra -pedantic -Wshadow -Wconversion)
    endif()
    enable_testing()
endif()

# Biblioteca: cola, mapa de teclas, linea de estado, protocolo UDP y terminal.
add_library(proporcionado STATIC
    src/queue_circular.c
    src/mapa_teclas.c
    src/salida.c
    src/protocolo.c
    src/terminal.c
)
target_include_directories(proporcionado PUBLIC src)

# Control remoto (programa aparte).
add_executable(remoto remoto/remoto.c)
target_link_libraries(remoto PRIVATE proporcionado)

# Pruebas del codigo proporcionado y comprobador de trazas del modo de prueba.
add_executable(test_proporcionado pruebas/test_proporcionado.c)
target_link_libraries(test_proporcionado PRIVATE proporcionado)
target_include_directories(test_proporcionado PRIVATE pruebas)
add_test(NAME proporcionado COMMAND test_proporcionado)

add_executable(test_protocolo pruebas/test_protocolo.c)
target_link_libraries(test_protocolo PRIVATE proporcionado)
target_include_directories(test_protocolo PRIVATE pruebas)
add_test(NAME protocolo COMMAND test_protocolo)

add_executable(comprobar_traza pruebas/comprobar_traza.c)

# Secuencias del modo de prueba. El proyecto de cada grupo, despues de
# add_subdirectory(Proporcionado) y de crear su ejecutable, anade una prueba de
# ctest por secuencia con:
#
#   probar_secuencias(placa)                               # las de Proporcionado/secuencias
#   probar_secuencias(placa ${CMAKE_SOURCE_DIR}/secuencias) # las del grupo
#
# Cada prueba ejecuta 'placa -f secuencia.txt', deja la traza en trazas/ (en el
# directorio de compilacion) y la comprueba con comprobar_traza. Las secuencias
# sin comprobaciones solo comprueban que el modo de prueba termina bien.
# La prueba se llama secuencia_<nombre del fichero sin .txt>: dos secuencias no
# pueden llamarse igual aunque esten en carpetas distintas.
set(PROPORCIONADO_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "")

function(probar_secuencias programa)
    if(ARGC GREATER 1)
        set(carpeta ${ARGV1})
    else()
        set(carpeta ${PROPORCIONADO_DIR}/secuencias)
    endif()
    file(GLOB secuencias CONFIGURE_DEPENDS ${carpeta}/*.txt)
    if(NOT secuencias)
        message(WARNING "probar_secuencias: no hay ficheros .txt en ${carpeta}")
    endif()
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/trazas)
    foreach(secuencia ${secuencias})
        get_filename_component(nombre ${secuencia} NAME_WE)
        add_test(NAME secuencia_${nombre}
            COMMAND ${CMAKE_COMMAND}
                -DPROGRAMA=$<TARGET_FILE:${programa}>
                -DCOMPROBADOR=$<TARGET_FILE:comprobar_traza>
                -DSECUENCIA=${secuencia}
                -DTRAZA=${CMAKE_BINARY_DIR}/trazas/${nombre}.traza
                -P ${PROPORCIONADO_DIR}/cmake/comprobar_secuencia.cmake)
    endforeach()
endfunction()
