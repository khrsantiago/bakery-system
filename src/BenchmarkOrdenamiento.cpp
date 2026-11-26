#include "BenchmarkOrdenamiento.hpp"
#include "OrdenamientoProduccion.hpp"

namespace Bakery {

std::string ResultadoBenchmark::getNombreEstado() const {
    switch (estado) {
        case EstadoLista::ALEATORIO:     return "Aleatorio";
        case EstadoLista::CASI_ORDENADO: return "Casi Ordenado";
        case EstadoLista::ORDENADO:      return "Ordenado";
        case EstadoLista::INVERSO:       return "Inverso";
    }
    return "Desconocido";
}

std::string ResultadoBenchmark::getNombreAlgoritmo() const {
    switch (algoritmo) {
        case AlgoritmoOrdenamiento::INSERTION_SORT: return "InsertionSort";
        case AlgoritmoOrdenamiento::MERGE_SORT:     return "MergeSort";
        case AlgoritmoOrdenamiento::QUICK_SORT:     return "QuickSort";
    }
    return "Desconocido";
}

Designar::DynArray<TareaProduccion> generarListaPrueba(int n, EstadoLista estado, CriterioOrdenamiento criterio) {
    Designar::DynArray<TareaProduccion> tareas(n);

    for (int i = 0; i < n; ++i) {
        std::string id = "ORD-" + std::to_string(i + 1);
        std::string sku = "PAN-SKU-" + std::to_string((i % 10) + 1);
        int hora = 360 + (i * 7) % 600;      // Rango 06:00 AM - 04:00 PM
        int tiempoProc = 30 + (i * 13) % 150; // Rango 30 - 180 min
        std::string horno = (i % 2 == 0) ? "Horno Rotativo" : "Horno de Solera";
        int prio = (i % 3) + 1;

        tareas[i] = TareaProduccion(id, sku, hora, tiempoProc, horno, prio);
    }

    if (estado == EstadoLista::ORDENADO || estado == EstadoLista::CASI_ORDENADO || estado == EstadoLista::INVERSO) {
        ordenarPlanificacion(tareas, AlgoritmoOrdenamiento::INSERTION_SORT, criterio);

        if (estado == EstadoLista::INVERSO) {
            for (int i = 0; i < n / 2; ++i) {
                std::swap(tareas[i], tareas[n - 1 - i]);
            }
        } else if (estado == EstadoLista::CASI_ORDENADO) {
            int numIntercambios = std::max(1, n / 10);
            for (int k = 0; k < numIntercambios; ++k) {
                int idx1 = (k * 7) % n;
                int idx2 = (k * 13 + 1) % n;
                std::swap(tareas[idx1], tareas[idx2]);
            }
        }
    }

    return tareas;
}

double medirTiempoEjecucion(Designar::DynArray<TareaProduccion>& tareas,
                            AlgoritmoOrdenamiento algo,
                            CriterioOrdenamiento criterio) {
    // Cronómetro exclusivo de DeSiGNAR configurado en microsegundos
    Designar::Now crono(Designar::Now::Precision::MICROSECONDS, true);
    
    ordenarPlanificacion(tareas, algo, criterio);
    
    return crono.elapsed(); // Retorna el tiempo transcurrido en microsegundos
}

Designar::DynArray<ResultadoBenchmark> ejecutarBenchmarkCompleto(int n, CriterioOrdenamiento criterio) {
    EstadoLista estados[] = {
        EstadoLista::ALEATORIO,
        EstadoLista::CASI_ORDENADO,
        EstadoLista::ORDENADO,
        EstadoLista::INVERSO
    };

    AlgoritmoOrdenamiento algoritmos[] = {
        AlgoritmoOrdenamiento::INSERTION_SORT,
        AlgoritmoOrdenamiento::MERGE_SORT,
        AlgoritmoOrdenamiento::QUICK_SORT
    };

    Designar::DynArray<ResultadoBenchmark> resultados;

    for (auto estado : estados) {
        Designar::DynArray<TareaProduccion> listaBase = generarListaPrueba(n, estado, criterio);

        for (auto algo : algoritmos) {
            Designar::DynArray<TareaProduccion> copiaPrueba = listaBase;

            double tiempoUs = medirTiempoEjecucion(copiaPrueba, algo, criterio);

            ResultadoBenchmark res;
            res.algoritmo = algo;
            res.criterio = criterio;
            res.estado = estado;
            res.tamano = n;
            res.tiempoMicrosegundos = tiempoUs;

            resultados.append(res);
        }
    }

    return resultados;
}

} // namespace Bakery