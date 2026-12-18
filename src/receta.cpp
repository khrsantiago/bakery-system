#include "receta.hpp"
#include <cmath>

ElementoReceta::ElementoReceta()
    : codigoSKU(""), cantidad(0.0), unidadMedida(""), factorRendimiento(1.0),
      tipo(TipoElementoReceta::MATERIA_PRIMA) {}

TipoElementoReceta ElementoReceta::inferirTipoPorSKU(const std::string& sku)
{
    if (sku.rfind("SUB-", 0) == 0)
    {
        return TipoElementoReceta::SUB_RECETA;
    }
    if (sku.rfind("PAN-", 0) == 0)
    {
        return TipoElementoReceta::PRODUCTO_FINAL;
    }
    return TipoElementoReceta::MATERIA_PRIMA;
}

ElementoReceta::ElementoReceta(std::string cSKU, double cant, std::string uMed, double rendimiento)
    : codigoSKU(cSKU), cantidad(cant), unidadMedida(uMed), factorRendimiento(rendimiento),
      tipo(inferirTipoPorSKU(cSKU)) {}

ElementoReceta::ElementoReceta(std::string cSKU, double cant, std::string uMed, double rendimiento,
                               TipoElementoReceta tipoElemento)
    : codigoSKU(cSKU), cantidad(cant), unidadMedida(uMed), factorRendimiento(rendimiento),
      tipo(tipoElemento) {}

void ElementoReceta::escalarCantidad(double factor)
{
    cantidad *= factor;
}

double ElementoReceta::getCantidadEscalada(double factor) const
{
    return cantidad * factor;
}

bool ElementoReceta::operator==(const ElementoReceta &otro) const
{
    return codigoSKU == otro.codigoSKU;
}

void ElementoReceta::mostrarInfo() const
{
    std::cout << "SKU: " << codigoSKU 
              << " | Cantidad: " << cantidad << " " << unidadMedida;
}

Receta::Receta(const ProductoPanaderia& producto):codigoSKU(producto.getSKU()),nombre(producto.getNombre())
{
    raiz = new NodoReceta(ElementoReceta(
        producto.getSKU(), 1.0, "kg", producto.getRendimientoMasa(), TipoElementoReceta::PRODUCTO_FINAL
    ));
}

bool Receta::agregarElemento(NodoReceta* padre, const ElementoReceta& elemento)
{
    if (padre == nullptr ||
        elemento.getCodigoSKU().empty() ||
        !std::isfinite(elemento.getCantidad()) ||
        elemento.getCantidad() <= 0.0 ||
        !std::isfinite(elemento.getFactorRendimiento()) ||
        elemento.getFactorRendimiento() <= 0.0 ||
        elemento.getFactorRendimiento() > 1.0 ||
        elemento.getCodigoSKU() == codigoSKU)
    {
        return false;
    }

    // Regla jerárquica obligatoria:
    // Los hijos directos de la raíz (producto final) deben ser obligatoriamente sub-recetas.
    if (padre == raiz)
    {
        if (elemento.getTipo() != TipoElementoReceta::SUB_RECETA)
        {
            return false;
        }
    }
    else
    {
        if (padre->get_key().getTipo() != TipoElementoReceta::SUB_RECETA ||
            elemento.getTipo() == TipoElementoReceta::PRODUCTO_FINAL)
        {
            return false;
        }
    }

    NodoReceta* nuevoSubproducto = new NodoReceta(elemento);
    padre->append_child(nuevoSubproducto);
    return true;
}

namespace
{
    bool validarSubarbolReceta(const NodoReceta* nodo, bool& tieneMateriaPrima)
    {
        if (nodo == nullptr)
        {
            return false;
        }
        const ElementoReceta& elem = nodo->get_key();
        if (elem.getTipo() == TipoElementoReceta::MATERIA_PRIMA)
        {
            if (nodo->has_children())
            {
                return false;
            }
            tieneMateriaPrima = true;
            return true;
        }
        if (elem.getTipo() != TipoElementoReceta::SUB_RECETA || !nodo->has_children())
        {
            return false;
        }
        bool subTieneMP = false;
        for (NodoReceta::ChildrenIterator it(*const_cast<NodoReceta*>(nodo)); it.has_current(); it.next())
        {
            if (!validarSubarbolReceta(it.get_current(), subTieneMP))
            {
                return false;
            }
        }
        if (subTieneMP)
        {
            tieneMateriaPrima = true;
        }
        return subTieneMP;
    }
}

bool Receta::validarJerarquia() const
{
    if (raiz == nullptr ||
        raiz->get_key().getTipo() != TipoElementoReceta::PRODUCTO_FINAL ||
        !raiz->has_children())
    {
        return false;
    }

    for (NodoReceta::ChildrenIterator it(*raiz); it.has_current(); it.next())
    {
        const NodoReceta* hijo = it.get_current();
        if (hijo == nullptr || hijo->get_key().getTipo() != TipoElementoReceta::SUB_RECETA)
        {
            return false;
        }
        bool tieneMP = false;
        if (!validarSubarbolReceta(hijo, tieneMP) || !tieneMP)
        {
            return false;
        }
    }
    return true;
}

NodoReceta* Receta::buscarElemento(NodoReceta* r,std::string codigoSKU)
{
    if(r==nullptr) return nullptr;
    if(r->get_key().getCodigoSKU()==codigoSKU) return r;
    for(NodoReceta::ChildrenIterator it=NodoReceta::ChildrenIterator(*r);it.has_current();it.next())
    {
        NodoReceta* encontrado=buscarElemento(it.get_current(),codigoSKU);
        if (encontrado != nullptr)
        {
            return encontrado;
        }
    }
    return nullptr;
}

NodoReceta* Receta::buscarElemento(std::string codigoSKU)
{
    return buscarElemento(raiz,codigoSKU);
}

void Receta::desglozarReceta(NodoReceta* r, double cantidadRequerida, Designar::DynArray<ElementoReceta>& insumos)
{
    if (r == nullptr || !std::isfinite(cantidadRequerida) || cantidadRequerida <= 0.0) return;
    ElementoReceta elementoActual = r->get_key();
    // Caso base: Nodo hoja (solo materias primas elementales consumibles)
    if (r->is_leaf())
    {
        if (elementoActual.getTipo() != TipoElementoReceta::MATERIA_PRIMA)
        {
            return;
        }
        for (auto& i : insumos)
        {
            if (elementoActual.getCodigoSKU() == i.getCodigoSKU())
            {
                i.setCantidad(i.getCantidad() + cantidadRequerida);
                return;
            }
        }
        elementoActual.setCantidad(cantidadRequerida);
        insumos.append(elementoActual);
        return;
    }
    // Caso recursivo: Nodo intermedio o raíz (producto o subproducto)
    // Se ajusta la cantidad requerida según la merma (factor de rendimiento):
    // Si rendimiento es 0.90 (90%), se formula para cantidadRequerida / 0.90
    double rendimiento = elementoActual.getFactorRendimiento();
    double cantidadAjustada = cantidadRequerida;
    if (rendimiento > 0.0 && rendimiento < 1.0)
    {
        cantidadAjustada = cantidadRequerida / rendimiento;
    }
    for (NodoReceta::ChildrenIterator it = NodoReceta::ChildrenIterator(*r); it.has_current(); it.next())
    {
        ElementoReceta subelemento = it.get_current()->get_key();
        double canReqSubelemento = cantidadAjustada * subelemento.getCantidad();
        desglozarReceta(it.get_current(), canReqSubelemento, insumos);
    }
}

void Receta::calcularMateriasPrimas(double cantidadRequerida, Designar::DynArray<ElementoReceta>& insumos)
{
    desglozarReceta(raiz,cantidadRequerida,insumos);
}

Receta::~Receta()
{
    if (raiz != nullptr)
    {
        NodoReceta::destroy_tree(raiz);
        raiz = nullptr;
    }
}
Designar::DynArray<MovimientoKardex> generarMovimientosEgreso(
    const Designar::DynArray<ElementoReceta>& insumosConsolidados,
    const std::string& skuProductoFinal,
    const fecha& fechaHoy)
{
    Designar::DynArray<MovimientoKardex> listaEgresos;

    for (size_t i = 0; i < insumosConsolidados.size(); ++i) {
        ElementoReceta insumo = insumosConsolidados[i];

        MovimientoKardex egreso;
        egreso.fechaTransaccion = fechaHoy;
        egreso.codigoSKU        = insumo.getCodigoSKU();
        egreso.tipo             = TipoMovimiento::EGRESO_PRODUCCION;
        egreso.cantidad         = insumo.getCantidad();
        egreso.descripcion      = "Consumo por produccion de orden: " + skuProductoFinal;

        listaEgresos.append(egreso);
    }

    return listaEgresos;
}