# Ricochet Robots generalizado

Evaluación 1 — Taller de Programación 2026-2. Implementación individual en C++11.
El documento que define los requisitos es `Enunciado Actualizado.pdf`.

## Compilar y ejecutar en Windows

Abrir PowerShell en esta carpeta. Con la instalación MSYS2 UCRT64 utilizada en
este equipo:

```powershell
mingw32-make
mingw32-make test
.\build\ricochet.exe
```

El objetivo predeterminado `all` construye el programa. `test` compila y
ejecuta los 14 programas de prueba; `clean` borra los archivos generados de
`build`. Se compila con `-std=c++11 -Wall -Wextra -pedantic -O2`. El enlace
estático evita el conflicto de DLL observado al ejecutar programas compilados
con MSYS2 desde PowerShell. En este equipo, el Makefile también antepone
`C:\msys64\ucrt64\bin` a la ruta de los procesos de compilación para evitar
que `cc1plus.exe` cargue una DLL incompatible. No cambia la configuración
global de Windows.

En Linux, desde la carpeta del proyecto, usar `make`, `make test` y
`./build/ricochet`. El Makefile omite allí el enlace estático de Windows.

## Usar el menú

1. Cargar un archivo, por ejemplo `configs/Example.cfg`.
2. Consultar el terreno, posiciones, fricciones y parámetros.
3. Elegir una heurística y una política.
4. Resolver y consultar estado, cadena, costo, tiempo y nodos.
5. Simular directamente la última cadena que devolvió `solve`.
6. Simular una cadena escrita por la persona, por ejemplo `@R 1U @R @U`.
0. Salir y liberar los objetos.

`configs/NoPath.cfg` comprueba la ausencia de camino incluso en el grafo
relajado. `configs/GateUnderRobot.cfg` cubre el cierre de una compuerta bajo un
robot. `configs/MediumSmoke.cfg` y `configs/MediumBenchmark.cfg` son tableros
MEDIUM de 12 por 12. `configs/LargeBenchmark.cfg` es realmente LARGE según el
enunciado: tiene 31 filas, 12 columnas y cinco robots con fricción.
`configs/LargeBarrierBenchmark.cfg`, `configs/LargeGateBenchmark.cfg` y
`configs/LargeTwoRobotsBenchmark.cfg` amplían los casos LARGE. Además,
`configs/Large1024Benchmark.cfg` cubre un tablero de 1024 celdas. Las mediciones
repetidas y sus datos individuales están en `experiments/`.
`GUIA_ESTUDIO.md` explica el recorrido del programa y sus decisiones
principales.
`configs/SmallPoolRegression.cfg` reproduce la presion de memoria con un
pool de tres estados; debe informar `MEMORY_LIMIT` sin reciclar el estado
que se esta expandiendo. `EXPLICACION_CORRECCION_POOL.md` explica el fallo
corregido y el cambio realizado.

## Diseño

Cada clase tiene sus archivos `.h` y `.cpp`, y un programa de prueba en
`tests/`. `Board` posee los datos fijos. `State` guarda la configuración
dinámica y el enlace a su padre. El bit pendiente de cada letra representa si
se ha registrado una activación desde el último cambio de su compuerta.
`Operation` es abstracta; `Up`, `Down`, `Left` y `Right` implementan el
movimiento. `Solver` crea exactamente cuatro objetos por robot en orden U, D,
L, R y los recorre al expandir.

`Pool` es el único propietario de los `State`. Reserva bloques que no mueve y
mantiene una lista de espacios libres. `Heap` y `HashTable` almacenan punteros
prestados. Cuando el pool alcanza su límite, intenta quitar exactamente
`ceil(2*|open|/5)` estados de menor prioridad que puedan liberarse sin borrar
ancestros conservados; elimina esos estados de `open` y `all` y vuelve a
insertar sus padres en `open`. La selección usa un heap temporal de hojas
liberables; cada `State` conserva su índice en `Heap` para quitarlo sin un
recorrido lineal de `open`.
Para reservar cada sucesor, `Solver` llama `pool->create(current)`. La poda
excluye ese estado tanto al elegir las hojas iniciales como cuando un padre
pasa a ser hoja, aunque haya sido reabierto en `open`. La proteccion se aplica
solo a esa llamada y no impide las futuras podas de estados que ya no se usan.
Si no existe un conjunto seguro de ese tamaño, la búsqueda informa
`MEMORY_LIMIT` sin hacer una poda parcial.

`ZERO` usa `h=0`; `ORDEN` usa el orden de generación; `RAY` conserva la
distancia en el grafo de rayos definido en el enunciado. `CUSTOM` pondera una
BFS de paradas de @ con auxiliares y compuertas congelados. Cuando no encuentra
esa ruta, estima la ayuda de un auxiliar situado junto a la meta; si tampoco
hay una estimación de apoyo disponible, utiliza RAY y Manhattan. La definición
completa está en `EXPLICACION_MEJORA_CUSTOM.md`. Puede sobreestimar y no
promete una solución mínima. Para empatar valores de `f`, `q` es la distancia Manhattan
entre `@` y la meta. `q` nunca se compara antes de `f`.

Las políticas usan las claves del enunciado: LEVEL `(f,g,h,q,id)`, DEPTH
`(f,-g,h,q,id)` y COST `(f,q,h,-g,id)`. Las comparaciones inversas de `g` se
hacen con `>` y no negando un entero sin signo.

## Pruebas y límites

`mingw32-make test` cubre las reglas de movimiento, interruptores, compuertas,
igualdad/hash, estructuras, poda y la equivalencia entre la secuencia obtenida
por `Solver` y su reproducción en `Simulator`. La búsqueda informa
`SOLVED`, `NO_SOLUTION`, `TIME_LIMIT`, `MEMORY_LIMIT` o `ERROR_CONFIG`. No se
exige la secuencia óptima. Las mediciones en instancias LARGE y su análisis
están en `experiments/RESULTADOS_LARGE.md`.
La comprobación de memoria con Valgrind en Ubuntu 24.04 (14 pruebas y el
programa completo) está documentada en `experiments/VALGRIND.md`; los registros
individuales están en `experiments/valgrind/`.
El informe editable está en `Informe_Evaluacion_1_Munoz_Jimena.docx`.
La versión para entregar está en `Informe_Evaluacion_1_Munoz_Jimena.pdf`.

## Versión del 2 de noviembre

Se documentaron las 14 clases y 152 funciones, incluidos sus parámetros,
retornos y reglas de propiedad. Cada implementación de clase incluye solo
su propia cabecera; las dependencias están declaradas en los `.h`. La mejora actual modifica CUSTOM y activa -O2; las reglas de movimiento,
A*, las políticas y la protección de current se conservan.

El informe se rehízo siguiendo la plantilla de la asignatura: ocho páginas
incluida la portada, con la corrección del pool, la mejora de CUSTOM y 66
ejecuciones de la versión actual. El ZIP incluye el Word editable, el PDF, las guías, los datos y los 30
registros de Valgrind, además de fuentes, pruebas y configuraciones.
`AUDITORIA_ENUNCIADO.md` resume la comprobación final y `GUIA_ESTUDIO.md`
incluye preguntas, respuestas razonadas y un ensayo de interrogación.

## Resolver el nuevo tablero de 44 por 44

Cargar `configs/GeneratedLarge01.cfg` con la opción 1, resolver con 4 y
simular con 5. Esta configuración selecciona CUSTOM y COST; conserva momento
16, tiempo 2000 y POOL_LIMIT=2500000. Si se utiliza el archivo original que
seleccionaba RAY, elegir CUSTOM y COST mediante la opción 3 antes de resolver.

Tres ejecuciones devolvieron SOLVED con costo 16; mediana 1.827131 s.
Las cadenas se verificaron con Simulator y con un modelo independiente.
`python experiments/run_generated.py --runs 3` repite esa comprobación.
`--rotations` añade tres casos con límite de 30 s, que alcanzaron TIME_LIMIT:
la mejora no garantiza el mismo rendimiento para cualquier tablero.
