#include "LoteProduccion.hpp"
#include <stdexcept>

LoteProduccion::LoteProduccion()
    : codigoLote(""), codigoSKU(""), cantidadPlanificada(0.0), fechaElaboracion{0, 0, 0} {}

LoteProduccion::LoteProduccion(std::string codLote, std::string sku, double cantidad, fecha fElab)
    : codigoLote(codLote), codigoSKU(sku), cantidadPlanificada(cantidad), fechaElaboracion(fElab)
{
    if (!fElab.esValida() && !(fElab == fecha{0, 0, 0}))
    {
        throw std::invalid_argument("Fecha de elaboracion invalida en LoteProduccion");
    }
}

LoteProduccion::~LoteProduccion()
{
    historialEventos.clear();
}

bool LoteProduccion::registrarEvento(const std::string& etapa, const std::string& desc,
                                     const std::string& resp, const fecha& f)
{
    if (!f.esValida())
    {
        return false;
    }
    EventoTrazabilidad nuevoEvento{etapa, desc, resp, f};
    historialEventos.append(nuevoEvento);
    return true;
}

bool LoteProduccion::registrarEvento(const EventoTrazabilidad& evento)
{
    if (!evento.fechaEvento.esValida())
    {
        return false;
    }
    historialEventos.append(evento);
    return true;
}

void LoteProduccion::mostrarHistorialTrazabilidad() const
{
    std::cout << "==================================================\n";
    std::cout << " HISTORIAL DE TRAZABILIDAD DEL LOTE: " << codigoLote << "\n";
    std::cout << " Producto (SKU): " << codigoSKU 
              << " | Cantidad: " << cantidadPlanificada << " kg\n";
    std::cout << "==================================================\n";

    if (historialEventos.is_empty())
    {
        std::cout << "  (No se han registrado eventos para este lote)\n";
    }
    else
    {
        for (const auto& evento : historialEventos)
        {
            evento.mostrarInfo();
        }
    }
    std::cout << "==================================================\n\n";
}