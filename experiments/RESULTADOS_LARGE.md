# Experimentos de eficiencia en instancias LARGE

Mediciones del 2 de noviembre de 2026 en Windows 11, Intel Core i5-7200U a
2,50 GHz y GCC 15.2.0 de MSYS2 UCRT64. La versión actual usa
`-std=c++11 -Wall -Wextra -pedantic -O2`. Los procesos medidos fueron
secuenciales; el uso general del equipo no se aisló. Todos los tiempos son
los medidos dentro de solve, sin carga, constructor ni preparación de CUSTOM.

## Comparación de cinco LARGE

`python experiments/run_large.py --runs 3 --safety 3` produjo 60 filas:
cinco tableros, cuatro heurísticas y tres repeticiones. Se usaron COST,
POOL_LIMIT=400000 y tres segundos de seguridad. Cuatro tableros son de 31×12
y uno de 32×32. La tabla muestra medianas; T es TIME_LIMIT y S es SOLVED.
El tiempo de una ejecución T no es un tiempo de solución.

| Tablero | Heurística | Resultado | Costo | Tiempo s | Generados | Expandidos |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Dos robots | ZERO | S | 11 | 0.010179 | 6053 | 4154 |
| Dos robots | ORDEN | S | 11 | 0.010485 | 6083 | 4168 |
| Dos robots | RAY | S | 11 | 0.004746 | 3008 | 1801 |
| Dos robots | CUSTOM | S | 11 | 0.000757 | 56 | 11 |
| Abierto 5 robots | ZERO | T | - | 3.062829 | 846313 | 264268 |
| Abierto 5 robots | ORDEN | T | - | 3.066336 | 841752 | 260810 |
| Abierto 5 robots | RAY | T | - | 3.000000 | 799731 | 282515 |
| Abierto 5 robots | CUSTOM | S | 12 | 0.005486 | 205 | 12 |
| Barrera 5 robots | ZERO | T | - | 3.036870 | 844684 | 252910 |
| Barrera 5 robots | ORDEN | T | - | 3.077394 | 942033 | 307678 |
| Barrera 5 robots | RAY | T | - | 3.000001 | 835177 | 281344 |
| Barrera 5 robots | CUSTOM | S | 12 | 0.010097 | 192 | 12 |
| Compuerta 5 robots | ZERO | T | - | 3.000000 | 886819 | 260822 |
| Compuerta 5 robots | ORDEN | T | - | 3.000000 | 1007421 | 293283 |
| Compuerta 5 robots | RAY | T | - | 3.041895 | 755408 | 259026 |
| Compuerta 5 robots | CUSTOM | S | 16 | 0.006863 | 222 | 16 |
| 1024 celdas | ZERO | T | - | 3.030875 | 845429 | 262033 |
| 1024 celdas | ORDEN | T | - | 3.075716 | 951567 | 292780 |
| 1024 celdas | RAY | T | - | 3.060693 | 845445 | 261985 |
| 1024 celdas | CUSTOM | S | 17 | 0.018693 | 294 | 17 |

CUSTOM resolvió el caso de dos robots con costo 11, expandiendo 11 estados,
frente a 4154 de ZERO y 1801 de RAY. En
esa instancia su mediana fue 13.4 veces menor
que ZERO y 6.3 veces menor que RAY. Es una
comparación entre procesos de la misma versión y las mismas opciones.
CUSTOM resolvió los otros cuatro casos con costos 12, 12, 16 y 17; las otras
heurísticas llegaron al límite. No se calculan factores con tiempos truncados.

El cuello de botella observado es el número de configuraciones. Cada expansión
intenta 4R operaciones y realiza consultas de hash, heap y posibles podas.
La nueva CUSTOM reduce expansiones, pero añade una BFS por estimación: puede
costar más en casos sencillos. No se midieron porcentajes de tiempo por estructura.
Las podas pueden retrasar la siguiente comprobación del límite.

## Instancia nueva de 44 por 44

`python experiments/run_generated.py --runs 3 --rotations` produjo seis filas
en generated_results.csv. El original conserva momento 16, COST, seguridad
2000 y pool de 2500000; selecciona CUSTOM. Las tres repeticiones originales
devolvieron SOLVED con costo 16, 3253 estados generados y 138 expandidos.
La mediana fue 1.827131 s. Todas las cadenas resueltas llegaron a la meta
con Simulator y con un verificador independiente en Python.

Las rotaciones de 90°, 180° y 270° usan un límite secundario de 30 s y
alcanzaron TIME_LIMIT. Son pruebas de sensibilidad, no ejecuciones de 2000 s.
La heurística no garantiza rapidez ni optimalidad en todas las instancias.

La versión anterior con RAY terminó por tiempo a los 2000 s y con la antigua
CUSTOM se interrumpió una comparación a los 45 s. El registro histórico de
RAY está en previous_generated_ray.json; pertenecía a la compilación sin -O2.
No se infiere un factor de aceleración aislado a partir de esos límites.
La mejora actual combina una nueva función CUSTOM y optimización de compilación.

Las siete secuencias distintas SOLVED del CSV comparativo se verificaron con
`python experiments/verify_large.py`. No se usan los datos anteriores como si
correspondieran al código actual. La versión previa se conserva fuera de la
entrega en tmp/generated_large_01/MunozJimena_antes_de_CUSTOM.zip.
