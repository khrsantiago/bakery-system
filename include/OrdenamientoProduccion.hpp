#ifndef ORDENAMIENTO_PRODUCCION_HPP
#define ORDENAMIENTO_PRODUCCION_HPP

#include <Designar/DynArray.hpp>
#include <Designar/sort.hpp>
#include "CriteriosOrdenamiento.hpp"

namespace Bakery {

/**
 * @brief Delegaciones directas a las funciones de ordenamiento de la biblioteca DeSiGNAR.
 */
template <typename Compare>
inline void insertionSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    Designar::insertion_sort(arr, comp);
}

template <typename Compare>
inline void mergeSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    Designar::merge_sort(arr, comp);
}

template <typename Compare>
inline void quickSort(Designar::DynArray<TareaProduccion>& arr, Compare comp) {
    Designar::quicksort(arr, comp);
}

/**
 * @brief Fachada principal para despachar el ordenamiento según el algoritmo y criterio elegidos.
 */
inline void ordenarPlanificacion(Designar::DynArray<TareaProduccion>& tareas,
                                  AlgoritmoOrdenamiento algo,
                                  CriterioOrdenamiento criterio) {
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

} // namespace Bakery

#endif // ORDENAMIENTO_PRODUCCION_HPP