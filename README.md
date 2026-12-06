# USearch — Ball Tree con Best-First Search y Branch-and-Bound

**Proyecto final de Estructuras de Datos y Algoritmos**

- **Autora:** Marela Dafne Mendoza Sueros
- **Universidad:** Universidad Católica San Pablo
- **Lenguaje:** C++20
- **Sistema de desarrollo:** Windows + MSYS2 CLANG64
**Proyecto base:** [USearch](https://github.com/unum-cloud/USearch)

## Descripción

Este proyecto implementa una estructura **Ball Tree** como alternativa a **Hierarchical Navigable Small World (HNSW)** en USearch, utilizando una estrategia de búsqueda Best-First y poda mediante Branch-and-Bound.

El objetivo es mejorar la exactitud de recuperación de los *k* vecinos más cercanos, priorizando Recall@50 sobre la latencia de consulta.

La implementación está integrada mediante una variante alternativa de `index_dense_gt`, activada durante la compilación.

## Resultados principales

Se evaluaron dos conjuntos de datos con más de un millón de vectores y 50 consultas por conjunto.

| Dataset | Algoritmo | Recall@50 | Construcción (s) | Consulta (ms) |
|---|---|---:|---:|---:|
| SIFT-1M | Ball Tree | **100.00 %** | 15.903 | 215.890 |
| SIFT-1M | HNSW | 90.24 % | 492.868 | 0.328 |
| GloVe-100 | Ball Tree | **100.00 %** | 15.763 | 469.872 |
| GloVe-100 | HNSW | 63.48 % | 603.206 | 0.314 |

La mejora fue de **9.76 puntos porcentuales en SIFT-1M** y **36.52 puntos porcentuales en GloVe-100**.

Ball Tree recuperó los 50 vecinos de referencia en cada una de las 50 consultas evaluadas de ambos conjuntos.

Estos resultados corresponden a la configuración experimental utilizada. HNSW presentó menor latencia de consulta, mientras que Ball Tree priorizó la exactitud.

## Arquitectura

La implementación utiliza tres componentes:

- **Ball Tree:** estructura jerárquica de regiones delimitadas por centros y radios.
- **Best-First Search:** explora primero las regiones con menor límite inferior de distancia.
- **Branch-and-Bound:** descarta regiones que no pueden contener mejores vecinos.

La integración se realizó en `include/usearch/index_dense.hpp`, conservando la implementación original de HNSW.

La macro:

`USEARCH_REPLACE_HNSW_WITH_BALLTREE`

permite seleccionar la implementación:

| Configuración | Algoritmo |
|---|---|
| Sin definir la macro | HNSW original |
| Con la macro definida | Ball Tree |

El núcleo alternativo se encuentra en `include/usearch/balltree_index_dense_core.hpp`.

La implementación de Ball Tree admite las operaciones utilizadas en los experimentos y emplea vectores `float32` con distancia euclidiana cuadrática. No reproduce todas las funciones avanzadas de la API original de USearch.

## Estructura del código

| Archivo | Función |
|---|---|
| `include/usearch/balltree.hpp` | Implementación de Ball Tree |
| `include/usearch/balltree_index_dense_core.hpp` | Adaptador de Ball Tree |
| `include/usearch/index_dense.hpp` | Selección del algoritmo |
| `experiment/balltree/benchmark_us_k50.cpp` | Benchmark de Ball Tree |
| `experiment/balltree/benchmark_hnsw_k50.cpp` | Benchmark de HNSW |
| `experiment/balltree/test_punto_especifico.cpp` | Validación de una consulta |
| `experiment/balltree/preparar_dense.py` | Conversión y normalización de datasets |
| `CMakeLists.txt` | Configuración de compilación |
| `requirements-data.txt` | Dependencias de Python |

## 1. Requisitos

Para compilar se necesita un compilador compatible con C++20, CMake 3.20 o superior y Ninja.

El entorno utilizado durante el desarrollo fue Windows con MSYS2 CLANG64 y Clang/LLVM.

Para preparar los datasets también se requiere Python 3.10 o superior, NumPy y h5py.

El repositorio utiliza los submódulos NumKong y StringZilla.

### Verificar herramientas

En la terminal de MSYS2 CLANG64:

```bash
clang++ --version
cmake --version
ninja --version
```

Si algún comando no se reconoce, es necesario instalar la herramienta correspondiente antes de continuar.

## 2. Obtener el repositorio

Clonar el proyecto incluyendo sus submódulos:

```bash
git clone --recurse-submodules URL_DEL_REPOSITORIO
```

Entrar en la carpeta descargada:

```bash
cd USearch-BallTree-BranchAndBound
```

Si el repositorio ya se descargó sin los submódulos, ejecutar:

```bash
git submodule update --init --recursive
```

Las carpetas `numkong/` y `stringzilla/` deben contener sus archivos de encabezado.

## 3. Compilar mediante CMake

Desde la raíz del repositorio, utilizando la terminal MSYS2 CLANG64:

### Configurar

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

### Compilar

```bash
cmake --build build --parallel 2
```

Los ejecutables se generan en `build/bin/`.

| Ejecutable | Descripción |
|---|---|
| `benchmark_us_k50.exe` | USearch con Ball Tree |
| `benchmark_hnsw_k50.exe` | USearch con HNSW |
| `test_punto_especifico.exe` | Validación funcional |

Para compilar solo uno de los programas:

```bash
cmake --build build --target benchmark_us_k50
```

O bien:

```bash
cmake --build build --target benchmark_hnsw_k50
```

En plataformas distintas de Windows, los ejecutables normalmente no utilizan la extensión `.exe`.

## 4. Ejecutar la prueba funcional

Para ejecutar la validación del punto específico:

```bash
cmake --build build --target run_point_test
```

Esta prueba permite verificar el comportamiento de Ball Tree mediante una comparación con fuerza bruta sobre el caso implementado.

## 5. Obtener los datasets

Los experimentos utilizan dos conjuntos de datos de [ANN-Benchmarks](https://github.com/erikbern/ann-benchmarks).

| Dataset | Entrenamiento | Dimensiones | Consultas disponibles |
|---|---:|---:|---:|
| SIFT-1M | 1 000 000 | 128 | 10 000 |
| GloVe-100 | 1 183 514 | 100 | 10 000 |

Cada dataset contiene vectores de entrenamiento, vectores de consulta y vecinos de referencia precomputados.

### Archivos originales

Descargar:

- [SIFT-128 Euclidean (HDF5)](http://ann-benchmarks.com/sift-128-euclidean.hdf5)
- [GloVe-100 Angular (HDF5)](http://ann-benchmarks.com/glove-100-angular.hdf5)

Guardar ambos archivos en una carpeta `downloads/` dentro del proyecto.

La estructura inicial debe quedar así:

```text
downloads/
├── sift-128-euclidean.hdf5
└── glove-100-angular.hdf5
```

Los archivos HDF5 no están incluidos en el repositorio debido a su tamaño.

## 6. Preparar los datasets

El programa utiliza binarios de tipo `float32`. Para generarlos se incluye el script `experiment/balltree/preparar_dense.py`.

### Instalar dependencias Python

Crear y activar un entorno virtual en Windows:

```bash
py -3 -m venv .venv
source .venv/Scripts/activate
```

Instalar las dependencias:

```bash
python -m pip install -r requirements-data.txt
```

Si `py` no está disponible, puede utilizarse una instalación de Python compatible y crear el entorno virtual con `python -m venv .venv`.

### Convertir SIFT-1M

```bash
python experiment/balltree/preparar_dense.py sift128 downloads/sift-128-euclidean.hdf5 euclidean
```

### Convertir GloVe-100

```bash
python experiment/balltree/preparar_dense.py glove100 downloads/glove-100-angular.hdf5 angular
```

Para GloVe-100, el script normaliza los vectores a longitud unitaria. De esta forma, la distancia euclidiana cuadrática conserva el orden de proximidad asociado a la similitud coseno.

El script también convierte los identificadores de los vecinos de referencia a `int32`.

### Estructura esperada después de la conversión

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

El archivo `metadata.txt` contiene cuatro valores: cantidad de vectores de entrenamiento, cantidad de consultas, dimensiones y número de vecinos de referencia disponibles por consulta.

El archivo `metric.txt` de GloVe-100 debe contener:

```text
angular_normalized_l2
```

**Importante:** los benchmarks deben ejecutarse desde la raíz del repositorio, ya que utilizan rutas relativas a `datasets/`.

## 7. Prueba rápida con SIFT-1M

Antes de ejecutar los experimentos completos, puede realizarse una prueba reducida con 10 000 vectores, 20 consultas y `k=50`.

```bash
cmake --build build --target run_sift_small
```

Este comando ejecuta primero Ball Tree y después HNSW.

En esta configuración, los programas utilizan fuerza bruta como referencia, porque solamente se indexa un subconjunto del dataset.

Los resultados de esta prueba no deben confundirse con los benchmarks principales sobre el millón de vectores.

## 8. Ejecutar los experimentos completos

Los benchmarks principales utilizan los conjuntos completos, las primeras 50 consultas y `k=50`.

### SIFT-1M

```bash
cmake --build build --target run_sift_full
```

Ejecuta:

```bash
./build/bin/benchmark_us_k50.exe sift128 1000000 50 50
./build/bin/benchmark_hnsw_k50.exe sift128 1000000 50 50 64
```

### GloVe-100

```bash
cmake --build build --target run_glove_full
```

Ejecuta:

```bash
./build/bin/benchmark_us_k50.exe glove100 1183514 50 50
./build/bin/benchmark_hnsw_k50.exe glove100 1183514 50 50 64
```

Los comandos completos utilizan los archivos oficiales de vecinos de referencia, puesto que se indexa todo el conjunto de entrenamiento.

La ejecución puede consumir una cantidad considerable de memoria y tiempo, especialmente durante la construcción del índice HNSW.

## 9. Parámetros experimentales

La configuración principal fue la siguiente:

| Parámetro | Valor |
|---|---|
| Consultas evaluadas | 50 |
| Vecinos solicitados | k = 50 |
| HNSW M | 16 |
| HNSW expansión de construcción | 128 |
| HNSW expansión de búsqueda | 64 |
| Ball Tree: tamaño máximo de hoja | 32 |
| Representación de vectores | float32 |
| Métrica del índice | L2 cuadrática |

Los experimentos se ejecutaron de manera independiente para cada algoritmo.

## 10. Resultados generados

Los benchmarks imprimen en la terminal la cantidad de vectores, dimensiones, consultas, algoritmo utilizado, Recall@50, tiempo promedio por consulta y tiempo de construcción.

También registran discrepancias respecto a los identificadores de referencia y diagnósticos de distancia.

Los archivos CSV se guardan en:

```text
resultados/integracion/
```

Los nombres de los cuatro resultados principales son:

```text
benchmark_us_sift128_k50.csv
benchmark_hnsw_sift128_k50_ef64.csv
benchmark_us_glove100_k50.csv
benchmark_hnsw_glove100_k50_ef64.csv
```

Los benchmarks agregan nuevas filas al CSV si el archivo ya existe. Para identificar la evaluación principal deben seleccionarse las filas correspondientes al conjunto completo, 50 consultas y `k=50`.

Las mediciones de tiempo pueden variar con el procesador, el compilador, la carga del equipo y otras condiciones de ejecución.

## 11. Validación y alcance

La implementación utiliza cotas inferiores de distancia para determinar qué regiones de Ball Tree pueden descartarse.

Las pruebas funcionales incluyen comparación con fuerza bruta y verificaciones de los identificadores devueltos.

En los experimentos principales, Ball Tree alcanzó Recall@50 del 100 % para las consultas seleccionadas de ambos datasets.

La implementación integrada está destinada al flujo experimental de creación, inserción, construcción y búsqueda. No pretende sustituir toda la API original de USearch ni demostrar que Ball Tree supera a HNSW en cualquier configuración.

## 12. Informe académico

El informe técnico se encuentra en:

[Informe ACM — Ball Tree](docs/Nearest_k_BallTree_MarelaMendoza.pdf)

El documento presenta los fundamentos teóricos, la arquitectura, los detalles de implementación, la metodología experimental, las tablas, las gráficas, la discusión y las conclusiones.

## 13. Referencias y créditos

Este trabajo utiliza como base el proyecto de código abierto USearch, desarrollado por Unum Cloud y sus colaboradores.

Se conservan los avisos de licencia y el reconocimiento a sus autores.

- [USearch](https://github.com/unum-cloud/USearch)
- [ANN-Benchmarks](https://github.com/erikbern/ann-benchmarks)
- Malkov, Y. A. y Yashunin, D. A. *Efficient and Robust Approximate Nearest Neighbor Search Using Hierarchical Navigable Small World Graphs*.
- Omohundro, S. M. *Five Balltree Construction Algorithms*.
- Pennington, J., Socher, R. y Manning, C. D. *GloVe: Global Vectors for Word Representation*.