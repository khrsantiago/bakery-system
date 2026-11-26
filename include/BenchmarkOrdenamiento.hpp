#ifndef BENCHMARK_ORDENAMIENTO_HPP
#define BENCHMARK_ORDENAMIENTO_HPP

#include <string>
#include <now.hpp>
#include <algorithm>
#include <array.hpp>
#include "CriteriosOrdenamiento.hpp"

namespace Bakery {

/**
 * @brief Estado inicial de orden previo de la lista para las pruebas empíricas.
 */
enum class EstadoLista {
    ALEATORIO,
    CASI_ORDENADO,
    ORDENADO,
    INVERSO
};

/**
 * @brief Estructura que almacena los resultados de una prueba de rendimiento en microsegundos.
 */
struct ResultadoBenchmark {
    AlgoritmoOrdenamiento algoritmo;
    CriterioOrdenamiento criterio;
    EstadoLista estado;
    int tamano;
    double tiempoMicrosegundos;

    std::string getNombreEstado() const;
    std::string getNombreAlgoritmo() const;
};

/**
 * @brief Declaraciones de funciones del motor de benchmarking.
 */
Designar::DynArray<TareaProduccion> generarListaPrueba(int n, EstadoLista estado, CriterioOrdenamiento criterio);

double medirTiempoEjecucion(Designar::DynArray<TareaProduccion>& tareas,
                            AlgoritmoOrdenamiento algo,
                            CriterioOrdenamiento criterio);

Designar::DynArray<ResultadoBenchmark> ejecutarBenchmarkCompleto(int n, CriterioOrdenamiento criterio);

} // namespace Bakery

#endif // BENCHMARK_ORDENAMIENTO_HPP