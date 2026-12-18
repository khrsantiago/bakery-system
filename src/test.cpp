#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "BenchmarkOrdenamiento.hpp"
#include "KardexInventario.hpp"
#include "OrdenamientoProduccion.hpp"
#include "SistemaPanaderia.hpp"

namespace
{
    bool casiIgual(double a, double b, double eps = 1e-6)
    {
        return std::fabs(a - b) < eps;
    }

    bool estaOrdenadoSegunCriterio(const Designar::DynArray<Bakery::TareaProduccion>& tareas,
                                   Bakery::CriterioOrdenamiento criterio)
    {
        for (Designar::nat_t i = 1; i < tareas.size(); ++i)
        {
            switch (criterio)
            {
                case Bakery::CriterioOrdenamiento::HORA_ENTREGA:
                    if (Bakery::CompararPorHoraEntrega()(tareas[i], tareas[i - 1]))
                    {
                        return false;
                    }
                    break;
                case Bakery::CriterioOrdenamiento::TIEMPO_PROCESO:
                    if (Bakery::CompararPorTiempoProceso()(tareas[i], tareas[i - 1]))
                    {
                        return false;
                    }
                    break;
                case Bakery::CriterioOrdenamiento::PRIORIDAD:
                    if (Bakery::CompararPorPrioridad()(tareas[i], tareas[i - 1]))
                    {
                        return false;
                    }
                    break;
            }
        }
        return true;
    }
} // namespace

// ============================================================================
// 1. ÓRDENES DE PRODUCCIÓN: TareaProduccion bajo los 3 criterios de negocio
// ============================================================================
void probarOrdenesProduccion()
{
    using namespace Bakery;

    // Casos borde: listas de tamaño 0 y 1
    Designar::DynArray<TareaProduccion> vacia;
    ordenarPlanificacion(vacia, AlgoritmoOrdenamiento::INSERTION_SORT, CriterioOrdenamiento::HORA_ENTREGA);
    ordenarPlanificacion(vacia, AlgoritmoOrdenamiento::MERGE_SORT, CriterioOrdenamiento::TIEMPO_PROCESO);
    ordenarPlanificacion(vacia, AlgoritmoOrdenamiento::QUICK_SORT, CriterioOrdenamiento::PRIORIDAD);
    assert(vacia.is_empty());

    Designar::DynArray<TareaProduccion> unitaria;
    unitaria.append(TareaProduccion("ORD-U", "PAN-CAN-001", 480, 90, "Solera", 2));
    assert(unitaria[0].getHoraEntregaFormateada() == "08:00");
    ordenarPlanificacion(unitaria, AlgoritmoOrdenamiento::QUICK_SORT, CriterioOrdenamiento::HORA_ENTREGA);
    assert(unitaria.size() == static_cast<Designar::nat_t>(1));
    assert(unitaria[0].getIdOrden() == "ORD-U");

    // Conjunto con empates para validar criterios primarios y desempates
    Designar::DynArray<TareaProduccion> base;
    base.append(TareaProduccion("ORD-001", "PAN-JAM-001", 600, 180, "Rotativo", 2)); // 10:00, 180m, Prio 2
    base.append(TareaProduccion("ORD-002", "PAN-CAN-001", 480,  90, "Solera",   3)); // 08:00,  90m, Prio 3
    base.append(TareaProduccion("ORD-003", "PAN-CAM-001", 480, 240, "Solera",   1)); // 08:00, 240m, Prio 1
    base.append(TareaProduccion("ORD-004", "CRO-MAN-001", 540, 240, "Rotativo", 1)); // 09:00, 240m, Prio 1

    const AlgoritmoOrdenamiento algoritmos[] = {
        AlgoritmoOrdenamiento::INSERTION_SORT,
        AlgoritmoOrdenamiento::MERGE_SORT,
        AlgoritmoOrdenamiento::QUICK_SORT
    };

    for (AlgoritmoOrdenamiento algo : algoritmos)
    {
        // Criterio 1: Hora de Entrega (ascendente, desempate por prioridad)
        Designar::DynArray<TareaProduccion> porHora = base;
        ordenarPlanificacion(porHora, algo, CriterioOrdenamiento::HORA_ENTREGA);
        assert(porHora.size() == static_cast<Designar::nat_t>(4));
        assert(estaOrdenadoSegunCriterio(porHora, CriterioOrdenamiento::HORA_ENTREGA));
        assert(porHora[0].getIdOrden() == "ORD-003");
        assert(porHora[1].getIdOrden() == "ORD-002");
        assert(porHora[2].getIdOrden() == "ORD-004");
        assert(porHora[3].getIdOrden() == "ORD-001");

        // Criterio 2: Tiempo de Proceso (descendente, desempate por hora de entrega)
        Designar::DynArray<TareaProduccion> porTiempo = base;
        ordenarPlanificacion(porTiempo, algo, CriterioOrdenamiento::TIEMPO_PROCESO);
        assert(porTiempo.size() == static_cast<Designar::nat_t>(4));
        assert(estaOrdenadoSegunCriterio(porTiempo, CriterioOrdenamiento::TIEMPO_PROCESO));
        assert(porTiempo[0].getIdOrden() == "ORD-003");
        assert(porTiempo[1].getIdOrden() == "ORD-004");
        assert(porTiempo[2].getIdOrden() == "ORD-001");
        assert(porTiempo[3].getIdOrden() == "ORD-002");

        // Criterio 3: Prioridad (ascendente 1 -> 3, desempate por hora de entrega)
        Designar::DynArray<TareaProduccion> porPrio = base;
        ordenarPlanificacion(porPrio, algo, CriterioOrdenamiento::PRIORIDAD);
        assert(porPrio.size() == static_cast<Designar::nat_t>(4));
        assert(estaOrdenadoSegunCriterio(porPrio, CriterioOrdenamiento::PRIORIDAD));
        assert(porPrio[0].getIdOrden() == "ORD-003");
        assert(porPrio[1].getIdOrden() == "ORD-004");
        assert(porPrio[2].getIdOrden() == "ORD-001");
        assert(porPrio[3].getIdOrden() == "ORD-002");
    }

    // Sobrecarga de 2 argumentos (ALGORITMO_PLANIFICACION_DEFECTO)
    {
        Designar::DynArray<TareaProduccion> vaciaDef;
        ordenarPlanificacion(vaciaDef, CriterioOrdenamiento::HORA_ENTREGA);
        assert(vaciaDef.is_empty());

        Designar::DynArray<TareaProduccion> unitDef;
        unitDef.append(TareaProduccion("ORD-DEF", "PAN-CAN-001", 450, 60, "Solera", 1));
        ordenarPlanificacion(unitDef, CriterioOrdenamiento::PRIORIDAD);
        assert(unitDef.size() == static_cast<Designar::nat_t>(1));
        assert(unitDef[0].getIdOrden() == "ORD-DEF");

        Designar::DynArray<TareaProduccion> defHora = base;
        ordenarPlanificacion(defHora, CriterioOrdenamiento::HORA_ENTREGA);
        assert(estaOrdenadoSegunCriterio(defHora, CriterioOrdenamiento::HORA_ENTREGA));
        assert(defHora[0].getIdOrden() == "ORD-003");
        assert(defHora[1].getIdOrden() == "ORD-002");
        assert(defHora[2].getIdOrden() == "ORD-004");
        assert(defHora[3].getIdOrden() == "ORD-001");

        Designar::DynArray<TareaProduccion> defTiempo = base;
        ordenarPlanificacion(defTiempo, CriterioOrdenamiento::TIEMPO_PROCESO);
        assert(estaOrdenadoSegunCriterio(defTiempo, CriterioOrdenamiento::TIEMPO_PROCESO));
        assert(defTiempo[0].getIdOrden() == "ORD-003");
        assert(defTiempo[1].getIdOrden() == "ORD-004");
        assert(defTiempo[2].getIdOrden() == "ORD-001");
        assert(defTiempo[3].getIdOrden() == "ORD-002");

        Designar::DynArray<TareaProduccion> defPrio = base;
        ordenarPlanificacion(defPrio, CriterioOrdenamiento::PRIORIDAD);
        assert(estaOrdenadoSegunCriterio(defPrio, CriterioOrdenamiento::PRIORIDAD));
        assert(defPrio[0].getIdOrden() == "ORD-003");
        assert(defPrio[1].getIdOrden() == "ORD-004");
        assert(defPrio[2].getIdOrden() == "ORD-001");
        assert(defPrio[3].getIdOrden() == "ORD-002");
    }

    // Validación en escenarios completos (ALEATORIO, CASI_ORDENADO, ORDENADO, INVERSO)
    const CriterioOrdenamiento criterios[] = {
        CriterioOrdenamiento::HORA_ENTREGA,
        CriterioOrdenamiento::TIEMPO_PROCESO,
        CriterioOrdenamiento::PRIORIDAD
    };
    const EstadoLista estados[] = {
        EstadoLista::ALEATORIO,
        EstadoLista::CASI_ORDENADO,
        EstadoLista::ORDENADO,
        EstadoLista::INVERSO
    };

    for (CriterioOrdenamiento crit : criterios)
    {
        for (EstadoLista est : estados)
        {
            Designar::DynArray<TareaProduccion> lote = generarListaPrueba(100, est, crit);
            assert(lote.size() == static_cast<Designar::nat_t>(100));

            for (AlgoritmoOrdenamiento algo : algoritmos)
            {
                Designar::DynArray<TareaProduccion> copia = lote;
                ordenarPlanificacion(copia, algo, crit);
                assert(copia.size() == static_cast<Designar::nat_t>(100));
                assert(estaOrdenadoSegunCriterio(copia, crit));
            }

            if (est == EstadoLista::ALEATORIO || est == EstadoLista::INVERSO)
            {
                Designar::DynArray<TareaProduccion> copiaDef = lote;
                ordenarPlanificacion(copiaDef, crit);
                assert(copiaDef.size() == static_cast<Designar::nat_t>(100));
                assert(estaOrdenadoSegunCriterio(copiaDef, crit));
            }
        }
    }

    std::cout << "[OK] Ordenes de Produccion (3 criterios x 3 algoritmos + defecto x 4 escenarios)\n";
}

// ============================================================================
// 2. PUNTO DE VENTA (POS): Inserción y búsqueda O(1) en HashMap
// ============================================================================
void probarPuntoDeVentaHashMap()
{
    // A. Prueba directa sobre Designar::HashMap con hashSKU (FNV-1a 64-bit)
    Designar::HashMap<std::string, int> tablaHash(std::equal_to<std::string>(), &hashSKU);
    assert(tablaHash.is_empty());

    for (int i = 0; i < 100; ++i)
    {
        std::string clave = "SKU-" + std::to_string(i);
        assert(tablaHash.insert(clave, i * 10) != nullptr);
    }
    assert(tablaHash.size() == static_cast<Designar::nat_t>(100));
    assert(tablaHash.insert("SKU-42", 999) == nullptr); // Rechaza clave duplicada

    assert(tablaHash.has("SKU-0"));
    assert(tablaHash.has("SKU-99"));
    assert(!tablaHash.has("SKU-INEXISTENTE"));

    int* valor42 = tablaHash.search("SKU-42");
    assert(valor42 != nullptr && *valor42 == 420);
    assert(tablaHash.search("SKU-NO-EXISTE") == nullptr);

    assert(tablaHash.remove("SKU-42"));
    assert(!tablaHash.has("SKU-42"));
    assert(tablaHash.size() == static_cast<Designar::nat_t>(99));

    // B. Prueba integrada de catálogo y ventas POS en SistemaPanaderia
    SistemaPanaderia sistema;

    ProductoPanaderia panJamon(
        "PAN-JAM-001", "Pan de Jamon Tradicional", TipoMasaBase::DULCE_SOBADA,
        55.0, 180, 30.0, 35, 180, 0.90, 50, 10, {15, 11, 2026}, 12.50
    );
    ProductoPanaderia panCanilla(
        "PAN-CAN-001", "Pan Canilla Venezolano", TipoMasaBase::CRUJIENTE_RUSTICA,
        62.0, 90, 28.0, 22, 210, 0.88, 30, 5, {14, 11, 2026}, 1.50
    );

    assert(sistema.registrarProducto(&panJamon));
    assert(sistema.registrarProducto(&panCanilla));
    assert(!sistema.registrarProducto(&panJamon)); // Rechaza SKU duplicado
    assert(!sistema.registrarProducto(nullptr));   // Rechaza puntero nulo

    assert(sistema.existeProducto("PAN-JAM-001"));
    assert(!sistema.existeProducto("SKU-FANTASMA"));

    ProductoPanaderia* buscado = sistema.buscarProducto("PAN-JAM-001");
    assert(buscado != nullptr);
    assert(buscado->getNombre() == "Pan de Jamon Tradicional");
    assert(sistema.buscarProducto("SKU-FANTASMA") == nullptr);

    // Ventas POS vinculadas a stock y Kardex AVL
    assert(sistema.registrarVentaPOS("PAN-JAM-001", 5, {19, 11, 2026}));
    assert(buscado->getStockActual() == 45);
    assert(sistema.getKardex().totalMovimientos() == static_cast<size_t>(1));

    // Rechazo de ventas inválidas sin alterar stock
    assert(!sistema.registrarVentaPOS("PAN-JAM-001", 0, {19, 11, 2026}));
    assert(!sistema.registrarVentaPOS("PAN-JAM-001", 999, {19, 11, 2026}));
    assert(!sistema.registrarVentaPOS("SKU-FANTASMA", 1, {19, 11, 2026}));
    assert(buscado->getStockActual() == 45);

    // Eliminación O(1)
    assert(sistema.eliminarProducto("PAN-CAN-001"));
    assert(sistema.buscarProducto("PAN-CAN-001") == nullptr);
    assert(!sistema.eliminarProducto("PAN-CAN-001"));

    std::cout << "[OK] Punto de Venta POS y HashMap O(1)\n";
}

// ============================================================================
// 3. EXPLOSIÓN DE RECETAS: DFS en MTreeNode con mermas y escalado
// ============================================================================
void probarExplosionRecetasDFS()
{
    // Producto con rendimiento del 80% (0.80 -> 20% de merma)
    ProductoPanaderia producto(
        "PROD-TEST-001", "Pan Artesanal de Prueba", TipoMasaBase::CRUJIENTE_RUSTICA,
        65.0, 120, 28.0, 30, 200, 0.80, 10, 2, {20, 11, 2026}, 5.00
    );

    Receta receta(producto);
    NodoReceta* raiz = receta.buscarElemento("PROD-TEST-001");
    assert(raiz != nullptr);
    assert(!raiz->has_parent());
    assert(receta.buscarElemento("SKU-INEXISTENTE") == nullptr);

    // Regla jerárquica obligatoria: no se permiten materias primas directas bajo la raíz
    assert(!receta.agregarElemento(raiz, ElementoReceta("MP-HAR-001", 0.50, "kg")));
    assert(!receta.validarJerarquia());

    // Subproducto intermedio 1: 0.50 kg por kg de masa ajustada, con rendimiento propio del 50% (0.50)
    assert(receta.agregarElemento(raiz, ElementoReceta("SUB-PRE-001", 0.50, "kg", 0.50)));
    NodoReceta* nodoSub = receta.buscarElemento("SUB-PRE-001");
    assert(nodoSub != nullptr);
    assert(nodoSub->has_parent());
    assert(raiz->has_children());
    assert(!receta.validarJerarquia()); // Sub-receta vacía aún no es válida

    // Hojas del subproducto 1
    assert(receta.agregarElemento(nodoSub, ElementoReceta("MP-HAR-001", 0.60, "kg")));
    assert(receta.agregarElemento(nodoSub, ElementoReceta("MP-AGU-001", 0.40, "kg")));

    // Subproducto intermedio 2 que comparte SKU "MP-HAR-001" para probar consolidación
    assert(receta.agregarElemento(raiz, ElementoReceta("SUB-MAS-001", 0.50, "kg", 1.00)));
    NodoReceta* nodoSubMasa = receta.buscarElemento("SUB-MAS-001");
    assert(nodoSubMasa != nullptr);
    assert(receta.agregarElemento(nodoSubMasa, ElementoReceta("MP-HAR-001", 1.00, "kg")));
    assert(receta.validarJerarquia());

    // Prueba de escalado unitario en ElementoReceta
    ElementoReceta elemEscala("MP-TEST", 2.0, "kg");
    assert(casiIgual(elemEscala.getCantidadEscalada(3.5), 7.0));
    elemEscala.escalarCantidad(1.5);
    assert(casiIgual(elemEscala.getCantidad(), 3.0));

    // Explosión DFS para 8.0 kg finales:
    // - Raíz (rend. 0.80): 8.0 / 0.80 = 10.0 kg requeridos
    // - SUB-PRE-001 (0.50 * 10.0 = 5.0 kg; rend. 0.50 -> 5.0 / 0.50 = 10.0 kg):
    //     * MP-HAR-001 = 10.0 * 0.60 = 6.0 kg
    //     * MP-AGU-001 = 10.0 * 0.40 = 4.0 kg
    // - SUB-MAS-001 (0.50 * 10.0 = 5.0 kg; rend. 1.00):
    //     * MP-HAR-001 = 5.0 * 1.00 = 5.0 kg
    // - Total consolidado: MP-HAR-001 = 11.0 kg, MP-AGU-001 = 4.0 kg
    Designar::DynArray<ElementoReceta> insumos;
    receta.calcularMateriasPrimas(8.0, insumos);

    assert(insumos.size() == static_cast<Designar::nat_t>(2));

    double totalHarina = 0.0;
    double totalAgua = 0.0;
    for (Designar::nat_t i = 0; i < insumos.size(); ++i)
    {
        if (insumos[i].getCodigoSKU() == "MP-HAR-001")
        {
            totalHarina = insumos[i].getCantidad();
        }
        else if (insumos[i].getCodigoSKU() == "MP-AGU-001")
        {
            totalAgua = insumos[i].getCantidad();
        }
    }

    assert(casiIgual(totalHarina, 11.0));
    assert(casiIgual(totalAgua, 4.0));

    std::cout << "[OK] Explosion de Recetas DFS en MTreeNode (mermas y escalado)\n";
}

// ============================================================================
// 4. TRAZABILIDAD: Inserción y recorrido cronológico en SLList
// ============================================================================
void probarTrazabilidadSLList()
{
    // A. Prueba directa de operaciones en Designar::SLList
    Designar::SLList<int> lista;
    assert(lista.is_empty());
    assert(lista.size() == static_cast<Designar::nat_t>(0));

    lista.append(10);
    lista.append(20);
    lista.append(30);
    lista.insert(5);

    assert(!lista.is_empty());
    assert(lista.size() == static_cast<Designar::nat_t>(4));
    assert(lista.get_first() == 5);
    assert(lista.get_last() == 30);

    const int esperados[] = {5, 10, 20, 30};
    int idx = 0;
    for (int valor : lista)
    {
        assert(valor == esperados[idx++]);
    }
    assert(idx == 4);

    // B. Prueba de trazabilidad cronológica en LoteProduccion
    LoteProduccion lote("LOT-20261106-001", "PAN-JAM-001", 10.0, {6, 11, 2026});
    assert(lote.getNumeroEventos() == static_cast<size_t>(0));

    lote.registrarEvento("Pesaje", "Pesaje de harina e insumos", "Juan Rincon", {6, 11, 2026});
    lote.registrarEvento("Amasado", "Amasado de 12 min", "Juan Rincon", {6, 11, 2026});
    lote.registrarEvento("Fermentacion", "Camara a 30C por 180 min", "Luis Acevedo", {7, 11, 2026});
    lote.registrarEvento("Horneado", "Horno a 180C por 35 min", "Khristopher Santiago", {7, 11, 2026});

    assert(lote.getNumeroEventos() == static_cast<size_t>(4));

    const std::string etapasEsperadas[] = {"Pesaje", "Amasado", "Fermentacion", "Horneado"};
    const Designar::SLList<EventoTrazabilidad>& eventos = lote.getEventos();
    assert(eventos.get_first().etapa == "Pesaje");
    assert(eventos.get_last().etapa == "Horneado");

    size_t pos = 0;
    fecha fechaAnterior{0, 0, 0};
    for (const EventoTrazabilidad& ev : eventos)
    {
        assert(ev.etapa == etapasEsperadas[pos]);
        assert(!(ev.fechaEvento < fechaAnterior));
        fechaAnterior = ev.fechaEvento;
        ++pos;
    }
    assert(pos == static_cast<size_t>(4));

    std::cout << "[OK] Trazabilidad cronologica en SLList\n";
}

// ============================================================================
// 5. CONTROL DE VENCIMIENTOS (FEFO): Extracción del mínimo en DynHeap
// ============================================================================
void probarControlVencimientosFEFO()
{
    // A. Prueba directa sobre Designar::DynHeap (Min-Heap)
    Designar::DynHeap<int> minHeap;
    assert(minHeap.is_empty());

    minHeap.insert(40);
    minHeap.insert(10);
    minHeap.insert(30);
    minHeap.insert(5);
    minHeap.insert(20);

    assert(minHeap.size() == static_cast<Designar::nat_t>(5));
    assert(minHeap.top() == 5);

    const int ordenMin[] = {5, 10, 20, 30, 40};
    for (int esperado : ordenMin)
    {
        assert(minHeap.get() == esperado);
    }
    assert(minHeap.is_empty());

    // B. Prueba de política FEFO en GestionPerecederos
    GestionPerecederos almacen;
    assert(!almacen.tienePerecederos());
    assert(almacen.totalPerecederos() == static_cast<size_t>(0));

    ProductoPanaderia levadura("MP-LEV-001", "Levadura Fresca", TipoMasaBase::BLANDA_ENRIQUECIDA,
                               0, 0, 0, 0, 0, 1.0, 20, 5, {12, 11, 2026}, 1.20);
    ProductoPanaderia jamon("MP-JAM-001", "Jamon Ahumado", TipoMasaBase::BLANDA_ENRIQUECIDA,
                            0, 0, 0, 0, 0, 1.0, 50, 10, {20, 11, 2026}, 8.50);
    ProductoPanaderia leche("MP-LEC-001", "Leche Completa", TipoMasaBase::BLANDA_ENRIQUECIDA,
                            0, 0, 0, 0, 0, 1.0, 30, 5, {8, 11, 2026}, 1.80);
    ProductoPanaderia margarina("MP-MAR-001", "Margarina con Sal", TipoMasaBase::BLANDA_ENRIQUECIDA,
                                0, 0, 0, 0, 0, 1.0, 40, 10, {25, 12, 2026}, 3.00);

    almacen.registrarPerecedero(levadura);
    almacen.registrarPerecedero(jamon);
    almacen.registrarPerecedero(leche);
    almacen.registrarPerecedero(margarina);

    assert(almacen.tienePerecederos());
    assert(almacen.totalPerecederos() == static_cast<size_t>(4));
    assert(almacen.consultarProximoAVencer().getSKU() == "MP-LEC-001");
    assert(almacen.totalPerecederos() == static_cast<size_t>(4));

    const std::string skusFEFO[] = {"MP-LEC-001", "MP-LEV-001", "MP-JAM-001", "MP-MAR-001"};
    for (const std::string& skuEsperado : skusFEFO)
    {
        ProductoPanaderia despachado = almacen.despacharProximoAVencer();
        assert(despachado.getSKU() == skuEsperado);
    }

    assert(!almacen.tienePerecederos());
    assert(almacen.totalPerecederos() == static_cast<size_t>(0));

    // B. Cierre de ciclo FEFO -> Catalogo (HashMap) -> Kardex (AVLTree)
    {
        SistemaPanaderia sisFefo;
        sisFefo.registrarPerecedero(ProductoPanaderia("MP-HAR-PER", "Harina Perecedera", TipoMasaBase::BLANDA_ENRIQUECIDA,
                                                      0, 0, 0, 0, 0, 1.0, 10, 2, {10, 11, 2026}, 2.00));
        sisFefo.registrarPerecedero(ProductoPanaderia("MP-HAR-PER", "Harina Perecedera", TipoMasaBase::BLANDA_ENRIQUECIDA,
                                                      0, 0, 0, 0, 0, 1.0, 15, 2, {20, 11, 2026}, 2.00));
        assert(sisFefo.totalPerecederos() == static_cast<size_t>(2));
        ProductoPanaderia* enCat = sisFefo.buscarProducto("MP-HAR-PER");
        assert(enCat != nullptr && enCat->getStockActual() == 25);
        assert(enCat->getEsPerecedero());
        assert(sisFefo.esInsumoOculto("MP-HAR-PER"));

        ProductoPanaderia desp1 = sisFefo.despacharProximoAVencer();
        assert(desp1.getSKU() == "MP-HAR-PER" && desp1.getStockActual() == 10);
        assert(enCat->getStockActual() == 15); // Stock reducido en catálogo
        assert(sisFefo.getKardex().totalMovimientos() == static_cast<size_t>(1));

        ProductoPanaderia desp2 = sisFefo.despacharProximoAVencer();
        assert(desp2.getSKU() == "MP-HAR-PER" && desp2.getStockActual() == 15);
        assert(sisFefo.buscarProducto("MP-HAR-PER") == nullptr); // Removido al llegar a stock 0
        assert(sisFefo.getKardex().totalMovimientos() == static_cast<size_t>(2));
        assert(sisFefo.getKardex().verificarBalanceoAVL());
    }

    std::cout << "[OK] Control de Vencimientos FEFO en DynHeap (Min-Heap + ciclo stock/Kardex)\n";
}

// ============================================================================
// 6. KARDEX DE INVENTARIO (Árbol AVL) - Integración existente
// ============================================================================
void probarKardexAVL()
{
    ProductoPanaderia panDeJamon(
        "PAN-JAM-001", "Pan de Jamon Tradicional", TipoMasaBase::DULCE_SOBADA,
        55.0, 180, 30.0, 35, 180, 0.90, 50, 10, {15, 11, 2026}, 12.50
    );

    Receta receta(panDeJamon);
    NodoReceta* raiz = receta.buscarElemento("PAN-JAM-001");
    assert(raiz != nullptr);

    assert(receta.agregarElemento(raiz, ElementoReceta("SUB-REL-001", 0.45, "kg")));
    NodoReceta* nodoRelleno = receta.buscarElemento("SUB-REL-001");
    assert(nodoRelleno != nullptr);

    assert(receta.agregarElemento(nodoRelleno, ElementoReceta("MP-JAM-001", 0.70, "kg")));
    assert(receta.agregarElemento(nodoRelleno, ElementoReceta("MP-TOC-001", 0.15, "kg")));
    assert(receta.agregarElemento(nodoRelleno, ElementoReceta("MP-PAS-001", 0.10, "kg")));
    assert(receta.agregarElemento(nodoRelleno, ElementoReceta("MP-ACE-001", 0.05, "kg")));

    assert(receta.agregarElemento(raiz, ElementoReceta("SUB-MAS-JAM", 0.55, "kg", 0.95)));
    NodoReceta* nodoMasa = receta.buscarElemento("SUB-MAS-JAM");
    assert(nodoMasa != nullptr);
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-HAR-001", 0.60, "kg")));
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-MAR-001", 0.06, "kg")));
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-AZU-001", 0.05, "kg")));
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-AGU-001", 0.22, "kg")));
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-LEV-001", 0.02, "kg")));
    assert(receta.agregarElemento(nodoMasa, ElementoReceta("MP-PAP-001", 0.05, "kg")));
    assert(receta.validarJerarquia());

    Designar::DynArray<ElementoReceta> insumosTotales;
    receta.calcularMateriasPrimas(10.0, insumosTotales);
    assert(insumosTotales.size() == static_cast<Designar::nat_t>(10));

    KardexInventario kardex;
    assert(kardex.estaVacio());

    kardex.registrarMovimiento({20, 11, 2026}, "MP-HAR-001", TipoMovimiento::ENTRADA_COMPRA,
                               100.0, "Compra de harina panadera - Molino Los Andes");
    kardex.registrarMovimiento({1, 11, 2026}, "MP-HAR-001", TipoMovimiento::ENTRADA_COMPRA,
                               80.0, "Stock inicial de harina panadera");
    kardex.registrarMovimiento({10, 11, 2026}, "MP-LEV-001", TipoMovimiento::AJUSTE_INVENTARIO,
                               0.5, "Ajuste por merma de fermentacion");
    kardex.registrarMovimiento({5, 11, 2026}, "MP-JAM-001", TipoMovimiento::ENTRADA_COMPRA,
                               25.0, "Ingreso de jamon ahumado");
    kardex.registrarMovimiento({15, 11, 2026}, "MP-HAR-001", TipoMovimiento::EGRESO_PRODUCCION,
                               12.5, "Consumo de harina turno matutino");
    kardex.registrarMovimiento({28, 11, 2026}, "MP-AZU-001", TipoMovimiento::ENTRADA_COMPRA,
                               40.0, "Reposicion de azucar blanquilla");

    Designar::DynArray<MovimientoKardex> egresosDFS =
        generarMovimientosEgreso(insumosTotales, panDeJamon.getSKU(), {12, 11, 2026});
    kardex.registrarMovimientos(egresosDFS);

    assert(kardex.totalMovimientos() == static_cast<size_t>(6) + static_cast<size_t>(egresosDFS.size()));
    assert(kardex.verificarBalanceoAVL());

    Designar::DynArray<MovimientoKardex> rangoFechas =
        kardex.consultarPorRangoFechas({5, 11, 2026}, {15, 11, 2026});
    assert(rangoFechas.size() == static_cast<Designar::nat_t>(3) + egresosDFS.size());
    for (Designar::nat_t i = 1; i < rangoFechas.size(); ++i)
    {
        assert(!(rangoFechas[i].fechaTransaccion < rangoFechas[i - 1].fechaTransaccion));
    }

    Designar::DynArray<MovimientoKardex> harinaEnRango =
        kardex.consultarPorRangoYSKU({1, 11, 2026}, {15, 11, 2026}, "MP-HAR-001");
    assert(harinaEnRango.size() == static_cast<Designar::nat_t>(3));

    Designar::DynArray<MovimientoKardex> entradasEnRango =
        kardex.consultarPorRangoYTipo({1, 11, 2026}, {20, 11, 2026}, TipoMovimiento::ENTRADA_COMPRA);
    assert(entradasEnRango.size() == static_cast<Designar::nat_t>(3));

    Designar::DynArray<MovimientoKardex> rangoInvertido =
        kardex.consultarPorRangoFechas({20, 11, 2026}, {5, 11, 2026});
    assert(rangoInvertido.is_empty());

    std::cout << "[OK] Kardex de Inventario en AVLTree (balanceo y consultas por rango)\n";
}

// ============================================================================
// 7. PERSISTENCIA JSON Y UNIFICACIÓN DEL SISTEMA - Integración existente
// ============================================================================
void probarPersistenciaJSON()
{
    SistemaPanaderia sistemaUnificado;
    sistemaUnificado.cargarDatosPorDefecto();

    // Tras cargarDatosPorDefecto(): 3 PAN-* + 4 MP-* (perecederos) = 7 productos en catálogo
    assert(sistemaUnificado.obtenerListaProductos().size() == static_cast<Designar::nat_t>(7));
    // Solo los 3 productos completos (PAN-*) deben ser vendibles
    assert(sistemaUnificado.obtenerProductosVendibles().size() == static_cast<Designar::nat_t>(3));

    // Validación de esInsumoOculto(): los MP-* creados por registrarPerecedero() son ocultos
    assert(sistemaUnificado.esInsumoOculto("MP-LEV-001"));
    assert(sistemaUnificado.esInsumoOculto("MP-JAM-001"));
    assert(sistemaUnificado.esInsumoOculto("MP-LEC-001"));
    assert(sistemaUnificado.esInsumoOculto("MP-MAR-001"));
    // Los productos PAN-* NUNCA deben ser ocultos, aunque tengan fecha de vencimiento
    assert(!sistemaUnificado.esInsumoOculto("PAN-JAM-001"));
    assert(!sistemaUnificado.esInsumoOculto("PAN-CAN-001"));
    assert(!sistemaUnificado.esInsumoOculto("PAN-CAM-001"));
    // SKU inexistente o vacío no es oculto
    assert(!sistemaUnificado.esInsumoOculto(""));
    assert(!sistemaUnificado.esInsumoOculto("SKU-FANTASMA"));

    assert(sistemaUnificado.obtenerNombreSKU("PAN-JAM-001") == "Pan de Jamon Tradicional");
    assert(sistemaUnificado.obtenerNombreSKU("SUB-REL-001") == "Relleno Pan de Jamon");
    assert(sistemaUnificado.obtenerNombreSKU("MP-HAR-001") == "Harina Panadera");

    assert(sistemaUnificado.registrarVentaPOS("PAN-JAM-001", 5, {19, 11, 2026}));
    assert(!sistemaUnificado.registrarVentaPOS("PAN-JAM-001", 999, {19, 11, 2026}));

    const std::string rutaJsonPrueba = "build/test_bakery_data.json";
    assert(sistemaUnificado.guardarDatosJSON(rutaJsonPrueba));

    SistemaPanaderia sistemaCargado;
    assert(sistemaCargado.cargarDatosJSON(rutaJsonPrueba));
    std::filesystem::remove(rutaJsonPrueba);

    ProductoPanaderia* prodCargado = sistemaCargado.buscarProducto("PAN-JAM-001");
    Receta* recCargada = sistemaCargado.buscarReceta("PAN-JAM-001");
    Designar::DynArray<ElementoReceta> insumosRecCargada;
    assert(recCargada != nullptr);
    recCargada->calcularMateriasPrimas(10.0, insumosRecCargada);

    // Tras recargar JSON: mismos 7 productos (3 PAN-* + 4 MP-*) y 3 vendibles
    assert(sistemaCargado.obtenerListaProductos().size() == static_cast<Designar::nat_t>(7));
    assert(sistemaCargado.obtenerProductosVendibles().size() == static_cast<Designar::nat_t>(3));

    assert(prodCargado != nullptr && prodCargado->getStockActual() == 45);
    assert(casiIgual(prodCargado->getCostoUnitario(), 7.50));
    assert(casiIgual(prodCargado->getPrecioVenta(), 12.50));
    assert(casiIgual(prodCargado->getMargenUnitario(), 5.00));
    assert(recCargada->validarJerarquia());
    assert(insumosRecCargada.size() == static_cast<Designar::nat_t>(10));
    assert(sistemaCargado.getLotes().size() == static_cast<Designar::nat_t>(1));
    assert(sistemaCargado.getLotes()[0].getCodigoLote() == "LOT-20261106-001");
    assert(sistemaCargado.getLotes()[0].getNumeroEventos() == static_cast<size_t>(6));
    assert(sistemaCargado.totalPerecederos() == static_cast<size_t>(4));
    assert(sistemaCargado.consultarProximoAVencer().getSKU() == "MP-LEC-001");
    assert(sistemaCargado.getKardex().totalMovimientos() == static_cast<size_t>(5));
    assert(sistemaCargado.getKardex().verificarBalanceoAVL());

    // Validación de esInsumoOculto() tras recarga JSON
    assert(sistemaCargado.esInsumoOculto("MP-LEV-001"));
    assert(sistemaCargado.esInsumoOculto("MP-JAM-001"));
    assert(sistemaCargado.esInsumoOculto("MP-LEC-001"));
    assert(sistemaCargado.esInsumoOculto("MP-MAR-001"));
    assert(!sistemaCargado.esInsumoOculto("PAN-JAM-001"));
    assert(!sistemaCargado.esInsumoOculto("PAN-CAN-001"));
    assert(!sistemaCargado.esInsumoOculto("PAN-CAM-001"));

    // Migración automática de JSON legacy (sin precioVenta y con MP-* directo en raíz)
    {
        const std::string rutaLegacy = "build/test_legacy_data.json";
        std::ofstream outLeg(rutaLegacy);
        assert(outLeg.is_open());
        outLeg << "{\n"
               << "  \"nombresSKU\": [],\n"
               << "  \"productos\": [\n"
               << "    {\"sku\": \"PAN-LEG-001\", \"nombre\": \"Pan Legacy\", \"tipoMasa\": 0, "
               << "\"hidratacion\": 60, \"tiempoFermentacion\": 90, \"temperaturaFermentacion\": 28, "
               << "\"tiempoHorneado\": 25, \"temperaturaHorneado\": 190, \"rendimientoMasa\": 0.9, "
               << "\"stockActual\": 12, \"stockMinimo\": 3, "
               << "\"fechaVencimiento\": {\"dia\": 20, \"mes\": 11, \"anio\": 2026}, "
               << "\"costoUnitario\": 4.25, \"alergenos\": []}\n"
               << "  ],\n"
               << "  \"recetas\": [\n"
               << "    {\"sku\": \"PAN-LEG-001\", \"nombre\": \"Pan Legacy\", \"nodosReceta\": [\n"
               << "      {\"padreIndice\": -1, \"sku\": \"PAN-LEG-001\", \"cantidad\": 1, \"unidad\": \"kg\", \"rendimiento\": 0.9},\n"
               << "      {\"padreIndice\": 0, \"sku\": \"MP-HAR-001\", \"cantidad\": 0.7, \"unidad\": \"kg\", \"rendimiento\": 1.0},\n"
               << "      {\"padreIndice\": 0, \"sku\": \"MP-AGU-001\", \"cantidad\": 0.3, \"unidad\": \"kg\", \"rendimiento\": 1.0}\n"
               << "    ]}\n"
               << "  ],\n"
               << "  \"lotes\": [], \"perecederos\": [], \"kardex\": []\n"
               << "}\n";
        outLeg.close();

        SistemaPanaderia sisLegacy;
        assert(sisLegacy.cargarDatosJSON(rutaLegacy));
        std::filesystem::remove(rutaLegacy);

        ProductoPanaderia* pLeg = sisLegacy.buscarProducto("PAN-LEG-001");
        assert(pLeg != nullptr);
        assert(casiIgual(pLeg->getCostoUnitario(), 4.25));
        assert(casiIgual(pLeg->getPrecioVenta(), 4.25));

        Receta* rLeg = sisLegacy.buscarReceta("PAN-LEG-001");
        assert(rLeg != nullptr);
        assert(rLeg->validarJerarquia());
        Designar::DynArray<ElementoReceta> insLeg;
        rLeg->calcularMateriasPrimas(9.0, insLeg);
        assert(insLeg.size() == static_cast<Designar::nat_t>(2));
    }
    
    // No se debe permitir vender un insumo oculto en el POS
    assert(!sistemaCargado.registrarVentaPOS("MP-LEV-001", 1, {19, 11, 2026}));
    assert(sistemaCargado.buscarProductoVendible("MP-LEV-001") == nullptr);

    // Insumo con prefijo MP sin guion (ej. MP001): debe quedar oculto y no vendible
    sistemaCargado.registrarPerecedero(ProductoPanaderia(
        "MP001", "Insumo Sin Guion", TipoMasaBase::BLANDA_ENRIQUECIDA,
        0, 0, 0, 0, 0, 1.0, 20, 5, {28, 11, 2026}, 3.00
    ));
    assert(sistemaCargado.esInsumoOculto("MP001"));
    assert(sistemaCargado.buscarProductoVendible("MP001") == nullptr);
    assert(sistemaCargado.obtenerProductosVendibles().size() == static_cast<Designar::nat_t>(3));
    assert(!sistemaCargado.registrarVentaPOS("MP001", 1, {19, 11, 2026}));

    std::cout << "[OK] Persistencia JSON e integridad completa del sistema\n";
}

// ============================================================================
// 8. BENCHMARK EMPÍRICO DE ORDENAMIENTO - Integración existente
// ============================================================================
void probarBenchmarkOrdenamiento()
{
    const int tamanosPrueba[] = {20, 50, 100, 500, 1000};
    for (int n : tamanosPrueba)
    {
        Designar::DynArray<Bakery::TareaProduccion> gen =
            Bakery::generarListaPrueba(n, Bakery::EstadoLista::ALEATORIO, Bakery::CriterioOrdenamiento::HORA_ENTREGA);
        assert(gen.size() == static_cast<Designar::nat_t>(n));
    }

    auto validarMetricas = [](const Designar::DynArray<Bakery::ResultadoBenchmark>& res) {
        for (Designar::nat_t i = 0; i < res.size(); ++i)
        {
            const Bakery::ResultadoBenchmark& r = res[i];
            assert(r.repeticiones >= 1);
            assert(r.tiempoMinimoUs >= 0.0);
            assert(r.tiempoMinimoUs <= r.tiempoPromedioUs + 1e-9);
            assert(r.tiempoPromedioUs <= r.tiempoMaximoUs + 1e-9);
        }
    };

    Designar::DynArray<Bakery::ResultadoBenchmark> bench100 =
        Bakery::ejecutarBenchmarkCompleto(100, Bakery::CriterioOrdenamiento::HORA_ENTREGA, 5);
    assert(bench100.size() == static_cast<Designar::nat_t>(12));
    validarMetricas(bench100);

    Designar::DynArray<Bakery::ResultadoBenchmark> suite =
        Bakery::ejecutarSuiteBenchmark(Bakery::CriterioOrdenamiento::HORA_ENTREGA, 10);
    assert(suite.size() == static_cast<Designar::nat_t>(60));
    validarMetricas(suite);

    std::cout << "[OK] Motor de Benchmark (12 filas individuales y 60 filas en suite)\n\n";
    std::cout << "  Resumen empirico (Criterio: Hora de Entrega, 10 repeticiones, tiempos en us):\n";
    std::cout << "  " << std::left
              << std::setw(6) << "n"
              << std::setw(15) << "Escenario"
              << std::setw(15) << "Algoritmo"
              << std::right
              << std::setw(10) << "Min(us)"
              << std::setw(10) << "Prom(us)"
              << std::setw(10) << "Max(us)" << "\n";
    std::cout << "  ------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(2);
    for (Designar::nat_t i = 0; i < suite.size(); ++i)
    {
        const Bakery::ResultadoBenchmark& r = suite[i];
        std::cout << "  " << std::left
                  << std::setw(6) << r.tamano
                  << std::setw(15) << r.getNombreEstado()
                  << std::setw(15) << r.getNombreAlgoritmo()
                  << std::right
                  << std::setw(10) << r.tiempoMinimoUs
                  << std::setw(10) << r.tiempoPromedioUs
                  << std::setw(10) << r.tiempoMaximoUs << "\n";
    }
    std::cout << "\n";
}

// ============================================================================
// 9. AUDITORÍA DE MEMORIA, DESTRUCTORES Y CASOS BORDE
// ============================================================================
void probarCasosBordeYMemoria()
{
    // 9.1 ProductoPanaderia: inicializacion segura, copia sin UB y stock limite
    {
        ProductoPanaderia porDefecto;
        ProductoPanaderia copiaDefecto(porDefecto);
        assert(copiaDefecto.estaVencido({1, 1, 2026}));

        copiaDefecto.setStockActual(-10);
        assert(copiaDefecto.getStockActual() == 0);

        copiaDefecto.setStockActual(15);
        copiaDefecto.reducirStock(-5);
        copiaDefecto.reducirStock(0);
        assert(copiaDefecto.getStockActual() == 15);

        copiaDefecto.reducirStock(999);
        assert(copiaDefecto.getStockActual() == 0);
    }

    // 9.2 Receta: padre nullptr, cantidades invalidas y destruccion repetida (~Receta)
    {
        ProductoPanaderia prod("PAN-EDGE-001", "Pan Borde", TipoMasaBase::BLANDA_ENRIQUECIDA,
                               60.0, 90, 28.0, 25, 190, 0.90, 10, 2, {20, 12, 2026}, 5.0);

        for (int iter = 0; iter < 25; ++iter)
        {
            Receta* r = new Receta(prod);
            NodoReceta* raiz = r->getRaiz();
            assert(raiz != nullptr);

            assert(!r->agregarElemento(nullptr, ElementoReceta("MP-NULO", 1.0, "kg")));
            assert(!r->agregarElemento(raiz, ElementoReceta("MP-SAL-001", 0.02, "kg")));
            assert(r->agregarElemento(raiz, ElementoReceta("SUB-BORDE", 0.5, "kg", 0.85)));
            NodoReceta* sub = r->buscarElemento("SUB-BORDE");
            assert(sub != nullptr);
            assert(r->agregarElemento(sub, ElementoReceta("MP-HAR-001", 0.8, "kg")));
            assert(r->agregarElemento(sub, ElementoReceta("MP-AGU-001", 0.2, "kg")));
            assert(r->agregarElemento(sub, ElementoReceta("MP-SAL-001", 0.02, "kg")));
            assert(r->validarJerarquia());

            Designar::DynArray<ElementoReceta> vacio;
            r->calcularMateriasPrimas(0.0, vacio);
            assert(vacio.is_empty());
            r->calcularMateriasPrimas(-5.0, vacio);
            assert(vacio.is_empty());
            r->calcularMateriasPrimas(std::numeric_limits<double>::quiet_NaN(), vacio);
            assert(vacio.is_empty());

            Designar::DynArray<ElementoReceta> validos;
            r->calcularMateriasPrimas(10.0, validos);
            assert(validos.size() == static_cast<Designar::nat_t>(3));

            delete r;
        }
    }

    // 9.3 SistemaPanaderia: RAII, eliminacion inmediata, mezcla stack/heap y entradas invalidas
    {
        SistemaPanaderia sistema;
        sistema.cargarDatosPorDefecto();
        sistema.cargarDatosPorDefecto(); // Segunda recarga consecutiva sin fugar la primera

        // Tras cargarDatosPorDefecto(): 3 PAN-* + 4 MP-* = 7 productos; 3 vendibles
        assert(sistema.obtenerListaProductos().size() == static_cast<Designar::nat_t>(7));
        assert(sistema.obtenerProductosVendibles().size() == static_cast<Designar::nat_t>(3));
        assert(sistema.esInsumoOculto("MP-LEV-001"));
        assert(!sistema.esInsumoOculto("PAN-JAM-001"));

        for (int i = 0; i < 20; ++i)
        {
            std::string sku = "TMP-SKU-" + std::to_string(i);
            auto* p = new ProductoPanaderia(sku, "Producto Temporal", TipoMasaBase::CRUJIENTE_RUSTICA,
                                            62.0, 60, 26.0, 20, 200, 0.90, 0, 5, {15, 12, 2026}, 2.0);
            assert(sistema.registrarProducto(p, true));

            auto* r1 = new Receta(*p);
            assert(r1->agregarElemento(r1->getRaiz(), ElementoReceta("SUB-TMP-1", 1.0, "kg")));
            assert(r1->agregarElemento(r1->buscarElemento("SUB-TMP-1"), ElementoReceta("MP-HAR-001", 0.7, "kg")));
            assert(sistema.registrarReceta(r1, true));

            // Reemplazo de receta con liberacion inmediata de r1
            assert(sistema.eliminarReceta(sku));
            auto* r2 = new Receta(*p);
            assert(r2->agregarElemento(r2->getRaiz(), ElementoReceta("SUB-TMP-2", 1.0, "kg")));
            assert(r2->agregarElemento(r2->buscarElemento("SUB-TMP-2"), ElementoReceta("MP-HAR-001", 0.8, "kg")));
            assert(sistema.registrarReceta(r2, true));

            // POS con stock 0, cantidad <= 0 o SKU inexistente
            assert(!sistema.registrarVentaPOS(sku, 1, {1, 12, 2026}));
            assert(!sistema.registrarVentaPOS(sku, 0, {1, 12, 2026}));
            assert(!sistema.registrarVentaPOS(sku, -3, {1, 12, 2026}));
            assert(!sistema.registrarVentaPOS("NO-EXISTE", 1, {1, 12, 2026}));

            assert(sistema.eliminarProducto(sku));
            assert(sistema.eliminarReceta(sku));
            assert(!sistema.existeProducto(sku));
            assert(!sistema.existeReceta(sku));
        }

        // Mezcla segura de objetos en stack (tomarPropiedad = false) con heap
        ProductoPanaderia prodStack("STK-001", "Producto Stack", TipoMasaBase::INTEGRAL,
                                    65.0, 90, 27.0, 30, 200, 0.90, 5, 1, {20, 12, 2026}, 4.0);
        Receta recStack(prodStack);
        assert(recStack.agregarElemento(recStack.getRaiz(), ElementoReceta("SUB-STK-001", 1.0, "kg")));
        assert(recStack.agregarElemento(recStack.buscarElemento("SUB-STK-001"), ElementoReceta("MP-HAR-001", 0.9, "kg")));
        assert(sistema.registrarProducto(&prodStack, false));
        assert(sistema.registrarReceta(&recStack, false));
        assert(sistema.eliminarProducto("STK-001"));
        assert(sistema.eliminarReceta("STK-001"));

        // Pedidos de produccion invalidos no alteran el Kardex
        const size_t movAntes = sistema.getKardex().totalMovimientos();
        Designar::DynArray<ElementoReceta> ins;
        assert(!sistema.procesarPedidoProduccion("PAN-JAM-001", 0.0, {1, 12, 2026}, ins));
        assert(!sistema.procesarPedidoProduccion("PAN-JAM-001", -2.0, {1, 12, 2026}, ins));
        assert(!sistema.procesarPedidoProduccion("PAN-JAM-001", std::numeric_limits<double>::quiet_NaN(), {1, 12, 2026}, ins));
        assert(!sistema.procesarPedidoProduccion("SKU-INEXISTENTE", 5.0, {1, 12, 2026}, ins));
        assert(ins.is_empty());
        assert(sistema.getKardex().totalMovimientos() == movAntes);
    }

    // 9.4 LoteProduccion y GestionPerecederos: copia, vaciado y destructores (~)
    {
        LoteProduccion lote("LOT-BORDE-001", "PAN-JAM-001", 5.0, {1, 12, 2026});
        lote.registrarEvento("Pesaje", "Control inicial", "Tester", {1, 12, 2026});
        lote.registrarEvento("Horneado", "Control final", "Tester", {1, 12, 2026});
        LoteProduccion copiaLote = lote;
        assert(copiaLote.getNumeroEventos() == static_cast<size_t>(2));

        GestionPerecederos almacen;
        almacen.registrarPerecedero(ProductoPanaderia("MP-A", "Insumo A", TipoMasaBase::BLANDA_ENRIQUECIDA,
                                                    0, 0, 0, 0, 0, 1.0, 5, 1, {5, 12, 2026}, 1.0));
        almacen.registrarPerecedero(ProductoPanaderia("MP-B", "Insumo B", TipoMasaBase::BLANDA_ENRIQUECIDA,
                                                    0, 0, 0, 0, 0, 1.0, 5, 1, {3, 12, 2026}, 1.0));
        while (almacen.tienePerecederos())
        {
            almacen.despacharProximoAVencer();
        }
        assert(almacen.totalPerecederos() == static_cast<size_t>(0));
    }

    // 9.5 Validacion de fecha en dominio y separacion costoUnitario / precioVenta
    {
        assert(fecha::esValida(29, 2, 2024));
        assert(!fecha::esValida(29, 2, 2025));
        assert(!fecha::esValida(31, 2, 2025));
        assert(!fecha::esValida(31, 4, 2025));
        assert(!fecha::esValida(1, 13, 2025));
        assert(!fecha::esValida(0, 5, 2025));

        bool lanzoFecha = false;
        try { (void)fecha::crear(31, 2, 2025); }
        catch (const std::invalid_argument&) { lanzoFecha = true; }
        assert(lanzoFecha);

        bool lanzoProd = false;
        try
        {
            ProductoPanaderia bad("PAN-BAD", "Invalido", TipoMasaBase::INTEGRAL,
                                  60, 60, 25, 20, 200, 0.9, 1, 1, {31, 2, 2025}, 5.0, 3.0);
        }
        catch (const std::invalid_argument&) { lanzoProd = true; }
        assert(lanzoProd);

        bool lanzoLote = false;
        try { LoteProduccion badLote("LOT-BAD", "PAN-JAM-001", 5.0, {29, 2, 2025}); }
        catch (const std::invalid_argument&) { lanzoLote = true; }
        assert(lanzoLote);

        LoteProduccion loteVal("LOT-VAL", "PAN-JAM-001", 5.0, {15, 11, 2026});
        assert(!loteVal.registrarEvento("Horneado", "Fecha mala", "Tester", {31, 4, 2025}));
        assert(loteVal.getNumeroEventos() == static_cast<size_t>(0));

        KardexInventario kVal;
        assert(!kVal.registrarMovimiento({31, 2, 2025}, "MP-HAR-001", TipoMovimiento::ENTRADA_COMPRA, 10.0, "Mala"));
        assert(kVal.estaVacio());

        SistemaPanaderia sisVal;
        sisVal.cargarDatosPorDefecto();
        ProductoPanaderia* pJam = sisVal.buscarProducto("PAN-JAM-001");
        assert(pJam != nullptr);
        assert(casiIgual(pJam->getCostoUnitario(), 7.50));
        assert(casiIgual(pJam->getPrecioVenta(), 12.50));
        assert(casiIgual(pJam->getMargenUnitario(), 5.00));
        const int stockPrev = pJam->getStockActual();
        assert(!sisVal.registrarVentaPOS("PAN-JAM-001", 1, {31, 2, 2025}));
        assert(pJam->getStockActual() == stockPrev);

        GestionPerecederos almDef;
        ProductoPanaderia prodSinFecha; // {0, 0, 0} -> no valida para FEFO
        almDef.registrarPerecedero(prodSinFecha);
        assert(!almDef.tienePerecederos());
    }

    // 9.6 Eliminacion segura de producto y refresco de cache de vendibles (sin UAF)
    {
        SistemaPanaderia sisDel;
        sisDel.cargarDatosPorDefecto();
        const size_t totalAntes = sisDel.obtenerProductosVendibles().size();
        assert(totalAntes >= static_cast<size_t>(2));
        assert(sisDel.eliminarProducto("PAN-CAN-001"));
        assert(sisDel.eliminarReceta("PAN-CAN-001"));

        const Designar::DynArray<ProductoPanaderia*>& vendiblesDespues = sisDel.obtenerProductosVendibles();
        assert(vendiblesDespues.size() == totalAntes - 1);
        for (Designar::nat_t i = 0; i < vendiblesDespues.size(); ++i)
        {
            ProductoPanaderia* p = vendiblesDespues[i];
            assert(p != nullptr);
            assert(p->getSKU() != "PAN-CAN-001");
            assert(!p->getNombre().empty());
        }
    }

    // 9.7 Soporte de hora, minuto y segundo en struct fecha, Kardex por rango y JSON
    {
        assert(fecha::esValida(16, 12, 2026, 17, 3, 41));
        assert(!fecha::esValida(16, 12, 2026, 24, 0, 0));
        assert(!fecha::esValida(16, 12, 2026, 12, 60, 0));
        assert(!fecha::esValida(16, 12, 2026, 12, 0, 60));
        assert(!fecha::esValida(16, 12, 2026, -1, 0, 0));

        bool lanzoHora = false;
        try { (void)fecha::crear(16, 12, 2026, 25, 0, 0); }
        catch (const std::invalid_argument&) { lanzoHora = true; }
        assert(lanzoHora);

        fecha f1 = fecha::crear(16, 12, 2026, 17, 3, 40);
        fecha f2 = fecha::crear(16, 12, 2026, 17, 3, 41);
        assert(f1 < f2);

        KardexInventario kHora;
        assert(kHora.registrarMovimiento(f2, "MP-HAR-001", TipoMovimiento::ENTRADA_COMPRA, 5.0, "Tarde"));
        assert(kHora.registrarMovimiento(f1, "MP-HAR-001", TipoMovimiento::ENTRADA_COMPRA, 3.0, "Antes"));
        Designar::DynArray<MovimientoKardex> diaCompleto =
            kHora.consultarPorRangoFechas({16, 12, 2026}, {16, 12, 2026});
        assert(diaCompleto.size() == static_cast<size_t>(2));
        assert(diaCompleto[0].fechaTransaccion == f1);
        assert(diaCompleto[1].fechaTransaccion == f2);

        const std::string rutaHoraJson = "/tmp/bakery_test_hora.json";
        SistemaPanaderia sisOrig;
        sisOrig.cargarDatosPorDefecto();
        sisOrig.registrarMovimientoInventario({f2, "PAN-JAM-001", TipoMovimiento::VENTA_POS, 1.0, "Venta hora"});
        assert(sisOrig.guardarDatosJSON(rutaHoraJson));

        SistemaPanaderia sisRec;
        assert(sisRec.cargarDatosJSON(rutaHoraJson));
        Designar::DynArray<MovimientoKardex> movsRec =
            sisRec.getKardex().consultarPorRangoFechas({16, 12, 2026}, {16, 12, 2026});
        bool halladoHora = false;
        for (size_t i = 0; i < movsRec.size(); ++i)
        {
            if (movsRec[i].descripcion == "Venta hora" && movsRec[i].fechaTransaccion == f2)
            {
                halladoHora = true;
                break;
            }
        }
        assert(halladoHora);
        std::remove(rutaHoraJson.c_str());
    }

    std::cout << "[OK] Auditoria de memoria, destructores y casos borde (RAII, nullptr, stock 0, entradas invalidas)\n";
}

void probarEstresYRegresiones()
{
    // 10.1 Estres de volumen: HashMap + POS + eliminaciones (1000 productos)
    {
        SistemaPanaderia sys;
        for (int i = 0; i < 1000; ++i)
        {
            const std::string sku = "PAN-STR-" + std::to_string(i);
            auto* p = new ProductoPanaderia(
                sku, "Pan \"Stress\" \\ #" + std::to_string(i),
                static_cast<TipoMasaBase>(i % 6), 60.0, 120, 28.0, 30, 200,
                0.88, 100, 10, {15, 11, 2026, 10, 0, 0}, 5.50, 2.25
            );
            assert(sys.registrarProducto(p, true));
        }
        assert(sys.obtenerListaProductos().size() == static_cast<size_t>(1000));
        assert(sys.obtenerProductosVendibles().size() == static_cast<size_t>(1000));
        for (int i = 0; i < 1000; ++i)
        {
            const std::string sku = "PAN-STR-" + std::to_string(i);
            assert(sys.registrarVentaPOS(sku, 50, {10, 11, 2026, 8, i % 60, i % 60}));
            assert(!sys.registrarVentaPOS(sku, 51, {10, 11, 2026, 8, 0, 0}));
        }
        for (int i = 0; i < 500; ++i)
        {
            assert(sys.eliminarProducto("PAN-STR-" + std::to_string(i)));
            assert(!sys.eliminarProducto("PAN-STR-" + std::to_string(i)));
        }
        assert(sys.obtenerListaProductos().size() == static_cast<size_t>(500));
        assert(sys.obtenerProductosVendibles().size() == static_cast<size_t>(500));
        assert(sys.getKardex().totalMovimientos() == static_cast<size_t>(1000));
        assert(sys.getKardex().verificarBalanceoAVL());
    }

    // 10.2 Estres Kardex AVL (2000 movimientos) + rechazo de NaN/Inf
    {
        KardexInventario k;
        assert(!k.registrarMovimiento({10, 11, 2026}, "MP-BAD", TipoMovimiento::ENTRADA_COMPRA,
                                      std::numeric_limits<double>::quiet_NaN(), "NaN"));
        assert(!k.registrarMovimiento({10, 11, 2026}, "MP-BAD", TipoMovimiento::ENTRADA_COMPRA,
                                      std::numeric_limits<double>::infinity(), "Inf"));
        assert(!k.registrarMovimiento({10, 11, 2026}, "MP-BAD", TipoMovimiento::ENTRADA_COMPRA,
                                      -std::numeric_limits<double>::infinity(), "-Inf"));

        for (int i = 0; i < 2000; ++i)
        {
            const int dia = (i % 28) + 1;
            const int mes = ((i / 28) % 12) + 1;
            const int anio = 2025 + ((i / 336) % 3);
            const int hora = i % 24;
            const int min = (i * 7) % 60;
            const int seg = (i * 13) % 60;
            assert(k.registrarMovimiento(
                {dia, mes, anio, hora, min, seg},
                "MP-K-" + std::to_string(i % 25),
                static_cast<TipoMovimiento>(i % 4),
                1.5 * (i % 10 + 1),
                "Stress " + std::to_string(i)
            ));
        }
        assert(k.totalMovimientos() == static_cast<size_t>(2000));
        assert(k.verificarBalanceoAVL());
    }

    // 10.3 Estres Perecederos FEFO (500 lotes + despacho ordenado)
    {
        SistemaPanaderia sys;
        for (int i = 0; i < 500; ++i)
        {
            const int dia = ((i * 17) % 28) + 1;
            const int mes = ((i * 5) % 12) + 1;
            const int anio = 2026 + (i % 4);
            const int hora = (i * 3) % 24;
            const std::string sku = "MP-PER-" + std::to_string(i % 20);
            sys.registrarPerecedero(ProductoPanaderia(
                sku, "Insumo " + std::to_string(i % 20),
                TipoMasaBase::BLANDA_ENRIQUECIDA, 0, 0, 0, 0, 0, 1.0, 5, 1,
                {dia, mes, anio, hora, 0, 0}, 2.0
            ));
        }
        assert(sys.totalPerecederos() == static_cast<size_t>(500));
        assert(sys.obtenerProductosVendibles().is_empty());
        fecha prev{1, 1, 1900, 0, 0, 0};
        int despachados = 0;
        while (sys.tienePerecederos())
        {
            ProductoPanaderia p = sys.despacharProximoAVencer();
            assert(!(p.getFechaVencimiento() < prev));
            prev = p.getFechaVencimiento();
            ++despachados;
        }
        assert(despachados == 500);
        assert(sys.getKardex().totalMovimientos() == static_cast<size_t>(500));
        assert(sys.getKardex().verificarBalanceoAVL());
    }

    // 10.4 Estres Lotes SLList (100 lotes x 20 eventos)
    {
        SistemaPanaderia sys;
        for (int i = 0; i < 100; ++i)
        {
            LoteProduccion lote("LOT-" + std::to_string(i), "PAN-JAM-001", 25.0 + i, {10, 11, 2026, 6, 0, 0});
            for (int e = 0; e < 20; ++e)
            {
                assert(lote.registrarEvento("Etapa " + std::to_string(e), "Desc " + std::to_string(e),
                                            "Operador", {10, 11, 2026, 6, e % 60, 0}));
            }
            sys.registrarLote(lote);
        }
        assert(sys.getLotes().size() == static_cast<size_t>(100));
        assert(sys.getLotes()[99].getEventos().size() == static_cast<size_t>(20));
    }

    // 10.5 Estres Recetas profundas/anchas + rechazo de NaN/Inf en rendimiento/cantidad
    {
        ProductoPanaderia p("PAN-DEEP-1", "Pan Profundo", TipoMasaBase::MADRE_ACIDA,
                            70.0, 180, 26.0, 35, 220, 0.90, 10, 2, {15, 11, 2026}, 10.0, 4.0);
        Receta r(p);
        NodoReceta* raiz = r.getRaiz();
        assert(!r.agregarElemento(raiz, ElementoReceta("SUB-NAN", 0.5, "kg",
                                                       std::numeric_limits<double>::quiet_NaN(),
                                                       TipoElementoReceta::SUB_RECETA)));
        assert(!r.agregarElemento(raiz, ElementoReceta("SUB-INF", 0.5, "kg",
                                                       std::numeric_limits<double>::infinity(),
                                                       TipoElementoReceta::SUB_RECETA)));
        assert(!r.agregarElemento(raiz, ElementoReceta("SUB-ZERO", 0.5, "kg", 0.0,
                                                       TipoElementoReceta::SUB_RECETA)));
        assert(!r.agregarElemento(raiz, ElementoReceta("SUB-OVER", 0.5, "kg", 1.5,
                                                       TipoElementoReceta::SUB_RECETA)));

        for (int s = 0; s < 15; ++s)
        {
            const std::string subSku = "SUB-S-" + std::to_string(s);
            assert(r.agregarElemento(raiz, ElementoReceta(subSku, 1.0 / 15.0, "kg", 0.95,
                                                          TipoElementoReceta::SUB_RECETA)));
            NodoReceta* sub = r.buscarElemento(subSku);
            assert(sub != nullptr);
            for (int m = 0; m < 6; ++m)
            {
                assert(r.agregarElemento(sub, ElementoReceta("MP-ING-" + std::to_string(m), 0.1, "kg")));
            }
        }
        assert(r.validarJerarquia());
        Designar::DynArray<ElementoReceta> ins;
        r.calcularMateriasPrimas(500.0, ins);
        assert(ins.size() == static_cast<size_t>(6));
        for (size_t i = 0; i < ins.size(); ++i)
        {
            assert(std::isfinite(ins[i].getCantidad()) && ins[i].getCantidad() > 0.0);
        }
    }

    // 10.6 Regresion: saneamiento y proteccion anti-overflow en ProductoPanaderia
    {
        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        const double infVal = std::numeric_limits<double>::infinity();
        ProductoPanaderia pSan("PAN-SAN-1", "Pan Saneado", TipoMasaBase::INTEGRAL,
                               nanVal, -10, infVal, -5, 180, nanVal, -50, -3,
                               {15, 11, 2026}, nanVal, infVal);
        assert(pSan.getPorcentajeHidratacion() == 0.0);
        assert(pSan.getTiempoFermentacion() == 0);
        assert(pSan.getTemperaturaFermentacion() == 0.0);
        assert(pSan.getTiempoHorneado() == 0);
        assert(pSan.getRendimientoMasa() == 1.0);
        assert(pSan.getStockActual() == 0);
        assert(pSan.getStockMinimo() == 0);
        assert(pSan.getPrecioVenta() == 0.0);
        assert(pSan.getCostoUnitario() == 0.0);

        pSan.setStockActual(std::numeric_limits<int>::max() - 5);
        pSan.aumentarStock(100);
        assert(pSan.getStockActual() == std::numeric_limits<int>::max());
    }

    // 10.7 Regresion: persistencia JSON atomica y fuzzing de archivos malformados/extremos
    {
        const std::string rutaAtomica = "/tmp/bakery_test_atomico.json";
        SistemaPanaderia sys;
        sys.cargarDatosPorDefecto();
        assert(sys.guardarDatosJSON(rutaAtomica));
        assert(!std::filesystem::exists(rutaAtomica + ".tmp"));

        SistemaPanaderia rec;
        assert(rec.cargarDatosJSON(rutaAtomica));
        assert(rec.obtenerListaProductos().size() == sys.obtenerListaProductos().size());
        std::filesystem::remove(rutaAtomica);

        const char* malos[] = {
            "",
            "{",
            "[]",
            "{\"productos\": [{\"sku\": \"PAN-X\", \"tipoMasa\": 99999, \"stockActual\": 1e20, \"fechaVencimiento\": {\"dia\": 31, \"mes\": 2, \"anio\": 2026}}]}",
            "{\"recetas\": [{\"sku\": \"PAN-BAD\", \"nodosReceta\": [{\"padreIndice\": -1}, {\"padreIndice\": 999999, \"sku\": \"MP-1\", \"cantidad\": 1.0}]}]}",
            "{\"kardex\": [{\"fecha\": {\"dia\": 1, \"mes\": 1, \"anio\": 2026, \"hora\": 99}, \"tipo\": -5, \"cantidad\": 1e308}]}"
        };
        for (int m = 0; m < 6; ++m)
        {
            const std::string fpath = "/tmp/bakery_test_fuzz_" + std::to_string(m) + ".json";
            std::ofstream f(fpath);
            f << malos[m];
            f.close();
            SistemaPanaderia tmp;
            (void)tmp.cargarDatosJSON(fpath);
            std::filesystem::remove(fpath);
        }
    }

    std::cout << "[OK] Pruebas de estres y regresiones (volumen, NaN/Inf, anti-overflow, JSON atomico/fuzzing)\n";
}

int main()
{
    std::cout << "====================================================\n";
    std::cout << "  SUITE DE PRUEBAS UNITARIAS E INTEGRALES (bin/test)\n";
    std::cout << "====================================================\n";

    probarOrdenesProduccion();
    probarPuntoDeVentaHashMap();
    probarExplosionRecetasDFS();
    probarTrazabilidadSLList();
    probarControlVencimientosFEFO();
    probarKardexAVL();
    probarPersistenciaJSON();
    probarBenchmarkOrdenamiento();
    probarCasosBordeYMemoria();
    probarEstresYRegresiones();

    std::cout << "====================================================\n";
    std::cout << "  TODAS LAS ASERCIONES PASARON CON EXITO\n";
    std::cout << "====================================================\n";
    return 0;
}