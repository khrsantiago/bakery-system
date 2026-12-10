#ifndef RECETA_HPP
#define RECETA_HPP
#include <mtreenode.hpp>
#include "ProductoPanaderia.hpp"
#include "MovimientoKardex.hpp" 
enum class TipoElementoReceta
{
    PRODUCTO_FINAL = 0,
    SUB_RECETA     = 1,
    MATERIA_PRIMA  = 2
};

class ElementoReceta
{
private:
    std::string codigoSKU;
    double cantidad;
    std::string unidadMedida;
    double factorRendimiento;
    TipoElementoReceta tipo;
public:
    ElementoReceta();
    ElementoReceta(std::string cSKU, double cantidad, std::string uMedida, double rendimiento = 1.0);
    ElementoReceta(std::string cSKU, double cantidad, std::string uMedida, double rendimiento, TipoElementoReceta tipoElemento);

    static TipoElementoReceta inferirTipoPorSKU(const std::string& sku);

    std::string getCodigoSKU() const { return codigoSKU; }
    double getCantidad() const { return cantidad; }
    std::string getUnidadMedida() const { return unidadMedida; }
    double getFactorRendimiento() const { return factorRendimiento; }
    TipoElementoReceta getTipo() const { return tipo; }
    bool esSubReceta() const { return tipo == TipoElementoReceta::SUB_RECETA; }
    bool esMateriaPrima() const { return tipo == TipoElementoReceta::MATERIA_PRIMA; }
    bool esProductoFinal() const { return tipo == TipoElementoReceta::PRODUCTO_FINAL; }

    void setCodigoSKU(const std::string &sku) { codigoSKU = sku; }
    void setCantidad(double c) { cantidad = c; }
    void setUnidadMedida(const std::string &um) { unidadMedida = um; }
    void setFactorRendimiento(double r) { factorRendimiento = r; }
    void setTipo(TipoElementoReceta t) { tipo = t; }

    void escalarCantidad(double factor);
    double getCantidadEscalada(double factor) const;
    bool operator==(const ElementoReceta &otro) const;
    void mostrarInfo() const;
};

using NodoReceta = Designar::MTreeNode<ElementoReceta>;

class Receta
{
private:
    NodoReceta* raiz;
    std::string codigoSKU;
    std::string nombre;
    NodoReceta* buscarElemento(NodoReceta* r,std::string codigoSKU);
    void desglozarReceta(NodoReceta* r,double cantidadRequerida, Designar::DynArray<ElementoReceta>& insumos);
public:
    Receta(const ProductoPanaderia& producto);
    Receta(const Receta&) = delete;
    Receta& operator=(const Receta&) = delete;

    std::string getSKU() const { return codigoSKU; }
    std::string getNombre() const { return nombre; }
    NodoReceta* getRaiz() const { return raiz; }
    
    bool agregarElemento(NodoReceta* padre, const ElementoReceta& elemento);
    bool validarJerarquia() const;
    NodoReceta* buscarElemento(std::string codigoSKU);
    void calcularMateriasPrimas(double cantidadRequerida, Designar::DynArray<ElementoReceta>& insumos);
    ~Receta();
};
Designar::DynArray<MovimientoKardex> generarMovimientosEgreso(
    const Designar::DynArray<ElementoReceta>& insumosConsolidados,
    const std::string& skuProductoFinal,
    const fecha& fechaHoy
);
#endif