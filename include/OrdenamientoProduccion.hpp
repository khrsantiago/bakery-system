#ifndef ORDENAMIENTO_PRODUCCION_HPP
#define ORDENAMIENTO_PRODUCCION_HPP

#include <array.hpp>
#include <sort.hpp>
#include "CriteriosOrdenamiento.hpp"

namespace Bakery {

constexpr AlgoritmoOrdenamiento ALGORITMO_PLANIFICACION_DEFECTO =
    AlgoritmoOrdenamiento::INSERTION_SORT;

/**
 * @brief Delegaciones directas a las funciones de ordenamiento de la biblioteca DeSiGNAR.
 */
template <typename Compare>
inline void insertionSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    if (arr.size() <= 1) {
        return;
    }
    Designar::insertion_sort(arr, comp);
}

template <typename Compare>
inline void mergeSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    if (arr.size() <= 1) {
        return;
    }
    Designar::merge_sort(arr, comp);
}

template <typename Compare>
inline void quickSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    if (arr.size() <= 1) {
        return;
    }
    Designar::quicksort(arr, comp);
}

/**
 * @brief Fachada principal para despachar el ordenamiento según el algoritmo y criterio elegidos.
 */
inline void ordenarPlanificacion(Designar::DynArray<TareaProduccion>& tareas,
                                  AlgoritmoOrdenamiento algo,
                                  CriterioOrdenamiento criterio) {
    if (tareas.size() <= 1) {
        return;
    }

    auto ejecutarAlgoritmo = [&](auto comp) {
        switch (algo) {
            case AlgoritmoOrdenamiento::INSERTION_SORT:
                insertionSort(tareas, comp);
                break;
            case AlgoritmoOrdenamiento::MERGE_SORT:
                mergeSort(tareas, comp);
                break;
            case AlgoritmoOrdenamiento::QUICK_SORT:
                quickSort(tareas, comp);
                break;
        }
    };

    switch (criterio) {
        case CriterioOrdenamiento::HORA_ENTREGA:
            ejecutarAlgoritmo(CompararPorHoraEntrega());
            break;
        case CriterioOrdenamiento::TIEMPO_PROCESO:
            ejecutarAlgoritmo(CompararPorTiempoProceso());
            break;
        case CriterioOrdenamiento::PRIORIDAD:
            ejecutarAlgoritmo(CompararPorPrioridad());
            break;
    }
}

/**
 * @brief Sobrecarga predeterminada para la operación diaria en cocina (usa ALGORITMO_PLANIFICACION_DEFECTO).
 */
inline void ordenarPlanificacion(Designar::DynArray<TareaProduccion>& tareas,
                                 CriterioOrdenamiento criterio) {
    ordenarPlanificacion(tareas, ALGORITMO_PLANIFICACION_DEFECTO, criterio);
}

} // namespace Bakery

#endif // ORDENAMIENTO_PRODUCCION_HPP