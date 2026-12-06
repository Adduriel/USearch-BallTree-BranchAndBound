
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>

#include <usearch/index.hpp>
#include <usearch/index_dense.hpp>

using namespace std;
using namespace unum::usearch;

struct Punto2D {
    float x, y;
};

double distancia2(Punto2D a, Punto2D b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

int main() {
    vector<Punto2D> puntos = {{1, 1}, {2, 3}, {3, 2}, {5, 5}, {0, 4}, {4, 0}};

    Punto2D consulta = {2, 2};
    const size_t k = 3;

    metric_punned_t metrica(2, metric_kind_t::l2sq_k, scalar_kind_t::f32_k);

    index_dense_t indice = index_dense_t::make(metrica);
    indice.reserve(puntos.size());

    for (size_t i = 0; i < puntos.size(); i++) {
        float vector[] = {puntos[i].x, puntos[i].y};

        auto resultado = indice.add(i, vector);

        if (!resultado) {
            cerr << "Error al insertar punto " << i << '\n';
            return 1;
        }
    }

    indice.build();

    float q[] = {consulta.x, consulta.y};
    auto resultado = indice.search(q, k);

    if (!resultado || resultado.size() != k) {
        cerr << "Error en la busqueda\n";
        return 1;
    }

    vector<size_t> encontrados;

    cout << "Punto Q = (2, 2)\n";
    cout << "Vecinos de Ball Tree:\n";

    for (size_t i = 0; i < resultado.size(); i++) {
        size_t id = resultado[i].member.key;
        encontrados.push_back(id);

        cout << "ID " << id << " | (" << puntos[id].x << ", " << puntos[id].y
             << ") | distancia^2 = " << distancia2(consulta, puntos[id]) << '\n';
    }

    vector<size_t> exactos;

    for (size_t i = 0; i < puntos.size(); i++) {
        exactos.push_back(i);
    }

    sort(exactos.begin(), exactos.end(), [&](size_t a, size_t b) {
        double da = distancia2(consulta, puntos[a]);
        double db = distancia2(consulta, puntos[b]);

        if (da != db)
            return da < db;
        return a < b;
    });

    exactos.resize(k);

    sort(encontrados.begin(), encontrados.end());
    sort(exactos.begin(), exactos.end());

    size_t aciertos = 0;

    for (size_t id : encontrados) {
        if (find(exactos.begin(), exactos.end(), id) != exactos.end()) {
            aciertos++;
        }
    }

    double recall = 100.0 * aciertos / k;

    cout << "\nRecall@" << k << ": " << recall << "%\n";

    if (aciertos == k) {
        cout << "[OK] Coincide con fuerza bruta\n";
    } else {
        cout << "[ERROR] Hay vecinos incorrectos\n";
    }

    return aciertos == k ? 0 : 1;
}
