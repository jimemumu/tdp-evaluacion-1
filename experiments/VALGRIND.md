# Verificación de memoria con Valgrind

Fecha: 2 de noviembre de 2026. Versión actual con CUSTOM mejorada,
pool protegido mediante create(current) y compilación con -O2.

Se copió src/, tests/, configs/ y Makefile a una carpeta temporal de Ubuntu
24.04 bajo WSL2. GCC 13.3.0 compiló con -std=c++11 -Wall -Wextra -pedantic -O2.
make all test terminó correctamente y pasaron los catorce programas de prueba.

Cada build/TestNombre se ejecutó con:

```sh
valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all   --errors-for-leak-kinds=all --error-exitcode=99 ./build/TestNombre
```

TestSolver incluye dos soluciones del nuevo GeneratedLarge01.cfg y su
simulación, además de los casos anteriores. TestHeuristic comprueba el efecto
del apoyo de un auxiliar y la conservación de RAY. También se ejecutó el menú
completo bajo Valgrind: Example, LargeBenchmark con CUSTOM/LEVEL, el pool
pequeño resuelto dos veces y GeneratedLarge01 con resolución y simulación.

Los 15 procesos terminaron con cero errores y cero bytes en uso al salir.
El caso de pool pequeño produjo MEMORY_LIMIT dos veces; el nuevo LARGE llegó
a SOLVED. make clean terminó correctamente. Los 15 .log y 15 .out de esta
ejecución sustituyen a los registros anteriores en valgrind/.

source_sha256.txt identifica exactamente fuentes, pruebas, configuraciones y
Makefile de esta comprobación. Sus hashes se verificaron dentro de Linux antes
y después de las ejecuciones; linux_source_check.txt guarda la confirmación.
La prueba cubre las rutas ejecutadas y no
demuestra ausencia universal de defectos.
