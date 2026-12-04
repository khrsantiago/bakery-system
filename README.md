# Bakery System — Sistema de Gestión de Producción, Inventario y Recetas Panaderas

Proyecto de **Programación III** — **Universidad de Los Andes (ULA)**.

**Autores:**
- **Luis Acevedo**
- **Khristopher Santiago**
- **Juan Rincón**

---

## Descripción General

**Bakery System** es una aplicación de escritorio escrita en **C++17** para la gestión integral de una panadería artesanal e industrial, construida sobre estructuras de datos y algoritmos de la biblioteca **DeSiGNAR** (ULA) en modo *header-only*.

El sistema integra una **Interfaz Gráfica de Escritorio (GUI)** desarrollada con **Dear ImGui v1.91.8** (6 módulos operativos en modo estándar sobre **SDL2/Win32 + OpenGL3**, más una pestaña de evaluación técnica al iniciar con `--tecnico`), persistencia automática en formato JSON, una suite independiente de pruebas unitarias e integrales automatizadas (`assert`) y un modo opcional de línea de comandos (CLI).

---

## Guía Rápida de Ejecución y Evaluación

Desde la raíz del repositorio, ejecuta cualquiera de los comandos estándar del `Makefile`:

```bash
make clean     # Limpia compilaciones previas (opcional)
make run       # Compila y abre la interfaz gráfica en modo usuario final (bin/gui)
make run-tech  # Compila y abre la GUI en modo técnico (./bin/gui --tecnico)
make test      # Compila y ejecuta la suite de pruebas unitarias (bin/test)
make cli       # Opcional: compila y ejecuta la versión de consola (bin/cli)
```

- **`make`** (sin argumentos) compila el ejecutable gráfico principal `bin/gui` con `-std=c++17 -Wall -Wextra -O2`.
- **`make run`** (`./bin/gui`) inicia la aplicación en **modo usuario final**: muestra 6 módulos operativos orientados al personal de panadería, iconos de ayuda `?` con explicaciones prácticas de uso y ordenamiento automático en *Planificación* usando el algoritmo predeterminado (`ALGORITMO_PLANIFICACION_DEFECTO`).
- **`make run-tech`** (`./bin/gui --tecnico`) activa el **modo técnico**: revela las estructuras `DeSiGNAR` y complejidades asintóticas en los tooltips `?`, habilita el selector de algoritmo en *Planificación* y añade la **Pestaña 7: Benchmark de Algoritmos** (métricas presentadas en milisegundos `ms`).
- **`make test`** compila y ejecuta la suite completa de 9 bloques de verificación en terminal (`bin/test`), sin depender de SDL2 ni librerías gráficas.
- **`make cli`** es la regla secundaria opcional para acceder al menú clásico de consola (`bin/cli`), también libre de dependencias gráficas.

---

## Funcionalidades Principales (GUI)

1. **Punto de Venta (POS):** Catálogo paginado, búsqueda instantánea por código `SKU` en $O(1)$ mediante Tabla Hash (`HashMap`) o filtrado por nombre, validación de existencias y cobro directo sincronizado con el Kardex AVL.
2. **Catálogo de Productos y Constructor de Recetas:** Alta y baja en $O(1)$ con validación temprana de códigos `SKU` duplicados, verificación de fechas reales/rangos numéricos y editor visual de recetas jerárquicas multinivel (`MTreeNode`).
3. **Cocina y Explosión Recursiva de Recetas (DFS):** Desglose multinivel ajustado por factor de rendimiento y merma, generación automática de egresos en el Kardex AVL y creación de lotes de producción con trazabilidad.
4. **Trazabilidad de Lotes (`SLList`) y Perecederos (`Min-Heap` FEFO):** Bitácora cronológica de etapas por lote y despacho prioritario de materias primas próximas a vencer (*First Expired, First Out*).
5. **Kardex de Inventario (`AVLTree`):** Registro histórico auto-balanceado con consultas por rango de fechas mediante recorrido *in-order* acotado $O(\log n + k)$, filtros por tipo/texto y verificación en tiempo real del invariante de balanceo AVL.
6. **Planificación de Producción (`DynArray` + Ordenamiento):** Organización diaria de órdenes de horneado por *Hora de Entrega*, *Tiempo de Proceso* o *Prioridad*, tanto desde el selector como haciendo clic directamente en las cabeceras ordenables de la tabla (`ENTREGA`, `PROCESO`, `PRIORIDAD`). En modo normal utiliza el algoritmo interno predeterminado (`ALGORITMO_PLANIFICACION_DEFECTO`).
7. **Benchmark de Algoritmos (solo con `--tecnico` / `make run-tech`):** Pestaña independiente para comparar empíricamente `InsertionSort`, `MergeSort` y `QuickSort` en tiempos promedio, mínimo y máximo mostrados en **milisegundos (`ms`)**.

---

## Accesibilidad y Atajos de Teclado (GUI)

La interfaz puede operarse íntegramente desde el teclado:

| Atajo | Acción |
| :--- | :--- |
| `Tab` / `Shift + Tab` | Mover el foco entre campos, botones, sliders e iconos de ayuda (`?`) |
| `Flechas` / `Espacio` / `Enter` | Desplazarse, abrir listas desplegables y activar botones o formularios |
| `Izq` / `Der` / `Inicio` / `Fin` | Ajustar sliders (mantener `Shift` para pasos amplios) |
| `Ctrl + 1 .. 6` (`Ctrl + 1 .. 7` en `--tecnico`) | Cambiar directamente entre módulos |
| `Ctrl + F` | Enfocar el buscador rápido en **Punto de Venta (POS)** |
| `RePag` / `AvPag` | Cambiar de página en el catálogo de **Punto de Venta (POS)** |
| `Ctrl + S` / `Ctrl + R` | Guardar o recargar el archivo JSON de datos |
| `Ctrl + '+'` / `'-'` / `'0'` | Aumentar, reducir o restablecer el tamaño de texto |
| `F1` / `Esc` | Abrir o cerrar la guía modal de atajos dentro de la aplicación |

---

## Estructuras de Datos y Algoritmos (`DeSiGNAR`)

| Módulo | Archivo(s) | Estructura / Algoritmo `DeSiGNAR` | Complejidad | Propósito |
| :--- | :--- | :--- | :--- | :--- |
| **POS, Catálogo y Nombres SKU** | `SistemaPanaderia.hpp` / `.cpp` | `Designar::HashMap` (`SeparateChainingHashTable`) + `hashSKU` (FNV-1a 64 bits) | $O(1)$ promedio | Indexación, búsqueda, registro y eliminación instantánea por `SKU`. |
| **Árbol de Recetas y DFS** | `receta.hpp` / `.cpp` | `Designar::MTreeNode<ElementoReceta>` | $O(n)$ por receta | Modelado multinivel de sub-recetas/ingredientes y explosión recursiva (`calcularMateriasPrimas`). |
| **Trazabilidad de Lotes** | `LoteProduccion.hpp` / `.cpp` | `Designar::SLList<EventoTrazabilidad>` | $O(1)$ inserción | Bitácora cronológica secuencial (*append-only*) de etapas por lote. |
| **Insumos Perecederos (FEFO)** | `GestionPerecederos.hpp` / `.cpp` | `Designar::DynHeap` (Min-Heap) | $O(1)$ consulta / $O(\log n)$ extracción | Priorización automática de insumos según fecha de vencimiento más temprana. |
| **Kardex Histórico** | `KardexInventario.hpp` / `.cpp` | `Designar::AVLTree<MovimientoKardex>` | $O(\log n)$ inserción / $O(\log n + k)$ rango | Registro balanceado de entradas, egresos, ventas POS y ajustes por rango de fechas. |
| **Planificación y Benchmark** | `TareaProduccion.hpp`, `CriteriosOrdenamiento.hpp`, `OrdenamientoProduccion.hpp`, `BenchmarkOrdenamiento.hpp` / `.cpp` | `Designar::DynArray<TareaProduccion>`, `insertion_sort`, `merge_sort`, `quicksort`, `clock_t` | $O(n)$–$O(n^2)$ / $O(n \log n)$ | Planificación de cocina por criterios de negocio y medición comparativa (motor interno en $\mu\text{s}$, presentado en `ms` en la GUI `--tecnico`). |

---

## Objetivos del `Makefile`

| Comando | Ejecutable | Descripción | ¿Requiere librerías gráficas? |
| :--- | :--- | :--- | :--- |
| `make` | `bin/gui` | Compila la interfaz gráfica de escritorio (Dear ImGui) por defecto. | **Linux/WSL/macOS:** SDL2 + OpenGL<br>**Windows nativo:** Ninguna (Win32 + OpenGL nativos) |
| `make run` | `bin/gui` | Compila y ejecuta la **interfaz gráfica en modo usuario final** (alias `make gui`). | Igual que `make` |
| `make run-tech` | `bin/gui --tecnico` | Compila y ejecuta la interfaz gráfica con **modo técnico y pestaña Benchmark** habilitados. | Igual que `make` |
| `make test` | `bin/test` | Compila y ejecuta la **suite de pruebas unitarias** e integrales (`assert`). | **No** (solo `g++` y `make`) |
| `make cli` | `bin/cli` | Regla secundaria opcional para compilar y ejecutar la versión de consola. | **No** (solo `g++` y `make`) |
| `make clean` | — | Elimina los artefactos compilados en `build/` y `bin/`. | — |

---

## Requisitos e Instrucciones por Sistema Operativo

Clona el repositorio y accede al directorio del proyecto antes de ejecutar los comandos:

```bash
git clone <URL_DEL_REPOSITORIO>
cd bakery-system
```

### 1. Linux (Ubuntu / Debian / Linux Mint / Fedora)

- **Para la interfaz gráfica (`make run`):** compilador `g++` (C++17), `make` y cabeceras de desarrollo de **SDL2** y **OpenGL**.
- **Para pruebas (`make test`) o consola (`make cli`):** únicamente `g++` y `make`.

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
make run    # Compila y abre la interfaz gráfica de escritorio (Dear ImGui)
make test   # Ejecuta la suite de pruebas automatizadas en terminal
```

### 2. Windows con WSL / WSL2 (Windows Subsystem for Linux)

> **Nota para WSL:** Dentro de WSL el compilador y el `Makefile` operan como un entorno Linux completo (`uname -s` devuelve `Linux`).

1. Instala las dependencias de desarrollo en la terminal de WSL y ejecuta `make run`:
   ```bash
   sudo apt update
   sudo apt install -y build-essential libsdl2-dev libgl1-mesa-dev
   make run
   ```
   - En **Windows 11** (y **Windows 10** con **WSLg**), la ventana gráfica se abrirá directamente en tu escritorio.
   - Si aparece `Could not initialize SDL: No available video device`, actualiza WSL ejecutando `wsl --update` en PowerShell como administrador o compila de forma nativa en Windows.
2. Para ejecutar las pruebas unitarias o la versión de consola:
   ```bash
   make test
   make cli
   ```

### 3. Windows Nativo (PowerShell / CMD con MinGW-w64 o MSYS2)

En Windows nativo (`OS=Windows_NT`), el `Makefile` selecciona automáticamente el backend **Win32 + OpenGL (`imgui_impl_win32`)** con enlace estático y sin ventana de consola (`-static -static-libgcc -static-libstdc++ -mwindows`).

- **Requisitos:** `g++` (MinGW-w64 / MSYS2) y `make` en el `PATH` (sin necesidad de instalar SDL2 ni DLLs externas).

```powershell
make run    # Compila y abre la interfaz gráfica nativa Win32
make test   # Ejecuta la suite de pruebas unitarias
make cli    # Opcional: ejecuta la versión de consola
```

> Si tu instalación de MinGW utiliza el nombre `mingw32-make`, sustituye `make` por `mingw32-make` (ej. `mingw32-make run`).

### 4. macOS

1. Instala las herramientas de Xcode y **SDL2** con Homebrew:
   ```bash
   xcode-select --install
   brew install sdl2
   ```
2. Ejecuta:
   ```bash
   make run    # Interfaz gráfica de escritorio (Dear ImGui)
   make test   # Suite de pruebas unitarias
   ```

---

## Pruebas Automatizadas y Auditoría de Memoria

La suite de terminal (`make test` $\rightarrow$ `bin/test`) valida mediante aserciones `assert`:
1. Ordenamiento de `TareaProduccion` bajo los 3 criterios de negocio (`HORA_ENTREGA`, `TIEMPO_PROCESO`, `PRIORIDAD`) con `InsertionSort`, `MergeSort` y `QuickSort`.
2. Inserción, búsqueda y eliminación en tiempo constante $O(1)$ en el Punto de Venta (`HashMap`).
3. Explosión recursiva DFS de recetas multinivel en `MTreeNode` con escalado y ajuste de mermas.
4. Inserción y recorrido cronológico en `SLList` para trazabilidad de lotes.
5. Priorización y extracción FEFO del mínimo en `DynHeap` (Min-Heap).
6. Balanceo (`verify()`) y consultas por rango de fechas en `AVLTree` (Kardex).
7. Persistencia completa y recarga de estado en formato JSON.
8. Motor de benchmark empírico (`n` $\in \{20, 50, 100, 500, 1000\}$ en 4 escenarios).
9. Auditoría de destructores (`~Receta()`, `~SistemaPanaderia()`, `~LoteProduccion()`, `~GestionPerecederos()`), propiedad RAII y casos borde (`nullptr`, stock en cero y entradas inválidas).

Para reproducir la verificación dinámica de memoria (*Zero Memory Leaks* y cero *Undefined Behavior*) con **AddressSanitizer + LeakSanitizer + UBSan**:

```bash
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -Iinclude -isystem DESIGNAR/include \
  src/test.cpp src/ProductoPanaderia.cpp src/receta.cpp src/LoteProduccion.cpp \
  src/GestionPerecederos.cpp src/KardexInventario.cpp src/SistemaPanaderia.cpp \
  src/BenchmarkOrdenamiento.cpp -o /tmp/bakery_test_asan && /tmp/bakery_test_asan && rm -f /tmp/bakery_test_asan
```

---

## Catálogo Precargado y Persistencia JSON

La aplicación sincroniza su estado automáticamente con `data/bakery_data.json`. Si el archivo no existe, inicializa con 3 productos base y sus árboles de receta multinivel:

| SKU | Producto | Estructura de Receta |
| :--- | :--- | :--- |
| `PAN-JAM-001` | Pan de Jamón Tradicional | Masa Base Enriquecida + Relleno Tradicional |
| `PAN-CAN-001` | Pan Canilla Venezolano | Prefermento (Esponja) + Masa Principal |
| `PAN-CAM-001` | Pan Campesino Masa Madre | Masa Madre Activa + Masa Rústica |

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
│   ├── SistemaPanaderia.hpp        # Núcleo unificado (HashMap FNV-1a, POS, RAII, JSON)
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
│   ├── gui.cpp                     # Punto de entrada principal GUI Dear ImGui (make run)
│   ├── test.cpp                    # Suite de pruebas automatizadas (make test)
│   └── main.cpp                    # Punto de entrada CLI opcional (make cli)
├── data/                           # Persistencia JSON en tiempo de ejecución
├── docs/                           # Informes técnicos y documentación de respaldo
├── Documento Técnico Bakery System.docx # Documento Técnico de Diseño de Software (SDD)
├── DESIGNAR/                       # Biblioteca de estructuras de datos ULA (header-only)
├── IMGUI/                          # Dear ImGui v1.91.8 + backends OpenGL3 / SDL2 / Win32
├── Makefile                        # Compilación multiplataforma (GUI principal, Tests, CLI)
├── build/                          # Archivos objeto generados (ignorado por Git)
└── bin/                            # Ejecutables compilados (ignorado por Git)
```
