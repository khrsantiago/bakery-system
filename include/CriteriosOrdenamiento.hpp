#ifndef CRITERIOS_ORDENAMIENTO_HPP
#define CRITERIOS_ORDENAMIENTO_HPP

#include "TareaProduccion.hpp"

namespace Bakery {

/**
 * @brief Algoritmos disponibles para el ordenamiento y benchmarking en la GUI.
 */
enum class AlgoritmoOrdenamiento {
    INSERTION_SORT,
    MERGE_SORT,
    QUICK_SORT
};

/**
 * @brief Criterios operativos para priorizar la planificación de cocina.
 */
enum class CriterioOrdenamiento {
    HORA_ENTREGA,      // Prioriza despachar a tiempo los pedidos comprometidos
    TIEMPO_PROCESO,    // Prioriza lotes con mayor duración (fermentación + horneado)
    PRIORIDAD          // Prioriza por nivel de urgencia (1: Alta, 2: Media, 3: Baja)
};

/**
 * @brief Functor de comparación por Hora de Entrega (Ascendente: más temprano primero).
 */
struct CompararPorHoraEntrega {
    bool operator()(const TareaProduccion& t1, const TareaProduccion& t2) const {
        if (t1.getHoraEntrega() != t2.getHoraEntrega()) {
            return t1.getHoraEntrega() < t2.getHoraEntrega();
        }
        // Desempate por nivel de prioridad si coinciden en horario
        return t1.getPrioridad() < t2.getPrioridad();
    }
};

/**
 * @brief Functor de comparación por Tiempo Total de Proceso (Descendente: mayor duración primero).
 */
struct CompararPorTiempoProceso {
    bool operator()(const TareaProduccion& t1, const TareaProduccion& t2) const {
        if (t1.getTiempoTotalProceso() != t2.getTiempoTotalProceso()) {
            return t1.getTiempoTotalProceso() > t2.getTiempoTotalProceso();
        }
        // Desempate por hora de entrega si el tiempo de proceso es idéntico
        return t1.getHoraEntrega() < t2.getHoraEntrega();
    }
};

/**
 * @brief Functor de comparación por Nivel de Prioridad (Ascendente: Prioridad 1 antes que 3).
 */
struct CompararPorPrioridad {
    bool operator()(const TareaProduccion& t1, const TareaProduccion& t2) const {
        if (t1.getPrioridad() != t2.getPrioridad()) {
            return t1.getPrioridad() < t2.getPrioridad();
        }
        // Desempate por hora de entrega si la prioridad es idéntica
        return t1.getHoraEntrega() < t2.getHoraEntrega();
    }
};

} // namespace Bakery

#endif // CRITERIOS_ORDENAMIENTO_HPP