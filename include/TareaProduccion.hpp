#ifndef TAREA_PRODUCCION_HPP
#define TAREA_PRODUCCION_HPP

#include <string>
#include <cstdio>

namespace Bakery {

/**
 * @brief Clase que representa una tarea o lote de producción para la cocina.
 * Modulo de Planificacion Diaria y Algoritmos de Ordenamiento (Semana 4).
 */
class TareaProduccion {
private:
    std::string idOrden;             // Identificador único de la orden (ej. "ORD-2026-001")
    std::string skuProducto;         // SKU del producto a hornear (ej. "PAN-CAM-001")
    int horaEntrega;                 // Hora de entrega en minutos desde inicio del día (ej. 480 = 08:00 AM)
    int tiempoTotalProceso;          // Tiempo total (fermentación + horneado) en minutos
    std::string tipoHorno;           // Tipo de horno requerido (ej. "Horno Rotativo", "Horno de Solera")
    int prioridad;                   // Nivel de urgencia (1: Alta, 2: Media, 3: Baja)

public:
    // Constructor por defecto
    TareaProduccion() 
        : idOrden(""), skuProducto(""), horaEntrega(0), 
          tiempoTotalProceso(0), tipoHorno("Generico"), prioridad(3) {}

    // Constructor parametrizado
    TareaProduccion(const std::string& id, const std::string& sku, int horaEnt, 
                    int tiempoProc, const std::string& horno, int prio)
        : idOrden(id), skuProducto(sku), horaEntrega(horaEnt), 
          tiempoTotalProceso(tiempoProc), tipoHorno(horno), prioridad(prio) {}

    // Getters
    std::string getIdOrden() const { return idOrden; }
    std::string getSkuProducto() const { return skuProducto; }
    int getHoraEntrega() const { return horaEntrega; }
    int getTiempoTotalProceso() const { return tiempoTotalProceso; }
    std::string getTipoHorno() const { return tipoHorno; }
    int getPrioridad() const { return prioridad; }

    // Setters
    void setIdOrden(const std::string& id) { idOrden = id; }
    void setSkuProducto(const std::string& sku) { skuProducto = sku; }
    void setHoraEntrega(int hora) { horaEntrega = hora; }
    void setTiempoTotalProceso(int tiempo) { tiempoTotalProceso = tiempo; }
    void setTipoHorno(const std::string& horno) { tipoHorno = horno; }
    void setPrioridad(int prio) { prioridad = prio; }

    // Formateador auxiliar de la hora de entrega a formato legible (HH:MM) para ImGui
    std::string getHoraEntregaFormateada() const {
        int horas = horaEntrega / 60;
        int minutos = horaEntrega % 60;
        char buffer[16];
        std::snprintf(buffer, sizeof(buffer), "%02d:%02d", horas, minutos);
        return std::string(buffer);
    }
};

} // namespace Bakery

#endif // TAREA_PRODUCCION_HPP
