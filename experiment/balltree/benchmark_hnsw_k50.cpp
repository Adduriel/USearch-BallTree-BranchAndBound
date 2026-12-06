#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <stdexcept>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <numeric>
#include <filesystem>

#include <usearch/index.hpp>
#include <usearch/index_dense.hpp>

#ifdef USEARCH_REPLACE_HNSW_WITH_BALLTREE
#error "El benchmark HNSW se compila SIN la macro Ball Tree"
#endif

using namespace std;
using namespace unum::usearch;

namespace fs = std::filesystem;
using Reloj = chrono::steady_clock;

struct Metadata {
    size_t entrenamiento;
    size_t consultas;
    size_t dimensiones;
    size_t vecinos;
};

double tiempoMs(Reloj::time_point inicio) {
    return chrono::duration<double, milli>(Reloj::now() - inicio).count();
}

Metadata leerMetadata(const string& ruta) {
    ifstream archivo(ruta);

    if (!archivo) {
        throw runtime_error("No se pudo abrir metadata: " + ruta);
    }

    Metadata m{};

    if (!(archivo >> m.entrenamiento >> m.consultas >> m.dimensiones >> m.vecinos)) {
        throw runtime_error("Metadata invalida");
    }

    if (m.entrenamiento == 0 || m.consultas == 0 || m.dimensiones == 0 || m.vecinos < 10) {
        throw runtime_error("Metadata incorrecta");
    }

    return m;
}

template <typename T> vector<T> leerBinario(const string& ruta, size_t cantidad) {
    ifstream archivo(ruta, ios::binary);

    if (!archivo) {
        throw runtime_error("No se pudo abrir: " + ruta);
    }

    vector<T> datos(cantidad);

    archivo.read(reinterpret_cast<char*>(datos.data()), static_cast<streamsize>(cantidad * sizeof(T)));

    if (!archivo) {
        throw runtime_error("Lectura incompleta: " + ruta);
    }

    return datos;
}

double distanciaCuadrada(const float* a, const float* b, size_t d) {
    double suma = 0.0;

    for (size_t j = 0; j < d; j++) {
        double diferencia = static_cast<double>(a[j]) - static_cast<double>(b[j]);

        suma += diferencia * diferencia;
    }

    return suma;
}

vector<int> fuerzaBruta(const vector<float>& datos, const float* consulta, size_t n, size_t dimensiones, size_t k) {
    vector<size_t> indices(n);
    iota(indices.begin(), indices.end(), 0);

    auto comparar = [&](size_t a, size_t b) {
        double da = distanciaCuadrada(consulta, datos.data() + a * dimensiones, dimensiones);

        double db = distanciaCuadrada(consulta, datos.data() + b * dimensiones, dimensiones);

        if (da != db) {
            return da < db;
        }

        return a < b;
    };

    partial_sort(indices.begin(), indices.begin() + k, indices.end(), comparar);

    vector<int> resultado;
    resultado.reserve(k);

    for (size_t j = 0; j < k; j++) {
        resultado.push_back(static_cast<int>(indices[j]));
    }

    return resultado;
}

double recallIds(const vector<int>& obtenidos, const vector<int>& exactos, size_t k) {
    size_t aciertos = 0;

    for (int id : obtenidos) {
        if (find(exactos.begin(), exactos.end(), id) != exactos.end()) {
            aciertos++;
        }
    }

    return 100.0 * aciertos / k;
}

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            throw runtime_error("Uso: benchmark_us_replaced.exe <sift128|glove100> <vectores> <consultas>");
        }

        const string dataset = argv[1];

        size_t ef = 64;

        if (argc >= 6) {
            ef = stoull(argv[5]);
        }

        if (ef < 50) {
            throw runtime_error("ef_search debe ser al menos 50");
        }

        if (dataset != "sift128" && dataset != "glove100") {
            throw runtime_error("Dataset no soportado: " + dataset);
        }

        const string carpeta = "datasets/" + dataset + "/";

        if (dataset == "glove100") {
            ifstream metricFile(carpeta + "metric.txt");
            string metricName;
            getline(metricFile, metricName);

            if (metricName != "angular_normalized_l2") {
                throw runtime_error("GloVe debe estar normalizado. Revisa metric.txt");
            }
        }

        size_t k = 50;

        if (argc >= 5) {
            k = stoull(argv[4]);
        }

        Metadata m = leerMetadata(carpeta + "metadata.txt");

        size_t n = 10000;
        size_t consultasN = 20;

        if (argc >= 3) {
            n = stoull(argv[2]);
        }

        if (argc >= 4) {
            consultasN = stoull(argv[3]);
        }

        if (n < k || n > m.entrenamiento || consultasN == 0 || consultasN > m.consultas) {
            throw runtime_error("Cantidad de vectores o consultas invalida");
        }

        const bool completo = n == m.entrenamiento;

        if (k == 0 || k > n) {
            throw runtime_error("Valor de k invalido");
        }

        if (completo && m.vecinos < k) {
            throw runtime_error("Ground truth insuficiente para k solicitado");
        }

        cout << fixed << setprecision(6);

        cout << "===================================\n";
        cout << "USEARCH ORIGINAL - HNSW\n";
        cout << "===================================\n";

        cout << "Dataset: " << dataset << '\n';
        cout << "Vectores: " << n << '\n';
        cout << "Dimensiones: " << m.dimensiones << '\n';
        cout << "Consultas: " << consultasN << '\n';
        cout << "K: " << k << '\n';
        cout << "ef_search: " << ef << '\n';
        cout << "Backend: HNSW\n";
        cout << "HNSW: ACTIVADO\n";

        cout << "\n[1] Cargando vectores...\n";

        vector<float> datos = leerBinario<float>(carpeta + "train.bin", n * m.dimensiones);

        vector<float> consultas = leerBinario<float>(carpeta + "test.bin", consultasN * m.dimensiones);

        vector<int32_t> referencias;

        if (completo) {
            cout << "[2] Cargando ground truth oficial...\n";

            referencias = leerBinario<int32_t>(carpeta + "neighbors.bin", consultasN * m.vecinos);
        } else {
            cout << "[2] Usando fuerza bruta como referencia\n";
        }

        cout << "\n[3] Creando index_dense_t original...\n";

        metric_punned_t metrica(m.dimensiones, metric_kind_t::l2sq_k, scalar_kind_t::f32_k);

        index_dense_config_t configuracion(16, 128, ef);

        index_dense_t indice = index_dense_t::make(metrica, configuracion);

        indice.reserve(n);

        cout << "\n[4] Insertando vectores...\n";

        auto inicioConstruccion = Reloj::now();

        for (size_t i = 0; i < n; i++) {
            const float* punto = datos.data() + i * m.dimensiones;

            auto resultado = indice.add(static_cast<uint64_t>(i), punto);

            if (!resultado) {
                throw runtime_error("Error insertando vector " + to_string(i));
            }

            if ((i + 1) % 100000 == 0) {
                cout << "Insertados: " << i + 1 << "/" << n << '\n';
            }
        }

        if (indice.size() != n) {
            throw runtime_error("Cantidad de vectores incorrecta");
        }

        cout << "\n[5] Construyendo HNSW...\n";

        double construccionMs = tiempoMs(inicioConstruccion);

        cout << "Construccion: " << construccionMs / 1000.0 << " segundos\n";

        cout << "\n[6] Ejecutando consultas...\n";

        double sumaRecall = 0.0;
        double sumaTiempo = 0.0;

        size_t discrepanciasIds = 0;
        size_t diferenciasDistancia = 0;

        for (size_t i = 0; i < consultasN; i++) {
            const float* q = consultas.data() + i * m.dimensiones;

            auto inicioBusqueda = Reloj::now();

            auto resultado = indice.search(q, k);

            sumaTiempo += tiempoMs(inicioBusqueda);

            if (!resultado) {
                throw runtime_error("Fallo de busqueda en consulta " + to_string(i));
            }

            if (resultado.size() != k) {
                throw runtime_error("Cantidad incorrecta de vecinos");
            }

            vector<int> encontrados;
            encontrados.reserve(k);

            for (size_t j = 0; j < resultado.size(); j++) {
                uint64_t id = resultado[j].member.key;

                if (id >= n) {
                    throw runtime_error("ID fuera de rango");
                }

                int idInt = static_cast<int>(id);

                if (find(encontrados.begin(), encontrados.end(), idInt) != encontrados.end()) {
                    throw runtime_error("ID duplicado en resultado");
                }

                encontrados.push_back(idInt);
            }

            vector<int> exactos;
            exactos.reserve(k);

            if (completo) {
                for (size_t j = 0; j < k; j++) {
                    int32_t id = referencias[i * m.vecinos + j];

                    if (id < 0 || static_cast<size_t>(id) >= n) {
                        throw runtime_error("ID oficial invalido");
                    }

                    exactos.push_back(id);
                }
            } else {
                exactos = fuerzaBruta(datos, q, n, m.dimensiones, k);
            }

            double recallConsulta = recallIds(encontrados, exactos, k);

            sumaRecall += recallConsulta;

            if (recallConsulta < 100.0) {
                discrepanciasIds++;

                double peorObtenida = 0.0;
                double peorExacta = 0.0;

                for (int id : encontrados) {
                    peorObtenida =
                        max(peorObtenida, distanciaCuadrada(q, datos.data() + static_cast<size_t>(id) * m.dimensiones,
                                                            m.dimensiones));
                }

                for (int id : exactos) {
                    peorExacta =
                        max(peorExacta, distanciaCuadrada(q, datos.data() + static_cast<size_t>(id) * m.dimensiones,
                                                          m.dimensiones));
                }

                double diferencia = peorObtenida - peorExacta;

                double tolerancia = 1e-9 * max(1.0, peorExacta);

                if (diferencia > tolerancia) {
                    diferenciasDistancia++;

                    cout << "[DIAGNOSTICO] Consulta " << i << ": HNSW obtuvo una distancia mayor que la referencia\n";
                } else {
                    cout << "[DIAGNOSTICO] Consulta " << i << ": diferencia de IDs sin " << "perdida detectada en distancia top-k\n";
                }
            }

            if ((i + 1) % 100 == 0 || i + 1 == consultasN) {
                cout << "Consultas: " << i + 1 << "/" << consultasN << '\n';
            }
        }

        double recallFinal = sumaRecall / consultasN;

        double tiempoPromedio = sumaTiempo / consultasN;

        cout << "\n===================================\n";
        cout << "RESULTADOS FINALES\n";
        cout << "===================================\n";

        cout << "Algoritmo: HNSW\n";
        cout << "API: index_dense_t\n";

        cout << "Referencia: " << (completo ? "Oficial" : "FuerzaBruta") << '\n';

        cout << "Recall@" << k << ": " << recallFinal << "%\n";

        cout << "Tiempo promedio: " << tiempoPromedio << " ms/consulta\n";

        cout << "Construccion: " << construccionMs / 1000.0 << " segundos\n";

        cout << "Consultas con IDs discrepantes: " << discrepanciasIds << '\n';

        cout << "Alertas de distancia: " << diferenciasDistancia << '\n';

        fs::create_directories("resultados/integracion");

        const string salida = "resultados/integracion/benchmark_hnsw_" + dataset + "_k" + to_string(k) + "_ef" + to_string(ef) + ".csv";

        bool encabezado = true;

        {
            ifstream anterior(salida, ios::binary);

            if (anterior && anterior.peek() != EOF) {
                encabezado = false;
            }
        }

        ofstream csv(salida, ios::app);

        if (!csv) {
            throw runtime_error("No se pudo guardar el CSV");
        }

        if (encabezado) {
            csv << "Dataset,Vectores,Dimensiones,Consultas,"
                << "K,Backend,Referencia,RecallAtK,"
                << "Tiempo_ms,Construccion_ms,"
                << "DiscrepanciasIDs,AlertasDistancia\n";
        }

        csv << dataset << ',' << n << ',' << m.dimensiones << ',' << consultasN << ',' << k << ',' << "HNSW,"
            << (completo ? "Oficial" : "FuerzaBruta") << ',' << recallFinal << ',' << tiempoPromedio << ','
            << construccionMs << ',' << discrepanciasIds << ',' << diferenciasDistancia << '\n';

        cout << "\nCSV guardado en: " << salida << '\n';

        cout << "\nBENCHMARK TERMINADO\n";

        return 0;

    } catch (const exception& e) {
        cerr << "\n[ERROR] " << e.what() << '\n';

        return 1;
    }
}