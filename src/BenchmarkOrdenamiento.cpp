#include "BenchmarkOrdenamiento.hpp"
#include "OrdenamientoProduccion.hpp"

#include <cstdio>
#include <limits>
#include <random>
#include <utility>

namespace Bakery {

std::string nombreEstadoLista(EstadoLista estado) {
    switch (estado) {
        case EstadoLista::ALEATORIO:     return "Aleatorio";
        case EstadoLista::CASI_ORDENADO: return "Casi Ordenado";
        case EstadoLista::ORDENADO:      return "Ordenado";
        case EstadoLista::INVERSO:       return "Inverso";
    }
    return "Desconocido";
}

std::string nombreAlgoritmo(AlgoritmoOrdenamiento algo) {
    switch (algo) {
        case AlgoritmoOrdenamiento::INSERTION_SORT: return "InsertionSort";
        case AlgoritmoOrdenamiento::MERGE_SORT:     return "MergeSort";
        case AlgoritmoOrdenamiento::QUICK_SORT:     return "QuickSort";
    }
    return "Desconocido";
}

std::string nombreCriterio(CriterioOrdenamiento criterio) {
    switch (criterio) {
        case CriterioOrdenamiento::HORA_ENTREGA:   return "Hora de Entrega";
        case CriterioOrdenamiento::TIEMPO_PROCESO: return "Tiempo de Proceso";
        case CriterioOrdenamiento::PRIORIDAD:      return "Prioridad";
    }
    return "Desconocido";
}

std::string ResultadoBenchmark::getNombreEstado() const {
    return nombreEstadoLista(estado);
}

std::string ResultadoBenchmark::getNombreAlgoritmo() const {
    return nombreAlgoritmo(algoritmo);
}

std::string ResultadoBenchmark::getNombreCriterio() const {
    return nombreCriterio(criterio);
}

Designar::DynArray<TareaProduccion> generarListaPrueba(int n, EstadoLista estado, CriterioOrdenamiento criterio) {
    if (n <= 0) {
        return Designar::DynArray<TareaProduccion>();
    }

    Designar::DynArray<TareaProduccion> tareas(static_cast<Designar::nat_t>(n));

    static const char* SKUS_PANADERIA[] = {
        "PAN-JAM-001", "PAN-CAN-001", "PAN-CAM-001", "PAN-GOL-001", "PAN-CAC-001",
        "PAN-DUL-001", "PAN-INT-001", "PAN-BRI-001", "PAN-CRO-001", "PAN-BAG-001"
    };
    static const char* HORNOS[] = {
        "Horno Rotativo", "Horno de Solera", "Horno de Conveccion"
    };

    const Designar::rng_seed_t semilla =
        20261127ULL +
        static_cast<Designar::rng_seed_t>(n) * 131ULL +
        static_cast<Designar::rng_seed_t>(estado) * 17ULL +
        static_cast<Designar::rng_seed_t>(criterio) * 7ULL;
    Designar::rng_t rng(semilla);

    std::uniform_int_distribution<int> distSku(0, 9);
    std::uniform_int_distribution<int> distHora(360, 1080);     // 06:00 AM - 06:00 PM
    std::uniform_int_distribution<int> distProceso(35, 300);    // 35 - 300 min
    std::uniform_int_distribution<int> distHorno(0, 2);
    std::uniform_int_distribution<int> distPrio(1, 3);

    for (int i = 0; i < n; ++i) {
        char idBuf[24];
        std::snprintf(idBuf, sizeof(idBuf), "ORD-%04d", i + 1);
        tareas.append(TareaProduccion(
            idBuf,
            SKUS_PANADERIA[distSku(rng)],
            distHora(rng),
            distProceso(rng),
            HORNOS[distHorno(rng)],
            distPrio(rng)
        ));
    }

    if (estado == EstadoLista::ALEATORIO) {
        for (int i = n - 1; i > 0; --i) {
            std::uniform_int_distribution<int> distPos(0, i);
            int j = distPos(rng);
            if (i != j) {
                std::swap(tareas[static_cast<Designar::nat_t>(i)],
                          tareas[static_cast<Designar::nat_t>(j)]);
            }
        }
        return tareas;
    }

    // Para ORDENADO, CASI_ORDENADO e INVERSO partimos de una secuencia ordenada con MergeSort O(n log n)
    ordenarPlanificacion(tareas, AlgoritmoOrdenamiento::MERGE_SORT, criterio);

    if (estado == EstadoLista::INVERSO) {
        for (int i = 0; i < n / 2; ++i) {
            std::swap(tareas[static_cast<Designar::nat_t>(i)],
                      tareas[static_cast<Designar::nat_t>(n - 1 - i)]);
        }
    } else if (estado == EstadoLista::CASI_ORDENADO && n >= 2) {
        // Pequeños desplazamientos locales (~5% de elementos) simulando cambios menores del día anterior
        int numIntercambios = std::max(1, n / 20);
        std::uniform_int_distribution<int> distIdx(0, n - 2);
        std::uniform_int_distribution<int> distOffset(1, 3);
        for (int k = 0; k < numIntercambios; ++k) {
            int idx = distIdx(rng);
            int destino = std::min(n - 1, idx + distOffset(rng));
            if (idx != destino) {
                std::swap(tareas[static_cast<Designar::nat_t>(idx)],
                          tareas[static_cast<Designar::nat_t>(destino)]);
            }
        }
    }

    return tareas;
}

double medirTiempoEjecucion(Designar::DynArray<TareaProduccion>& tareas,
                            AlgoritmoOrdenamiento algo,
                            CriterioOrdenamiento criterio) {
    // Cronómetro de alta precisión de DeSiGNAR (header-only vía Designar::clock_t)
    const Designar::time_point_t inicio = Designar::clock_t::now();
    ordenarPlanificacion(tareas, algo, criterio);
    const Designar::time_point_t fin = Designar::clock_t::now();

    return std::chrono::duration<double, std::micro>(fin - inicio).count();
}

ResultadoBenchmark ejecutarBenchmarkIndividual(const Designar::DynArray<TareaProduccion>& listaBase,
                                               AlgoritmoOrdenamiento algo,
                                               CriterioOrdenamiento criterio,
                                               EstadoLista estado,
                                               int repeticiones) {
    const int reps = std::max(1, repeticiones);
    double minUs = std::numeric_limits<double>::max();
    double maxUs = 0.0;
    double sumUs = 0.0;

    for (int r = 0; r < reps; ++r) {
        Designar::DynArray<TareaProduccion> copiaPrueba = listaBase;
        double tiempoUs = medirTiempoEjecucion(copiaPrueba, algo, criterio);
        if (tiempoUs < minUs) {
            minUs = tiempoUs;
        }
        if (tiempoUs > maxUs) {
            maxUs = tiempoUs;
        }
        sumUs += tiempoUs;
    }

    double promUs = sumUs / static_cast<double>(reps);
    promUs = std::clamp(promUs, minUs, maxUs);

    ResultadoBenchmark res;
    res.algoritmo = algo;
    res.criterio = criterio;
    res.estado = estado;
    res.tamano = static_cast<int>(listaBase.size());
    res.repeticiones = reps;
    res.tiempoMinimoUs = minUs;
    res.tiempoPromedioUs = promUs;
    res.tiempoMaximoUs = maxUs;
    res.tiempoMicrosegundos = promUs;
    return res;
}

Designar::DynArray<ResultadoBenchmark> ejecutarBenchmarkCompleto(int n,
                                                                 CriterioOrdenamiento criterio,
                                                                 int repeticiones) {
    const EstadoLista estados[] = {
        EstadoLista::ALEATORIO,
        EstadoLista::CASI_ORDENADO,
        EstadoLista::ORDENADO,
        EstadoLista::INVERSO
    };

    const AlgoritmoOrdenamiento algoritmos[] = {
        AlgoritmoOrdenamiento::INSERTION_SORT,
        AlgoritmoOrdenamiento::MERGE_SORT,
        AlgoritmoOrdenamiento::QUICK_SORT
    };

    Designar::DynArray<ResultadoBenchmark> resultados(12);

    for (auto estado : estados) {
        Designar::DynArray<TareaProduccion> listaBase = generarListaPrueba(n, estado, criterio);
        for (auto algo : algoritmos) {
            resultados.append(ejecutarBenchmarkIndividual(listaBase, algo, criterio, estado, repeticiones));
        }
    }

    return resultados;
}

Designar::DynArray<ResultadoBenchmark> ejecutarSuiteBenchmark(CriterioOrdenamiento criterio,
                                                              int repeticiones) {
    const int tamanos[] = {20, 50, 100, 500, 1000};
    Designar::DynArray<ResultadoBenchmark> suite(60);

    for (int n : tamanos) {
        Designar::DynArray<ResultadoBenchmark> parcial = ejecutarBenchmarkCompleto(n, criterio, repeticiones);
        for (Designar::nat_t i = 0; i < parcial.size(); ++i) {
            suite.append(parcial[i]);
        }
    }

    return suite;
}

} // namespace Bakery
