#include "ProductoPanaderia.hpp"
#include <cmath>
#include <iomanip>
#include <limits>

ProductoPanaderia::ProductoPanaderia(): tipoMasaBase(TipoMasaBase::BLANDA_ENRIQUECIDA), porcentajeHidratacion(0.0), tiempoFermentacion(0), temperaturaFermentacion(0.0),
      tiempoHorneado(0), temperaturaHorneado(0), rendimientoMasa(1.0),
      stockActual(0), stockMinimo(0), fechaVencimiento{0, 0, 0}, costoUnitario(0.0), precioVenta(0.0), esPerecedero(false) {}

ProductoPanaderia::ProductoPanaderia(std::string sku, std::string nom, TipoMasaBase masa,
                                     double hidratacion, int tFerm, double tempFerm,
                                     int tHorn, int tempHorn, double rendimiento,
                                     int stockAct, int stockMin, fecha fVenc,
                                     double precio, double costoProd)
    : codigoSKU(sku), nombre(nom), tipoMasaBase(masa),
      porcentajeHidratacion((std::isfinite(hidratacion) && hidratacion >= 0.0) ? hidratacion : 0.0),
      tiempoFermentacion((tFerm < 0) ? 0 : tFerm),
      temperaturaFermentacion(std::isfinite(tempFerm) ? tempFerm : 0.0),
      tiempoHorneado((tHorn < 0) ? 0 : tHorn),
      temperaturaHorneado(tempHorn),
      rendimientoMasa((!std::isfinite(rendimiento) || rendimiento <= 0.0) ? 1.0 : (rendimiento > 1.0 ? 1.0 : rendimiento)),
      stockActual((stockAct < 0) ? 0 : stockAct),
      stockMinimo((stockMin < 0) ? 0 : stockMin),
      fechaVencimiento(fVenc),
      costoUnitario((!std::isfinite(costoProd) || costoProd < 0.0)
                        ? ((std::isfinite(precio) && precio >= 0.0) ? precio : 0.0)
                        : costoProd),
      precioVenta((std::isfinite(precio) && precio >= 0.0) ? precio : 0.0),
      esPerecedero(false)
{
    if (!fVenc.esValida() && !(fVenc == fecha{0, 0, 0}))
    {
        throw std::invalid_argument("Fecha de vencimiento invalida en ProductoPanaderia");
    }
}

void ProductoPanaderia::reducirStock(int cantidad)
{
    if (cantidad <= 0)
        return;

    if (cantidad <= stockActual)
        stockActual -= cantidad;
    else
        stockActual = 0;
}

void ProductoPanaderia::aumentarStock(int cantidad)
{
    if (cantidad > 0)
    {
        const int maxInt = std::numeric_limits<int>::max();
        if (stockActual > maxInt - cantidad)
        {
            stockActual = maxInt;
        }
        else
        {
            stockActual += cantidad;
        }
    }
}

void ProductoPanaderia::agregarAlergeno(const std::string &alergeno)
{
    if (!alergeno.empty())
    {
        alergenos.append(alergeno);
    }
}

bool ProductoPanaderia::requiereReabastecimiento() const
{
    return stockActual <= stockMinimo;
}

bool ProductoPanaderia::estaVencido(const fecha &fechaHoy) const
{
    return fechaVencimiento < fechaHoy;
}

bool ProductoPanaderia::operator==(const ProductoPanaderia &otro) const
{
    return codigoSKU == otro.codigoSKU;
}

void ProductoPanaderia::mostrarInfo() const
{
    std::cout << "========================================\n"
              << "SKU: " << codigoSKU << " | Nombre: " << nombre << "\n"
              << "Tipo Masa: " << getTipoMasaNombre() << " | Hidratacion: " << porcentajeHidratacion << "%\n"
              << "Fermentacion: " << tiempoFermentacion << " min a " << temperaturaFermentacion << "C\n"
              << "Horneado: " << tiempoHorneado << " min a " << temperaturaHorneado << "C\n"
              << "Rendimiento Masa: " << rendimientoMasa << "\n";
    std::ios_base::fmtflags oldFlags = std::cout.flags();
    std::streamsize oldPrec = std::cout.precision();
    std::cout << std::fixed << std::setprecision(2)
              << "Costo Prod.: $" << costoUnitario
              << " | Precio Venta: $" << precioVenta << "\n";
    std::cout.flags(oldFlags);
    std::cout.precision(oldPrec);
    std::cout << "Stock: " << stockActual << " (Min: " << stockMinimo << ")\n"
              << "Vencimiento: " << fechaVencimiento.dia << "/"
              << fechaVencimiento.mes << "/" << fechaVencimiento.anio << "\n"
              << "Alergenos: ";

    if (alergenos.is_empty())
    {
        std::cout << "Ninguno";
    }
    else
    {
        for (size_t i = 0; i < alergenos.size(); ++i)
        {
            std::cout << alergenos[i] << (i + 1 < alergenos.size() ? ", " : "");
        }
    }
    std::cout << "\n========================================\n";
}