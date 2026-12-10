# Resumen de Cambios — Bakery System (Para cuando regreses)

Este documento resume todo lo integrado, corregido, rediseñado y verificado en el repositorio.

---

## 1. Flujo de Ramas Git Realizado

1. **`fix/detalles-interfaz-gui` $\rightarrow$ `development`**
   - Commit `30afe74`: `fix: mejorar ordenamiento en tablas, anchos de campos y etiquetas en GUI`
   - Merge a `development`: `68f2861`.
2. **`origin/fix/reparacion-gestion-perecederos-fefo` $\rightarrow$ `development`**
   - Integrado sin conflictos en `development` (merge `f231998`).
   - Trajo el cierre de ciclo FEFO $\rightarrow$ `HashMap` $\rightarrow$ `KardexInventario`, el uso de `esPerecedero` con `esInsumoOculto()` / `obtenerProductosVendibles()`, y la detección POSIX en `Makefile`.
   - Verificado en `development` con `make clean && make all bin/cli && make test` (0 errores, 0 warnings).
3. **Nueva rama creada desde `development`**:
   - **`feature/redisenio-recetas-bottom-up-y-correcciones`** (rama actual de trabajo).
   - `main` permanece intacto y no se realizó `git push`.

---

## 2. Mejoras Funcionales y Rediseño de Interfaz (`src/gui.cpp`)

### A. Rediseño del Constructor de Recetas con Enfoque Bottom-Up (Pestaña 2)
* Reorganizado en **3 pasos ascendentes** (`Materias Primas Base` $\rightarrow$ `Sub-Recetas (Obligatorias)` $\rightarrow$ `Producto Final`) en `renderPestanaCatalogoYRecetas()`:
  * **Paso 1 — Materias Primas e Insumos Base (Nivel Inferior / Hojas):** chips rápidos para 10 insumos frecuentes, carga directa a la sub-receta activa o almacenamiento temporal en un **Banco Base** previo a agruparlos.
  * **Paso 2 — Sub-Recetas (Hijos Obligatorios de la Raíz):** creación de sub-recetas `SUB-*` con proporción por kg, control de `Rendimiento` (0.50–1.00) mostrando explícitamente **% de merma y factor de compensación** (`1.00 / rendimiento`), gestión de ingredientes por sub-receta y botón **"Cargar Receta Actual"** para inspeccionar o editar recetas ya guardadas.
  * **Paso 3 — Vista Previa Bottom-Up y Simulador de Escalado:** diagrama por capas de abajo hacia arriba (`Nivel 1 Base` $\uparrow$ `Nivel 2 Sub-Recetas` $\uparrow$ `Nivel 3 Raíz`), simulador interactivo de lote (`Simular Lote (kg finales)`) con cálculo en tiempo real de masa bruta e insumos consolidados, y validación estricta `Receta::validarJerarquia()` antes de guardar.
* En **Pestaña 3 (`renderPestanaCocina`)**: añadido selector entre **"Vista Bottom-Up (Insumos -> Sub-Recetas -> Pan)"** (por defecto) y **"Vista Top-Down (Arbol Clasico)"** en `CardCocinaArbol`, mostrando proporciones y porcentajes de merma/rendimiento por nivel.

### B. Ocultamiento del Header Superior y Pestaña de Configuración (Engranaje)
* Se eliminó la tarjeta fija superior *"Bakery System — Panaderia Artesanal"* para liberar espacio vertical en todas las pantallas operativas.
* Se agregó un botón con **icono de engranaje** dibujado con primitivas `ImDrawList` (`dibujarIconoEngranaje()`, `TAB_CONFIG = 7`) al final de la barra de navegación principal.
* Nueva vista `renderPestanaConfiguracion()` con 3 bloques:
  1. **Identidad y Créditos:** emblema, autores y resumen de métricas en tiempo real del sistema.
  2. **Preferencias de Interfaz:** escala tipográfica (`A-`, `%`, `A+`, `Restablecer 100%`), switch en vivo para activar/desactivar **Modo Técnico (`--tecnico`)** sin reiniciar, y acceso a la guía de atajos (`F1`).
  3. **Persistencia JSON:** estado actual y botones manuales para **Guardar (`Ctrl+S`)** y **Recargar (`Ctrl+R`)** `data/bakery_data.json`.

### C. Corrección de Layouts y Anchos de Formularios
* Ajustados los anchos de cajas de texto, campos numéricos y combos (`SetNextItemWidth` / `campoTextoAntes` / `campoComboAntes`) en todas las pestañas para evitar valores o etiquetas recortadas:
  * **POS (Pestaña 1):** `##UnidsPOS` ampliado a `6.2f * em`, fallback de búsqueda en mayúsculas corregido a `buscarProductoVendible()`, precios y ordenamiento usando `getPrecioVenta()`, y ficha técnica con `Costo Produccion`, `Precio de Venta` y `Margen Unitario`.
  * **Catálogo (Pestaña 2):** tabla alineada `##GridDatosEconomicos` con `Costo Prod. ($)`, `Precio Venta ($)`, `Stock Inicial`, `Stock Min.` y margen unitario estimado en vivo.
  * **Cocina (Pestaña 3):** campos `Codigo` (`9.0f * em`), `Lote (kg)` (`9.8f * em`) y salto responsivo de botones.
  * **Lotes y Perecederos (Pestaña 4):** ensanchados `Etapa`, `Responsable`, `Codigo`, `Nombre`, `Cant.` y `Costo($)`.
  * **Inventario y Movimientos (Pestaña 5):** combos `Tipo` ampliados a `12.5f * em`, `Buscar` a `12.0f * em`, `Codigo` a `9.0f * em` y `Concepto` a `15.0f * em`.
  * **Planificación y Benchmark (Pestañas 6 y 7):** `Criterio` (`14.5f * em`), `Metodo` (`13.0f * em`), `Horno` (`13.5f * em`), `Prio.` (`9.5f * em`), `Dur.(m)` (`9.2f * em`), y uso de `obtenerProductosVendibles()` en el formulario de nueva orden.

---

## 3. Regla Obligatoria de Sub-Recetas e Invariante del Árbol N-ario (`include/receta.hpp`, `src/receta.cpp`)

* Agregado `enum class TipoElementoReceta { PRODUCTO_FINAL = 0, SUB_RECETA = 1, MATERIA_PRIMA = 2 }` en `ElementoReceta` con inferencia automática por prefijo (`SUB-`, `PAN-`, `MP-`) y constructor explícito.
* En `Receta::agregarElemento(NodoReceta* padre, const ElementoReceta& elemento)` (ahora retorna `bool`):
  * **Si `padre == raiz`:** solo acepta nodos de tipo `TipoElementoReceta::SUB_RECETA`. Rechaza cualquier materia prima directa bajo la raíz.
  * **Si `padre != raiz`:** solo acepta hijos si el padre es `SUB_RECETA` y el nuevo elemento no es `PRODUCTO_FINAL`.
* Nuevo método `Receta::validarJerarquia() const`: verifica raíz válida, existencia de al menos una sub-receta hija y al menos una materia prima por cada sub-receta.
* Actualizados los 3 productos precargados en `SistemaPanaderia::cargarDatosPorDefecto()` (`src/SistemaPanaderia.cpp`) para tener **100% sub-recetas bajo la raíz**:
  * `PAN-JAM-001` $\rightarrow$ `SUB-REL-001` + `SUB-MAS-JAM`
  * `PAN-CAN-001` $\rightarrow$ `SUB-PRE-001` + `SUB-MAS-CAN`
  * `PAN-CAM-001` $\rightarrow$ `SUB-MMA-001` + `SUB-MAS-CAM`
* **Compatibilidad con `data/bakery_data.json` existente:** `SistemaPanaderia::cargarDatosJSON()` detecta recetas antiguas con ingredientes directos bajo la raíz y los migra automáticamente bajo una sub-receta `SUB-MAS-BASE`.
* Actualizado el constructor de recetas del CLI (`src/main.cpp`) al flujo Bottom-Up con sub-recetas obligatorias.

---

## 4. Estado de las 5 Correcciones Críticas del Proyecto

| # | Corrección | Estado | Detalle de Implementación |
|---|---|---|---|
| **1** | **FEFO cierra ciclo con stock y Kardex** | **Resuelto** | Integrado desde `fix/reparacion-gestion-perecederos-fefo`: `SistemaPanaderia::despacharProximoAVencer()` descuenta el `stockActual` en el catálogo (`HashMap`), registra `TipoMovimiento::EGRESO_PRODUCCION` en `KardexInventario` (`AVLTree`) y retira el insumo si su stock queda en 0 sin receta asociada. |
| **2** | **Alineación documental (`.docx` vs Repo/README)** | **Parcial (README listo / `.docx` pendiente)** | `README.md` actualizado y designado explícitamente como **fuente de verdad técnica**. El archivo binario `Documento Técnico Bakery System.docx` está ignorado por Git (`.gitignore`) y debe actualizarse manualmente en LibreOffice/Word usando la checklist inferior. |
| **3** | **`esPerecedero` conectado** | **Resuelto** | `ProductoPanaderia` expone `getEsPerecedero()` / `setEsPerecedero()`; se serializa en JSON; `registrarPerecedero()` marca `esPerecedero = true` en insumos `MP-*` y `obtenerProductosVendibles()` / `buscarProductoVendible()` los ocultan del POS y Cocina. |
| **4** | **Separación `costoUnitario` vs `precioVenta`** | **Resuelto** | `ProductoPanaderia` mantiene `costoUnitario` (costo de producción/compra) y agrega `precioVenta` (precio de venta en POS) + `getMargenUnitario()`. Constructor compatible mediante parámetro opcional `costoProd = -1.0`. JSON legacy hereda `costoUnitario` si falta `precioVenta`. |
| **5** | **Validación de `struct fecha` en dominio y CLI** | **Resuelto** | `fecha` incorpora `esBisiesto()`, `diasEnMes()`, `esValida()` y `crear()`. Constructores de `ProductoPanaderia` y `LoteProduccion` lanzan `std::invalid_argument` ante fechas imposibles; `LoteProduccion::registrarEvento()`, `KardexInventario::registrarMovimiento()`, `GestionPerecederos::registrarPerecedero()`, `SistemaPanaderia::registrarVentaPOS()`, `registrarPerecedero()`, `leerFechaJSON()` y `main.cpp::leerFecha()` rechazan fechas inválidas. |

### Checklist rápido para actualizar `Documento Técnico Bakery System.docx` antes de entregar
Si desean sincronizar el `.docx` con el estado real del repo, revisa estos puntos en el documento:
1. Indicar que la interfaz principal es la **GUI en Dear ImGui (`bin/gui`)** con 6 módulos operativos + Configuración (Engranaje) + Pestaña 7 Benchmark en `--tecnico`, y que el CLI (`bin/cli`) es opcional.
2. Corregir los comandos del `Makefile`: `make` / `make run` (`bin/gui`), `make run-tech` (`bin/gui --tecnico`), `make test` (`bin/test`), `make cli` (`bin/cli`), y la bandera `-O2` (no `-02`).
3. Documentar el **flujo Bottom-Up de recetas** y el invariante de **sub-recetas obligatorias bajo la raíz** (`TipoElementoReceta`, `Receta::validarJerarquia()`).
4. Documentar la **persistencia JSON** (`data/bakery_data.json`), la separación `costoUnitario` / `precioVenta`, la validación de calendario en `fecha`, y el **cierre FEFO $\rightarrow$ HashMap $\rightarrow$ Kardex AVL**.

---

## 5. Verificaciones Ejecutadas

- **Compilación limpia (`make clean && make all bin/cli && make test`):**
  - Compilados `bin/gui`, `bin/cli` y `bin/test` con `-std=c++17 -Wall -Wextra -O2` con **0 errores y 0 warnings**.
- **Suite de pruebas (`./bin/test`):**
  - Pasaron los **9 bloques de aserciones**, incluyendo las nuevas pruebas para:
    - Rechazo de `MATERIA_PRIMA` directa bajo raíz y `Receta::validarJerarquia()`.
    - Ciclo FEFO completo (`registrarPerecedero` $\rightarrow$ `despacharProximoAVencer` $\rightarrow$ stock + Kardex AVL).
    - Separación `costoUnitario` / `precioVenta` / `getMargenUnitario()` y migración automática de JSON legacy.
    - Validación de calendario real en `fecha`, excepciones en `ProductoPanaderia`/`LoteProduccion` y rechazo en `KardexInventario`, `GestionPerecederos` y `SistemaPanaderia::registrarVentaPOS`.
- **Auditoría dinámica de memoria (AddressSanitizer + LeakSanitizer + UBSan):**
  - Ejecutado `bin/test` compilado con `-fsanitize=address,undefined`: **0 fugas de memoria y 0 Undefined Behavior**.

---

## 6. Próximos Pasos Recomendados

```bash
# 1. Probar la nueva GUI (y probar también el modo técnico desde Configuración o CLI):
make run
# o:
make run-tech

# 2. Verificar la suite de pruebas y el CLI opcional si deseas:
make test
make cli

# 3. Cuando hayas revisado y validado todo visualmente, fusionar a development:
git checkout development
git merge --no-ff feature/redisenio-recetas-bottom-up-y-correcciones
```
