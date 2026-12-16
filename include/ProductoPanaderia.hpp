#ifndef PRODUCTO_PANADERIA_HPP
#define PRODUCTO_PANADERIA_HPP

#include <string>
#include <iostream>
#include <stdexcept>
#include <array.hpp>
struct fecha
{
    int dia = 0;
    int mes = 0;
    int anio = 0;
    int hora = 0;
    int minuto = 0;
    int segundo = 0;

    static bool esBisiesto(int a)
    {
        return (a % 4 == 0 && a % 100 != 0) || (a % 400 == 0);
    }
    static int diasEnMes(int m, int a)
    {
        static const int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (m < 1 || m > 12) return 0;
        if (m == 2 && esBisiesto(a)) return 29;
        return dias[m - 1];
    }
    static bool esHoraValida(int h, int min, int seg)
    {
        return h >= 0 && h <= 23 && min >= 0 && min <= 59 && seg >= 0 && seg <= 59;
    }
    static bool esValida(int d, int m, int a)
    {
        if (a < 1900 || a > 2200 || m < 1 || m > 12 || d < 1)
        {
            return false;
        }
        return d <= diasEnMes(m, a);
    }
    static bool esValida(int d, int m, int a, int h, int min, int seg)
    {
        return esValida(d, m, a) && esHoraValida(h, min, seg);
    }
    bool esValida() const
    {
        return esValida(dia, mes, anio, hora, minuto, segundo);
    }
    static fecha crear(int d, int m, int a, int h = 0, int min = 0, int seg = 0)
    {
        if (!esValida(d, m, a, h, min, seg))
        {
            throw std::invalid_argument("Fecha u hora invalida en el dominio");
        }
        return {d, m, a, h, min, seg};
    }
    bool operator<(const fecha &f) const
    {
        if (anio != f.anio)       return anio < f.anio;
        if (mes != f.mes)         return mes < f.mes;
        if (dia != f.dia)         return dia < f.dia;
        if (hora != f.hora)       return hora < f.hora;
        if (minuto != f.minuto)   return minuto < f.minuto;
        return segundo < f.segundo;
    }
    bool operator==(const fecha &f) const
    {
        return dia == f.dia && mes == f.mes && anio == f.anio &&
               hora == f.hora && minuto == f.minuto && segundo == f.segundo;
    }
};

// Enum requerido para clasificar los tipos de masa panadera
enum class TipoMasaBase
{
    DULCE_SOBADA,       // Pan de jamón, piñitas, acemas
    HOJALDRADA,         // Croissants, cachitos hojaldrados
    MADRE_ACIDA,        // Pan rústico, sourdough / masa madre
    BLANDA_ENRIQUECIDA, // Pan de molde, brioche, hamburguesa
    CRUJIENTE_RUSTICA,  // Canilla venezolana, baguette, pan campesino
    INTEGRAL            // Panes con salvado o centeno
};

// Función auxiliar para convertir el enum a texto legible
inline std::string tipoMasaToString(TipoMasaBase tipo)
{
    switch (tipo)
    {
        case TipoMasaBase::DULCE_SOBADA:       return "Masa Dulce Sobada";
        case TipoMasaBase::HOJALDRADA:         return "Masa Hojaldrada";
        case TipoMasaBase::MADRE_ACIDA:        return "Masa Madre Acida";
        case TipoMasaBase::BLANDA_ENRIQUECIDA: return "Masa Blanda Enriquecida";
        case TipoMasaBase::CRUJIENTE_RUSTICA:  return "Masa Crujiente Rustica";
        case TipoMasaBase::INTEGRAL:           return "Masa Integral";
        default:                               return "Desconocida";
    }
}

class ProductoPanaderia
{
private:
    std::string codigoSKU;
    std::string nombre;
    TipoMasaBase tipoMasaBase;
    double porcentajeHidratacion;
    int tiempoFermentacion;
    double temperaturaFermentacion;
    int tiempoHorneado;
    int temperaturaHorneado;
    double rendimientoMasa;
    Designar::DynArray<std::string> alergenos;
    int stockActual;
    int stockMinimo;
    fecha fechaVencimiento;
    double costoUnitario;
    double precioVenta;
    bool esPerecedero = false;
public:
    ProductoPanaderia();
    ProductoPanaderia(std::string sku, std::string nom, TipoMasaBase masa, double hidratacion, int tFerm, double tempFerm, int tHorn, int tempHorn, double rendimiento, int stockAct, int stockMin, fecha fVenc, double precio = 0.0, double costoProd = -1.0);
    
    std::string getSKU() const { return codigoSKU; }
    std::string getNombre() const { return nombre; }
    TipoMasaBase getTipoMasa() const { return tipoMasaBase; }
    std::string getTipoMasaNombre() const { return tipoMasaToString(tipoMasaBase); }
    double getPorcentajeHidratacion() const { return porcentajeHidratacion; }
    int getTiempoFermentacion() const { return tiempoFermentacion; }
    double getTemperaturaFermentacion() const { return temperaturaFermentacion; }
    int getTiempoHorneado() const { return tiempoHorneado; }
    int getTemperaturaHorneado() const { return temperaturaHorneado; }
    double getRendimientoMasa() const { return rendimientoMasa; }
    int getStockActual() const { return stockActual; }
    int getStockMinimo() const { return stockMinimo; }
    fecha getFechaVencimiento() const { return fechaVencimiento; }
    double getCostoUnitario() const { return costoUnitario; }
    double getPrecioVenta() const { return precioVenta; }
    double getMargenUnitario() const { return precioVenta - costoUnitario; }
    const Designar::DynArray<std::string>& getAlergenos() const { return alergenos; }
    bool getEsPerecedero() const { return esPerecedero; }

    void setStockActual(int nuevoStock) { stockActual = (nuevoStock < 0) ? 0 : nuevoStock; }
    void setCostoUnitario(double nuevoCosto) { costoUnitario = (nuevoCosto < 0.0) ? 0.0 : nuevoCosto; }
    void setPrecioVenta(double nuevoPrecio) { precioVenta = (nuevoPrecio < 0.0) ? 0.0 : nuevoPrecio; }
    void setEsPerecedero(bool valor) { esPerecedero = valor; }
    
    void reducirStock(int cantidad);
    void aumentarStock(int cantidad);
    void agregarAlergeno(const std::string &alergeno);
    bool requiereReabastecimiento() const;
    bool estaVencido(const fecha &fechaHoy) const;
    bool operator==(const ProductoPanaderia &otro) const;
    void mostrarInfo() const;
};

#endif