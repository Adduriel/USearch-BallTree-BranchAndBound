#pragma once

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <numeric>
#include <random>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <memory>
#include <limits>

using namespace std;
using Clock = chrono::steady_clock;
using Punto = vector<float>;
using Vecino = pair<double, int>;

inline double distancia(const Punto& a, const Punto& b) {
    double suma = 0;

    for (size_t i = 0; i < a.size(); i++) {
        double diferencia = double(a[i]) - b[i];
        suma += diferencia * diferencia;
    }

    return sqrt(suma);
}

struct Nodo {
    Punto centro;
    double radio = 0;
    vector<int> indices;

    unique_ptr<Nodo> izquierda;
    unique_ptr<Nodo> derecha;

    bool esHoja() const { return !izquierda && !derecha; }
};

struct Region {
    double limite;
    const Nodo* nodo;
};

struct CompararRegion {
    bool operator()(const Region& a, const Region& b) const { return a.limite > b.limite; }
};

class BallTree {
  private:
    const vector<Punto>& datos;
    unique_ptr<Nodo> raiz;
    int tamanoHoja;
    long long distanciasCalculadas = 0;
    long long puntosVisitados = 0;

    unique_ptr<Nodo> construir(vector<int> ids) {
        auto nodo = make_unique<Nodo>();

        int n = int(ids.size());
        int dim = int(datos[0].size());

        vector<double> centro(dim, 0.0);

        for (int id : ids) {
            for (int j = 0; j < dim; j++) {
                centro[j] += double(datos[id][j]) / n;
            }
        }

        nodo->centro.resize(dim);

        for (int j = 0; j < dim; j++) {
            nodo->centro[j] = float(centro[j]);
        }

        for (int id : ids) {
            nodo->radio = max(nodo->radio, distancia(nodo->centro, datos[id]));
        }

        nodo->radio = nextafter(nodo->radio, numeric_limits<double>::infinity());

        if (n <= tamanoHoja) {
            nodo->indices = move(ids);
            return nodo;
        }

        int pivoteA = ids[0];
        int pivoteB = pivoteA;
        double maxima = -1;

        for (int id : ids) {
            double d = distancia(datos[pivoteA], datos[id]);

            if (d > maxima) {
                maxima = d;
                pivoteB = id;
            }
        }

        pivoteA = pivoteB;
        maxima = -1;

        for (int id : ids) {
            double d = distancia(datos[pivoteA], datos[id]);

            if (d > maxima) {
                maxima = d;
                pivoteB = id;
            }
        }

        vector<int> izquierda, derecha;

        for (int id : ids) {
            double da = distancia(datos[id], datos[pivoteA]);
            double db = distancia(datos[id], datos[pivoteB]);

            if (da <= db)
                izquierda.push_back(id);
            else
                derecha.push_back(id);
        }

        if (izquierda.empty() || derecha.empty()) {
            izquierda.assign(ids.begin(), ids.begin() + n / 2);

            derecha.assign(ids.begin() + n / 2, ids.end());
        }

        nodo->izquierda = construir(move(izquierda));
        nodo->derecha = construir(move(derecha));

        return nodo;
    }

    double limiteInferior(const Punto& q, const Nodo* nodo) {
        distanciasCalculadas++;

        return max(0.0, distancia(q, nodo->centro) - nodo->radio);
    }

  public:
    BallTree(const vector<Punto>& puntos, int hoja = 32) : datos(puntos), tamanoHoja(max(1, hoja)) {
        vector<int> ids(datos.size());
        iota(ids.begin(), ids.end(), 0);

        if (!ids.empty()) {
            raiz = construir(move(ids));
        }
    }

    vector<int> buscar(const Punto& consulta, int k) {
        distanciasCalculadas = 0;
        puntosVisitados = 0;

        if (!raiz || k <= 0)
            return {};

        k = min(k, int(datos.size()));

        priority_queue<Region, vector<Region>, CompararRegion> pendientes;

        priority_queue<Vecino> mejores;

        pendientes.push({limiteInferior(consulta, raiz.get()), raiz.get()});

        while (!pendientes.empty()) {
            Region actual = pendientes.top();
            pendientes.pop();

            if (int(mejores.size()) == k && actual.limite > mejores.top().first) {
                break;
            }

            const Nodo* nodo = actual.nodo;

            if (nodo->esHoja()) {
                for (int id : nodo->indices) {
                    puntosVisitados++;
                    distanciasCalculadas++;

                    double d = distancia(consulta, datos[id]);
                    Vecino candidato = {d, id};

                    if (int(mejores.size()) < k) {
                        mejores.push(candidato);
                    } else if (candidato < mejores.top()) {
                        mejores.pop();
                        mejores.push(candidato);
                    }
                }
            } else {
                const Nodo* hijos[2] = {nodo->izquierda.get(), nodo->derecha.get()};

                for (const Nodo* hijo : hijos) {
                    double limite = limiteInferior(consulta, hijo);

                    if (int(mejores.size()) < k || limite <= mejores.top().first) {
                        pendientes.push({limite, hijo});
                    }
                }
            }
        }

        vector<Vecino> ordenados;

        while (!mejores.empty()) {
            ordenados.push_back(mejores.top());
            mejores.pop();
        }

        sort(ordenados.begin(), ordenados.end());

        vector<int> resultado;

        for (auto& vecino : ordenados) {
            resultado.push_back(vecino.second);
        }

        return resultado;
    }

    long long getDistancias() const { return distanciasCalculadas; }

    long long getVisitados() const { return puntosVisitados; }
};

inline vector<int> fuerzaBruta(const vector<Punto>& datos, const Punto& consulta, int k) {
    vector<Vecino> vecinos;
    vecinos.reserve(datos.size());

    for (int i = 0; i < int(datos.size()); i++) {
        vecinos.push_back({distancia(consulta, datos[i]), i});
    }

    k = min(k, int(vecinos.size()));

    partial_sort(vecinos.begin(), vecinos.begin() + k, vecinos.end());

    vector<int> resultado;

    for (int i = 0; i < k; i++) {
        resultado.push_back(vecinos[i].second);
    }

    return resultado;
}

inline double recall(const vector<int>& encontrados, const vector<int>& exactos) {
    if (exactos.empty())
        return 1.0;

    int correctos = 0;

    for (int id : encontrados) {
        if (find(exactos.begin(), exactos.end(), id) != exactos.end()) {
            correctos++;
        }
    }

    return double(correctos) / exactos.size();
}
