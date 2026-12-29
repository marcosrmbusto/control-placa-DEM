# Ejecuta una secuencia en el modo de prueba de la placa y comprueba su traza con
# comprobar_traza. La traza queda en el fichero TRAZA para poder consultarla.
#
# Uso (lo llama ctest; vease probar_secuencias en Proporcionado/CMakeLists.txt):
#   cmake -DPROGRAMA=<placa> -DCOMPROBADOR=<comprobar_traza> -DSECUENCIA=<x.txt>
#         -DTRAZA=<x.traza> -P comprobar_secuencia.cmake

execute_process(
    COMMAND ${PROGRAMA} -f ${SECUENCIA}
    OUTPUT_FILE ${TRAZA}
    ERROR_VARIABLE errores
    RESULT_VARIABLE resultado
    TIMEOUT 60
)
if(NOT resultado EQUAL 0)
    message(FATAL_ERROR "El modo de prueba termino con ${resultado}:\n${errores}")
endif()

execute_process(
    COMMAND ${COMPROBADOR} ${SECUENCIA} ${TRAZA}
    RESULT_VARIABLE resultado
)
if(NOT resultado EQUAL 0)
    message(FATAL_ERROR "La traza no cumple las comprobaciones (traza: ${TRAZA})")
endif()
