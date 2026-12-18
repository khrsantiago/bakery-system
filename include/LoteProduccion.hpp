#ifndef LOTE_PRODUCCION_HPP
#define LOTE_PRODUCCION_HPP

#include <cstdio>
#include <string>
#include <iostream>
#include <list.hpp> // DeSiGNAR: SLList
#include "ProductoPanaderia.hpp"

// Evento individual dentro de la línea de tiempo del lote
struct EventoTrazabilidad
{
    std::string etapa;       // Ej. "Pesaje", "Amasado", "Fermentación", "Horneado"
    std::string descripcion; // Detalles (temperatura, tiempo, observaciones)
    std::string responsable; // Nombre del maestro panadero u operario
    fecha fechaEvento;

    void mostrarInfo() const
    {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d %02d:%02d:%02d",
                      fechaEvento.dia, fechaEvento.mes, fechaEvento.anio,
                      fechaEvento.hora, fechaEvento.minuto, fechaEvento.segundo);
        std::cout << "  [" << buf << "] "
                  << etapa << " | " << descripcion
                  << " (Responsable: " << responsable << ")\n";
    }
};

class LoteProduccion
{
private:
    std::string codigoLote;
    std::string codigoSKU;
    double cantidadPlanificada; // Cantidad en kg o unidades
    fecha fechaElaboracion;
    Designar::SLList<EventoTrazabilidad> historialEventos; // Lista simplemente enlazada

public:
    LoteProduccion();
    LoteProduccion(std::string codLote, std::string sku, double cantidad, fecha fElab);
    LoteProduccion(const LoteProduccion&) = default;
    LoteProduccion(LoteProduccion&&) = default;
    LoteProduccion& operator=(const LoteProduccion&) = default;
    LoteProduccion& operator=(LoteProduccion&&) = default;
    ~LoteProduccion();

    std::string getCodigoLote() const { return codigoLote; }
    std::string getCodigoSKU() const { return codigoSKU; }
    double getCantidadPlanificada() const { return cantidadPlanificada; }
    fecha getFechaElaboracion() const { return fechaElaboracion; }

    // Registra un evento al final de la lista cronológica (valida la fecha)
    bool registrarEvento(const std::string& etapa, const std::string& desc,
                         const std::string& resp, const fecha& f);
    bool registrarEvento(const EventoTrazabilidad& evento);

    // Muestra toda la línea de tiempo de auditoría
    void mostrarHistorialTrazabilidad() const;
    size_t getNumeroEventos() const { return historialEventos.size(); }
    const Designar::SLList<EventoTrazabilidad>& getEventos() const { return historialEventos; }
};

#endif // LOTE_PRODUCCION_HPP