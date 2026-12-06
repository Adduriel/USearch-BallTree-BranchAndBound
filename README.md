# USearch — Ball Tree con Best-First Search y Branch-and-Bound

**Proyecto final de Estructuras de Datos y Algoritmos**

**Autora:** Marela Dafne Mendoza Sueros

**Universidad:** Universidad Católica San Pablo

**Lenguaje:** C++20

**Repositorio:** https://github.com/Adduriel/USearch-BallTree-BranchAndBound

**Proyecto base:** [USearch — Unum Cloud](https://github.com/unum-cloud/USearch)

---

## 1. Descripción del proyecto

Este proyecto implementa e integra una estructura de datos **Ball Tree** como alternativa a **Hierarchical Navigable Small World (HNSW)** en el flujo experimental de indexación y búsqueda de USearch.

La implementación utiliza:

- **Ball Tree:** estructura jerárquica que organiza vectores mediante regiones delimitadas por centros y radios.
- **Best-First Search:** estrategia que explora primero las regiones más prometedoras.
- **Branch-and-Bound:** técnica de poda que permite descartar regiones que no pueden contener mejores vecinos.

El objetivo principal es mejorar la exactitud de recuperación de los vecinos más cercanos, medida mediante **Recall@50**, aceptando un mayor tiempo de consulta.

Se comparan ambas implementaciones utilizando los datasets **SIFT-1M** y **GloVe-100**, con 50 consultas y 50 vecinos solicitados por consulta.

## 2. Integración con USearch

La integración se realiza mediante un reemplazo condicional de `index_dense_gt`, conservando el código original de HNSW.

La selección se realiza durante la compilación mediante la macro:

```cpp
USEARCH_REPLACE_HNSW_WITH_BALLTREE
```

| Configuración | Algoritmo utilizado |
|---|---|
| Sin definir la macro | HNSW original |
| Con la macro definida | Ball Tree |

La implementación se distribuye principalmente en:

- `include/usearch/balltree.hpp`
- `include/usearch/balltree_index_dense_core.hpp`
- `include/usearch/index_dense.hpp`

Ambas variantes utilizan `index_dense_t` en los programas experimentales.

El adaptador Ball Tree implementa las operaciones necesarias para la evaluación, pero no reproduce todas las funcionalidades de la API original de USearch.

## 3. Funcionamiento de Ball Tree

### Construcción

Los vectores se organizan recursivamente en un árbol binario.

Cada nodo contiene un centro, un radio y las referencias a sus regiones hijas.

La partición utiliza dos pivotes y distribuye los vectores según su cercanía a ellos.

Las hojas contienen un máximo de 32 vectores.

### Búsqueda

La búsqueda utiliza una cola de prioridad para seleccionar primero las regiones con menor límite inferior de distancia.

Para una región de centro `c`, radio `r` y consulta `q`, el límite inferior se calcula como:

\[
LB(q,B)=\max(0,d(q,c)-r)
\]

Cuando ya existen `k` candidatos, pueden descartarse las regiones cuyo límite inferior sea mayor que la distancia del peor candidato conservado.

Esto permite realizar búsquedas Best-First con poda Branch-and-Bound.

## 4. Requisitos

El proyecto requiere:

- Windows con MSYS2, o un entorno equivalente compatible.
- Compilador con soporte para C++20.
- CMake 3.20 o superior.
- Ninja.
- Git.
- Submódulos NumKong y StringZilla.

Para preparar los datasets también se necesita:

- Python 3.10 o superior.
- NumPy.
- h5py.

Se verificó la compilación utilizando dos configuraciones:

| Entorno | Compilador | Validación |
|---|---|---|
| Windows + MSYS2 CLANG64 | Clang 23.1.5 | Compilación y prueba funcional correctas |
| Windows + MSYS2 UCRT64 | GCC 16.2.0 | Compilación y prueba funcional correctas |

La prueba funcional también se ejecutó correctamente mediante compilación manual con GCC 16.2 desde Git Bash.

---

# INSTALACIÓN Y EJECUCIÓN

## 5. Descargar el repositorio

Clonar incluyendo los submódulos:

```bash
git clone --recurse-submodules https://github.com/Adduriel/USearch-BallTree-BranchAndBound.git

cd USearch-BallTree-BranchAndBound
```

Si el proyecto ya fue descargado sin los submódulos, ejecutar:

```bash
git submodule update --init --recursive
```

Las carpetas `numkong` y `stringzilla` deben contener sus archivos de encabezado.

Todos los comandos posteriores deben ejecutarse desde la raíz del repositorio, salvo que se indique lo contrario.

## 6. Opción A: compilar con MSYS2 CLANG64

Esta es la configuración utilizada en la computadora principal de desarrollo.

Abrir **MSYS2 CLANG64** e instalar las herramientas:

```bash
pacman -S --needed mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja
```

Comprobar:

```bash
clang++ --version
cmake --version
ninja --version
```

Desde la raíz del repositorio, configurar CMake:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
```

Compilar:

```bash
cmake --build build --parallel 2
```

Se generarán tres ejecutables en `build/bin/`:

- `benchmark_us_k50.exe`
- `benchmark_hnsw_k50.exe`
- `test_punto_especifico.exe`

## 7. Opción B: compilar con MSYS2 UCRT64 y GCC

Esta configuración fue probada en una segunda computadora.

Abrir **MSYS2 UCRT64** e instalar:

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Comprobar las herramientas:

```bash
g++ --version
cmake --version
ninja --version
```

Entrar en la carpeta del repositorio y configurar:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
```

Compilar:

```bash
cmake --build build --parallel 2
```

**Nota:** si se cambia de compilador o entorno sobre una carpeta `build` previamente configurada, se recomienda generar una configuración nueva:

```bash
cmake -S . -B build --fresh -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
```

Esto evita conflictos entre configuraciones de compiladores diferentes.

## 8. Primera prueba: validación funcional sin datasets

Esta es la prueba más rápida para comprobar que la implementación funciona.

No requiere descargar SIFT-1M ni GloVe-100.

Ejecutar desde la raíz del repositorio:

```bash
cmake --build build --target run_point_test
```

Resultado esperado:

```text
Punto Q = (2, 2)

Vecinos de Ball Tree:
ID 1 | (2, 3) | distancia^2 = 1
ID 2 | (3, 2) | distancia^2 = 1
ID 0 | (1, 1) | distancia^2 = 2

Recall@3: 100%
[OK] Coincide con fuerza bruta
```

Esta prueba compara los vecinos obtenidos por Ball Tree contra una búsqueda exhaustiva.

**Importante:** Recall@3 corresponde exclusivamente a esta prueba funcional. No sustituye la evaluación principal con Recall@50.

## 9. Compilación manual alternativa con GCC

Si no se dispone de CMake, pero sí de un compilador G++ compatible con C++20, pueden generarse los ejecutables manualmente desde Git Bash o un entorno equivalente.

Crear la carpeta de salida:

```bash
mkdir -p bin
```

### Ball Tree: prueba funcional

```bash
g++ -std=c++20 -O2 -pthread -DUSEARCH_REPLACE_HNSW_WITH_BALLTREE -Iinclude -Inumkong/include -Istringzilla/include experiment/balltree/test_punto_especifico.cpp -o bin/test_punto_especifico.exe
```

Ejecutar:

```bash
./bin/test_punto_especifico.exe
```

### Ball Tree: benchmark principal

```bash
g++ -std=c++20 -O2 -pthread -DUSEARCH_REPLACE_HNSW_WITH_BALLTREE -Iinclude -Inumkong/include -Istringzilla/include experiment/balltree/benchmark_us_k50.cpp -o bin/benchmark_us_k50.exe
```

### HNSW: benchmark original

```bash
g++ -std=c++20 -O2 -pthread -Iinclude -Inumkong/include -Istringzilla/include experiment/balltree/benchmark_hnsw_k50.cpp -o bin/benchmark_hnsw_k50.exe
```

Los benchmarks requieren los datasets preparados para poder ejecutarse.

---

# DATASETS Y EXPERIMENTOS

## 10. Datasets utilizados

La evaluación principal utiliza dos conjuntos de datos de ANN-Benchmarks.

| Dataset | Vectores de entrenamiento | Dimensiones | Consultas evaluadas | k |
|---|---:|---:|---:|---:|
| SIFT-1M | 1 000 000 | 128 | 50 | 50 |
| GloVe-100 | 1 183 514 | 100 | 50 | 50 |

Los archivos originales contienen datos de entrenamiento, consultas y vecinos de referencia precomputados.

Cada dataset ofrece más consultas de las utilizadas en esta evaluación; los experimentos principales seleccionan las primeras 50.

## 11. Descargar los datasets

Los datasets originales no se incluyen en el repositorio porque ocupan cientos de megabytes.

Descargar los archivos desde ANN-Benchmarks:

**SIFT-1M:**

http://ann-benchmarks.com/sift-128-euclidean.hdf5

**GloVe-100:**

http://ann-benchmarks.com/glove-100-angular.hdf5

También están disponibles desde el proyecto [ANN-Benchmarks](https://github.com/erikbern/ann-benchmarks).

Crear una carpeta llamada `downloads` dentro del repositorio y guardar allí los archivos:

```text
downloads/
├── sift-128-euclidean.hdf5
└── glove-100-angular.hdf5
```

No es necesario descargar el repositorio completo de ANN-Benchmarks ni modificar manualmente los vectores.

## 12. Instalar las dependencias de Python

Desde la raíz del proyecto, utilizando Python instalado en Windows, crear un entorno virtual:

```bash
py -3 -m venv .venv
```

En Git Bash, activar el entorno:

```bash
source .venv/Scripts/activate
```

Instalar las bibliotecas:

```bash
python -m pip install -r requirements-data.txt
```

Las dependencias necesarias para la conversión son NumPy y h5py.

Si se utiliza una terminal diferente, puede ejecutarse directamente el Python del entorno virtual sin activarlo.

## 13. Convertir los datasets

El proyecto incluye `experiment/balltree/preparar_dense.py`, que convierte los datos HDF5 al formato binario utilizado por los benchmarks.

### Preparar SIFT-1M

```bash
python experiment/balltree/preparar_dense.py sift128 downloads/sift-128-euclidean.hdf5 euclidean
```

### Preparar GloVe-100

```bash
python experiment/balltree/preparar_dense.py glove100 downloads/glove-100-angular.hdf5 angular
```

El script genera automáticamente:

```text
datasets/
├── sift128/
│   ├── train.bin
│   ├── test.bin
│   ├── neighbors.bin
│   ├── metadata.txt
│   └── metric.txt
└── glove100/
    ├── train.bin
    ├── test.bin
    ├── neighbors.bin
    ├── metadata.txt
    └── metric.txt
```

El proceso realiza:

1. Lectura de los archivos HDF5.
2. Conversión de vectores a `float32`.
3. Normalización a longitud unitaria de GloVe-100.
4. Exportación de los vecinos de referencia como identificadores `int32`.
5. Generación de archivos de metadatos.

**SIFT-1M:** se convierte a `float32` sin normalización adicional.

**GloVe-100:** se normaliza a longitud unitaria para utilizar distancia euclidiana cuadrática como métrica equivalente en el ordenamiento por similitud coseno.

Para vectores unitarios:

\[
\|x-y\|^2 = 2-2(x\cdot y)
\]

Ambos algoritmos reciben los mismos vectores procesados y las mismas consultas.

No es necesario modificar manualmente los datos.

## 14. Ejecutar una prueba reducida

Una vez preparado SIFT-1M, ejecutar:

```bash
cmake --build build --target run_sift_small
```

Configuración de esta prueba:

| Parámetro | Valor |
|---|---|
| Vectores | 10 000 |
| Consultas | 20 |
| k | 50 |
| Referencia | Fuerza bruta |

El comando ejecuta Ball Tree y HNSW.

Esta prueba está destinada a comprobar el funcionamiento de los benchmarks. No representa la evaluación principal del informe.

## 15. Ejecutar los experimentos completos

Los experimentos principales utilizan **50 consultas y k=50**, con los conjuntos de entrenamiento completos.

### SIFT-1M

```bash
cmake --build build --target run_sift_full
```

Este objetivo ejecuta los programas equivalentes a:

```bash
./build/bin/benchmark_us_k50.exe sift128 1000000 50 50

./build/bin/benchmark_hnsw_k50.exe sift128 1000000 50 50 64
```

### GloVe-100

```bash
cmake --build build --target run_glove_full
```

Este objetivo ejecuta:

```bash
./build/bin/benchmark_us_k50.exe glove100 1183514 50 50

./build/bin/benchmark_hnsw_k50.exe glove100 1183514 50 50 64
```

Los comandos anteriores se muestran para Windows. En otros sistemas, la extensión de los ejecutables puede variar.

Los programas utilizan los vecinos oficiales de referencia cuando se indexa el conjunto completo.

Los experimentos grandes pueden requerir bastante tiempo y memoria RAM.

## 16. Configuración experimental

| Parámetro | Valor |
|---|---|
| Vectores por dataset | Conjunto completo |
| Consultas | 50 |
| Vecinos solicitados | k=50 |
| Métrica del índice | L2 cuadrática |
| Tipo de vectores | float32 |
| Tamaño máximo de hoja Ball Tree | 32 |
| HNSW M | 16 |
| HNSW expansión de construcción | 128 |
| HNSW ef_search | 64 |

La evaluación registra exactitud, tiempo de construcción y tiempo medio de búsqueda.

## 17. Resultados oficiales

Los siguientes resultados proceden de las ejecuciones completas de los benchmarks.

| Dataset | Algoritmo | Recall@50 | Construcción (s) | Consulta media (ms) |
|---|---|---:|---:|---:|
| SIFT-1M | Ball Tree | **100.00 %** | 15.903 | 215.890 |
| SIFT-1M | HNSW | 90.24 % | 492.868 | 0.328 |
| GloVe-100 | Ball Tree | **100.00 %** | 15.763 | 469.872 |
| GloVe-100 | HNSW | 63.48 % | 603.206 | 0.314 |

En SIFT-1M, Ball Tree mejoró Recall@50 en **9.76 puntos porcentuales**.

En GloVe-100, la mejora fue de **36.52 puntos porcentuales**.

Ball Tree recuperó los 50 vecinos de referencia en las 50 consultas seleccionadas de cada dataset.

La mejora en exactitud se obtuvo a costa de un tiempo de consulta considerablemente mayor.

Los resultados no significan que Ball Tree sea universalmente más rápido o más eficiente que HNSW.

## 18. Archivos CSV

Los resultados experimentales se encuentran en:

`resultados/integracion/`

Archivos incluidos:

```text
benchmark_us_sift128_k50.csv
benchmark_hnsw_sift128_k50_ef64.csv
benchmark_us_glove100_k50.csv
benchmark_hnsw_glove100_k50_ef64.csv
```

Cada archivo contiene la evaluación principal del algoritmo correspondiente.

Las columnas registran:

- Dataset.
- Cantidad de vectores.
- Dimensiones.
- Cantidad de consultas.
- k.
- Algoritmo.
- Tipo de referencia.
- Recall@k.
- Tiempo medio de consulta en milisegundos.
- Tiempo de construcción en milisegundos.
- Consultas con identificadores discrepantes.
- Alertas de distancia.

**Importante:** los CSV almacenan la construcción en milisegundos, mientras que la tabla anterior la presenta en segundos.

Al volver a ejecutar un benchmark, el programa puede agregar filas al CSV existente. Las mediciones pueden variar según el equipo y el entorno.

## 19. Validación

La implementación se validó utilizando:

- Comparación con búsqueda por fuerza bruta.
- Verificación de identificadores recuperados.
- Verificación de la cantidad de vecinos devueltos.
- Detección de identificadores duplicados.
- Comparación de distancias en consultas discrepantes.
- Evaluación contra referencias oficiales de ANN-Benchmarks.

La prueba funcional de tres vecinos se ejecutó correctamente en dos computadoras, con compiladores diferentes.

Los resultados oficiales de Recall@50 corresponden a las ejecuciones completas registradas en los CSV.

No se afirma que el Recall@50 sea del 100 % para todos los datasets posibles o para cualquier conjunto de consultas.

---

# DOCUMENTACIÓN Y SOPORTE

## 20. Estructura principal del repositorio

```text
USearch-BallTree-BranchAndBound/
├── CMakeLists.txt
├── README.md
├── README_USEARCH_ORIGINAL.md
├── requirements-data.txt
├── LICENSE
├── include/
│   └── usearch/
│       ├── balltree.hpp
│       ├── balltree_index_dense_core.hpp
│       ├── index.hpp
│       ├── index_dense.hpp
│       └── index_plugins.hpp
├── experiment/
│   └── balltree/
│       ├── benchmark_us_k50.cpp
│       ├── benchmark_hnsw_k50.cpp
│       ├── test_punto_especifico.cpp
│       ├── preparar_dataset.py
│       ├── preparar_dense.py
│       └── preparar_glove.py
├── resultados/
│   └── integracion/
│       └── archivos CSV
├── docs/
│   └── Nearest_k_BallTree_MarelaMendoza.pdf
├── numkong/
└── stringzilla/
```

Las carpetas `build`, `datasets`, `downloads` y `.venv` se generan localmente y no forman parte de la entrega.

## 21. Problemas frecuentes

### Error: `cmake: command not found`

CMake no está instalado o la terminal no tiene acceso a su ejecutable.

Solución: instalar CMake en el entorno MSYS2 correspondiente y volver a abrir la terminal.

### Error: `ninja: command not found`

Instalar Ninja en el mismo entorno utilizado por CMake y el compilador.

### Error: no se encuentra `CMakeLists.txt`

El comando se está ejecutando desde una carpeta incorrecta.

Solución: entrar en la raíz del repositorio, donde se encuentra `CMakeLists.txt`.

### Error: faltan NumKong o StringZilla

Ejecutar:

```bash
git submodule update --init --recursive
```

### Error: no se puede abrir `metadata.txt` o `train.bin`

Los datasets todavía no están preparados, o los benchmarks se ejecutan desde una carpeta incorrecta.

Solución: ejecutar el script `preparar_dense.py` y asegurarse de estar en la raíz del repositorio.

### Error de configuración anterior de CMake

Si se cambió de Clang a GCC o se cambió de entorno, generar nuevamente la configuración utilizando `cmake --fresh` o una carpeta de compilación diferente.

### Advertencias sobre `align` o `std::move`

Dependiendo del compilador, pueden aparecer advertencias asociadas a atributos de alineación o llamadas no calificadas a `std::move`.

En los entornos probados, estas advertencias no impidieron compilar ni ejecutar la prueba funcional.

No deben confundirse con errores de compilación. Sin embargo, para nuevas plataformas, conviene revisar la compatibilidad de los atributos de alineación.

### El benchmark tarda demasiado

Es esperable que los experimentos completos requieran mucho más tiempo que la prueba funcional.

La búsqueda exacta de Ball Tree puede ser sustancialmente más lenta que HNSW en estos datasets.

Para verificar rápidamente que el proyecto funciona, utilizar primero `run_point_test`.

## 22. Informe académico

El informe técnico está disponible aquí:

[**Informe ACM — Ball Tree, Best-First Search y Branch-and-Bound**](docs/Nearest_k_BallTree_MarelaMendoza.pdf)

El documento contiene:

- Fundamentos teóricos.
- Diseño de Ball Tree.
- Integración con USearch.
- Metodología experimental.
- Evaluación con SIFT-1M y GloVe-100.
- Comparación con HNSW.
- Resultados y gráficos.
- Discusión y conclusiones.

## 23. Conclusiones

El proyecto implementó Ball Tree como alternativa condicional a HNSW dentro del flujo experimental de USearch.

La combinación de Best-First Search y Branch-and-Bound permitió recuperar todos los vecinos de referencia en las consultas seleccionadas de los dos datasets evaluados.

La principal ventaja observada fue la exactitud de recuperación.

La principal desventaja fue el mayor costo de consulta frente a HNSW.

Por tanto, el proyecto demuestra un compromiso entre exactitud y tiempo de búsqueda, bajo las condiciones experimentales documentadas.

## 24. Créditos y referencias

Este trabajo académico se desarrolló tomando como base USearch, proyecto de código abierto creado por Unum Cloud y sus colaboradores.

Se conservan la licencia y las atribuciones correspondientes.

Referencias principales:

- [USearch — repositorio original](https://github.com/unum-cloud/USearch)
- [ANN-Benchmarks](https://github.com/erikbern/ann-benchmarks)
- [NumKong](https://github.com/ashvardanian/NumKong)
- [StringZilla](https://github.com/ashvardanian/stringzilla)
- Malkov, Y. A. y Yashunin, D. A. *Efficient and Robust Approximate Nearest Neighbor Search Using Hierarchical Navigable Small World Graphs*.
- Omohundro, S. M. *Five Balltree Construction Algorithms*.
- Pennington, J., Socher, R. y Manning, C. D. *GloVe: Global Vectors for Word Representation*.

La documentación original de USearch se conserva en `README_USEARCH_ORIGINAL.md`.