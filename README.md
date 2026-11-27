# Bakery System — Sistema de Gestión de Producción, Inventario y Recetas Panaderas

Proyecto académico de **Programación III** — **Universidad de Los Andes (ULA)**.

**Autores:**
- **Luis Acevedo**
- **Khristopher Santiago**
- **Juan Rincón**

---

## Descripción General

**Bakery System** es un sistema en **C++17** diseñado para gestionar las operaciones integrales de una panadería artesanal e industrial utilizando estructuras de datos y algoritmos de la biblioteca **DeSiGNAR** (ULA) en modo *header-only*.

A partir de la **Semana 4 (Fase 4)**, el sistema adopta un **enfoque exclusivo en la Interfaz Gráfica de Escritorio (GUI)** construida con **Dear ImGui** (6 pestañas integradas sobre **SDL2/Win32 + OpenGL3**), dejando la antigua interfaz de consola (**CLI**, `make run`) formalmente **descontinuada (legado)** para los nuevos módulos de planificación y benchmarking.

### Funcionalidades Principales (6 Pestañas en GUI)
1. **Punto de Venta (POS) en $O(1)$:** Catálogo paginado, búsqueda instantánea por código `SKU` mediante Tabla Hash, validación de stock y descuento automático sincronizado con el Kardex AVL.
2. **Catálogo y Constructor de Recetas:** Alta con validación temprana de `SKU` duplicado, baja en $O(1)$ y editor visual de recetas jerárquicas (subproductos + ingredientes).
3. **Cocina y Explosión Recursiva de Recetas (DFS):** Desglose multinivel (`MTreeNode`) ajustado por factor de rendimiento/merma, registro de egresos en Kardex AVL y creación automática de lotes con persistencia JSON.
4. **Trazabilidad de Lotes (`SLList`) y Perecederos (`Min-Heap` FEFO):** Bitácora cronológica por lote y despacho prioritario de insumos próximos a vencer (*First Expired, First Out*).
5. **Kardex de Inventario (`AVLTree`):** Registro histórico auto-balanceado con consultas por rango de fechas en recorrido *in-order* acotado $O(\log n + k)$ y verificación de balanceo AVL.
6. **Planificación Diaria y Benchmark Comparativo (`DynArray` + Ordenamiento):** Reordenamiento interactivo de órdenes de cocina por *Hora de Entrega*, *Tiempo de Proceso* o *Prioridad*, y motor de benchmarking empírico en microsegundos ($\mu\text{s}$) comparando `InsertionSort`, `MergeSort` y `QuickSort`.

---

## Estructuras de Datos y Algoritmos Implementados (`DeSiGNAR`)

| Módulo | Archivo(s) | Estructura / Algoritmo `DeSiGNAR` | Complejidad | Propósito |
| :--- | :--- | :--- | :--- | :--- |
| **POS, Catálogo y Nombres SKU** | `SistemaPanaderia.hpp` / `.cpp` | `Designar::HashMap` (`SeparateChainingHashTable`) + `hashSKU` (FNV-1a 64 bits) | $O(1)$ promedio | Indexación y búsqueda instantánea de productos, recetas y nombres descriptivos por `SKU`. |
| **Árbol de Recetas y DFS** | `receta.hpp` / `.cpp` | `Designar::MTreeNode<ElementoReceta>` | $O(n)$ por receta | Modelado multinivel de ingredientes/sub-recetas y explosión recursiva (`calcularMateriasPrimas`). |
| **Trazabilidad de Lotes** | `LoteProduccion.hpp` / `.cpp` | `Designar::SLList<EventoTrazabilidad>` | $O(1)$ inserción | Bitácora cronológica de eventos de producción por lote. |
| **Insumos Perecederos (FEFO)** | `GestionPerecederos.hpp` / `.cpp` | `Designar::DynHeap` (Min-Heap) | $O(1)$ consulta / $O(\log n)$ extracción | Priorización automática de insumos próximos a vencer. |
| **Kardex Histórico** | `KardexInventario.hpp` / `.cpp` | `Designar::AVLTree<MovimientoKardex>` | $O(\log n)$ inserción / $O(\log n + k)$ rango | Registro balanceado de entradas, egresos, ventas POS y ajustes con consulta por fechas. |
| **Planificación y Benchmark** | `TareaProduccion.hpp`, `CriteriosOrdenamiento.hpp`, `OrdenamientoProduccion.hpp`, `BenchmarkOrdenamiento.hpp` / `.cpp` | `Designar::DynArray<TareaProduccion>`, `insertion_sort`, `merge_sort`, `quicksort`, `clock_t` | $O(n)$–$O(n^2)$ / $O(n \log n)$ | Planificación diaria de cocina por criterios dinámicos y comparación empírica en $\mu\text{s}$. |

---

## Modos de Ejecución (`Makefile`)

El objetivo principal por defecto (`make` o `make gui`) compila y ejecuta la interfaz gráfica de escritorio:

| Comando | Ejecutable generado | Descripción | ¿Requiere librerías gráficas? |
| :--- | :--- | :--- | :--- |
| `make` / `make gui` | `bin/bakery_gui` | **Objetivo Principal — Interfaz Gráfica (GUI):** Ventana nativa con **Dear ImGui** (6 pestañas: POS, Catálogo/Recetas, Cocina DFS, Lotes/FEFO, Kardex AVL y Planificación/Benchmark). En Windows enlaza estáticamente sin consola (`-mwindows`). | **Linux/WSL/macOS:** SDL2 + OpenGL<br>**Windows nativo:** Ninguna (usa Win32 + OpenGL nativos) |
| `make test` | `bin/test_system` | **Pruebas Automatizadas:** Suite unitaria e integral de 11 bloques que valida todas las estructuras, persistencia JSON, ordenamientos y benchmarks. | **No** (solo `g++` y `make`) |
| `make run` | `bin/bakery_system` | **CLI Legado (Descontinuado):** Antigua interfaz de consola mantenida únicamente como referencia histórica (no recibe nuevos módulos desde la Semana 4). | **No** (solo `g++` y `make`) |
| `make clean` | — | Elimina los archivos compilados en `build/` y `bin/`. | — |

---

## Requisitos e Instrucciones por Sistema Operativo

Clona el repositorio y entra en la carpeta del proyecto antes de ejecutar cualquiera de los pasos:

```bash
git clone <URL_DEL_REPOSITORIO>
cd bakery-system
```

---

### 1. Linux (Ubuntu / Debian / Linux Mint / Fedora)

- **Para la interfaz gráfica (`make` / `make gui`):** necesitas el compilador `g++` (C++17), `make` y los encabezados de desarrollo de **SDL2** y **OpenGL**.
- **Para pruebas (`make test`):** solo necesitas `g++` y `make`.

**Ubuntu / Debian / Mint:**
```bash
sudo apt update
sudo apt install -y build-essential libsdl2-dev libgl1-mesa-dev
```

**Fedora:**
```bash
sudo dnf install -y gcc-c++ make SDL2-devel mesa-libGL-devel
```

**Ejecución:**
```bash
make gui    # Compila y abre la interfaz gráfica de escritorio (Dear ImGui)
make test   # Suite de pruebas automatizadas (11 bloques)
```

---

### 2. Windows con WSL / WSL2 (Windows Subsystem for Linux)

> **Importante para usuarios de WSL:**
> Aunque WSL se ejecute dentro de Windows, **para el compilador y el `Makefile`, WSL es un entorno Linux completo** (`uname -s` devuelve `Linux`, no `Windows_NT`). Por lo tanto, dentro de la terminal de WSL el proyecto utiliza el flujo de Linux (no el de Windows nativo).

1. **Para abrir la interfaz gráfica (`make gui`) desde WSL:**
   Como WSL compila con la configuración de Linux, instala `libsdl2-dev` dentro de WSL una sola vez:
   ```bash
   sudo apt update
   sudo apt install -y build-essential libsdl2-dev libgl1-mesa-dev
   make gui
   ```
   - **Windows 11 (y Windows 10 actualizado con WSL2):** Gracias a **WSLg**, la ventana gráfica de Linux se abrirá directamente en tu escritorio de Windows sin configurar nada extra.
   - **Si aparece el error `Could not initialize SDL: No available video device`:** Actualiza WSL ejecutando `wsl --update` en PowerShell como administrador o compila de forma nativa en Windows (ver sección 3).

2. **Para ejecutar la suite de pruebas (`make test`):**
   ```bash
   make test
   ```

---

### 3. Windows Nativo (PowerShell / CMD con MinGW-w64 o MSYS2 — sin WSL)

En Windows nativo (`OS=Windows_NT`), el `Makefile` detecta el sistema automáticamente y compila `make gui` usando el backend **Win32 + OpenGL (`imgui_impl_win32`)** con enlace estático y sin ventana de consola (`-static -static-libgcc -static-libstdc++ -mwindows`).

- **Ventaja:** **Cero instalaciones adicionales**. No necesitas descargar SDL2, DLLs ni paquetes externos; únicamente necesitas un compilador `g++` (MinGW-w64 / MSYS2) y `make` en tu `PATH`.
- **Requisitos:** MinGW-w64 (por ejemplo vía [MSYS2](https://www.msys2.org/) instalando `mingw-w64-x86_64-gcc` y `make`, o WinLibs).

**Ejecución desde PowerShell, CMD o terminal MSYS2:**
```powershell
make gui    # Interfaz gráfica nativa Win32 (enlace estático, sin consola)
make test   # Suite de pruebas automatizadas
```

> **Nota:** Si tu distribución de MinGW trae el ejecutable con el nombre `mingw32-make` en lugar de `make`, ejecuta `mingw32-make gui` o `mingw32-make test`.

---

### 4. macOS

**Requisitos:**
1. Herramientas de línea de comandos de Xcode (`clang++`/`g++` y `make`):
   ```bash
   xcode-select --install
   ```
2. Para la **interfaz gráfica (`make gui`)**, instala **SDL2** mediante [Homebrew](https://brew.sh/):
   ```bash
   brew install sdl2
   ```

**Ejecución:**
```bash
make gui    # Interfaz gráfica de escritorio (Dear ImGui)
make test   # Suite de pruebas automatizadas
```

---

## Catálogo Precargado y Persistencia JSON

La aplicación sincroniza automáticamente su estado con `data/bakery_data.json` (y en ausencia del archivo inicializa con 3 productos y sus árboles de receta multinivel):

| SKU | Producto | Estructura de Receta |
| :--- | :--- | :--- |
| `PAN-JAM-001` | Pan de Jamón Tradicional | Masa Base Enriquecida + Relleno Tradicional y Barniz |
| `PAN-CAN-001` | Pan Canilla Venezolano | Prefermento (Esponja) + Masa Principal |
| `PAN-CAM-001` | Pan Campesino Masa Madre | Masa Madre Activa (Levain) + Masa Rústica |

---

## Estructura del Proyecto

```text
bakery-system/
├── include/                        # Archivos de cabecera (.hpp)
│   ├── ProductoPanaderia.hpp       # Entidad de producto (SKU, precios, masa, alérgenos)
│   ├── receta.hpp                  # Árbol N-ario MTreeNode y explosión DFS de insumos
│   ├── LoteProduccion.hpp          # Lista enlazada SLList de trazabilidad por lote
│   ├── GestionPerecederos.hpp      # Min-Heap DynHeap con política FEFO
│   ├── MovimientoKardex.hpp        # Modelo de movimientos para el Kardex
│   ├── KardexInventario.hpp        # Árbol AVL de movimientos indexado por fecha
│   ├── SistemaPanaderia.hpp        # Núcleo unificado (HashMap FNV-1a, POS, JSON)
│   ├── TareaProduccion.hpp         # Entidad de tarea diaria de cocina
│   ├── CriteriosOrdenamiento.hpp   # Enums y functores dinámicos de comparación
│   ├── OrdenamientoProduccion.hpp  # Fachada sobre InsertionSort, MergeSort y QuickSort
│   └── BenchmarkOrdenamiento.hpp   # Motor estadístico de benchmarking en microsegundos
├── src/                            # Implementación (.cpp) y puntos de entrada
│   ├── ProductoPanaderia.cpp
│   ├── receta.cpp
│   ├── LoteProduccion.cpp
│   ├── GestionPerecederos.cpp
│   ├── KardexInventario.cpp
│   ├── SistemaPanaderia.cpp
│   ├── BenchmarkOrdenamiento.cpp
│   ├── gui.cpp                     # Punto de entrada principal GUI Dear ImGui (make gui)
│   ├── test.cpp                    # Suite de pruebas automatizadas (make test)
│   └── main.cpp                    # Punto de entrada CLI legado (make run)
├── data/                           # Persistencia JSON en tiempo de ejecución
├── docs/                           # Informes técnicos y documentación por fase
├── DESIGNAR/                       # Biblioteca de estructuras de datos ULA (header-only)
├── IMGUI/                          # Dear ImGui v1.91.8 + backends OpenGL3 / SDL2 / Win32
├── Makefile                        # Compilación multiplataforma (GUI principal, Tests, CLI legado)
├── build/                          # Archivos objeto generados (ignorado por Git)
└── bin/                            # Ejecutables compilados (ignorado por Git)
```
