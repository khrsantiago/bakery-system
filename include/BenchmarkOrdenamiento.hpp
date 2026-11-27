#ifndef BENCHMARK_ORDENAMIENTO_HPP
#define BENCHMARK_ORDENAMIENTO_HPP

#include <algorithm>
#include <chrono>
#include <string>
#include <types.hpp>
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
 * @brief Estructura que almacena las métricas estadísticas de rendimiento en microsegundos.
 */
struct ResultadoBenchmark {
    AlgoritmoOrdenamiento algoritmo;
    CriterioOrdenamiento criterio;
    EstadoLista estado;
    int tamano;
    int repeticiones;
    double tiempoMinimoUs;
    double tiempoPromedioUs;
    double tiempoMaximoUs;
    double tiempoMicrosegundos;

    std::string getNombreEstado() const;
    std::string getNombreAlgoritmo() const;
    std::string getNombreCriterio() const;
};

/**
 * @brief Utilidades de formato para etiquetas de algoritmos, criterios y escenarios.
 */
std::string nombreAlgoritmo(AlgoritmoOrdenamiento algo);
std::string nombreCriterio(CriterioOrdenamiento criterio);
std::string nombreEstadoLista(EstadoLista estado);

/**
 * @brief Declaraciones de funciones del motor de benchmarking.
 */
Designar::DynArray<TareaProduccion> generarListaPrueba(int n, EstadoLista estado, CriterioOrdenamiento criterio);

double medirTiempoEjecucion(Designar::DynArray<TareaProduccion>& tareas,
                            AlgoritmoOrdenamiento algo,
                            CriterioOrdenamiento criterio);

ResultadoBenchmark ejecutarBenchmarkIndividual(const Designar::DynArray<TareaProduccion>& listaBase,
                                               AlgoritmoOrdenamiento algo,
                                               CriterioOrdenamiento criterio,
                                               EstadoLista estado,
                                               int repeticiones = 15);

Designar::DynArray<ResultadoBenchmark> ejecutarBenchmarkCompleto(int n,
                                                                 CriterioOrdenamiento criterio,
                                                                 int repeticiones = 15);

Designar::DynArray<ResultadoBenchmark> ejecutarSuiteBenchmark(CriterioOrdenamiento criterio,
                                                              int repeticiones = 10);

} // namespace Bakery

#endif // BENCHMARK_ORDENAMIENTO_HPP
