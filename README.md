# Proyecto_Final_SO
Repositorio para agregar avances del proyecto final de Sistemas Operativos, equipo 13.

## Simulador de Sistemas Operativos

Aplicación de escritorio en **C++17 y Qt Widgets** que simula la **administración de memoria con particiones dinámicas** (Primer Ajuste y Mejor Ajuste) junto con la **planificación de procesos Round Robin**, mostrando todo en tiempo real.

![Captura del simulador](docs/captura.png)

### Cómo funciona

En cada ciclo de la simulación:

1. Se intenta ingresar a memoria el proceso en espera (tamaño y quantum aleatorios). Si no cabe en ningún hueco, espera al siguiente ciclo.
2. El hueco se elige según el algoritmo seleccionado:
   - **Primer ajuste (First Fit):** el primer hueco donde cabe.
   - **Mejor ajuste (Best Fit):** el hueco más pequeño donde cabe.
3. Round Robin atiende al proceso al frente de la cola durante un quantum.
4. Si el proceso termina, libera su memoria y se unen los huecos contiguos.

### Características

- Memoria de 1 MB, 4 MB u 8 MB.
- Tamaño máximo de proceso, quantum del sistema y quantum máximo de proceso configurables.
- Velocidad de llegada de procesos: lenta (5 s), media (3 s) o rápida (1.5 s).
- Barra de memoria con colores (procesos y huecos libres), cola Round Robin y proceso en ejecución.
- Registro de eventos por ciclo; al seleccionar un ciclo (o buscarlo por número) se muestran sus detalles con un zoom de la memoria antes y después del cambio.
- **Memoria ampliada:** ventana con los datos de cada bloque (dirección, tamaño, porcentaje y quantum restante). Se abre con el botón o con doble clic sobre la barra.
- **Registro del ajuste:** ciclos con 3 o más huecos en los que el proceso cabía en al menos 3 de ellos. Se muestra al presionar el botón y al detener la simulación.
- **Estadísticas:** al detener la simulación (o al abrir el registro del ajuste) se muestra, debajo del registro, el uso y la fragmentación externa de la memoria, los procesos que tuvieron que esperar por falta de espacio y los tiempos promedio de espera en cola y de retorno.

### Compilación

Requisitos: compilador con C++17, CMake 3.16 o superior y Qt 6 (o Qt 5.15+) con el módulo Widgets.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/SimuladorSO
```

Si CMake no encuentra Qt, indique su ubicación, por ejemplo en Windows:
`-DCMAKE_PREFIX_PATH=C:/Qt/<versión>/mingw_64`.

También se puede abrir `CMakeLists.txt` (o `SimuladorSO.pro`, con qmake) directamente en **Qt Creator**.

### Estructura del proyecto

```
.
├── CMakeLists.txt
├── SimuladorSO.pro
├── docs/
│   └── captura.png
└── src/
    ├── ventana_principal.cpp     # ventana principal, estilos (QSS) y punto de entrada (main)
    ├── logica_simulador.h        # lógica de la simulación (sin interfaz gráfica)
    └── widgets_visualizacion.h   # widgets de dibujo: memoria, memoria ampliada y cola
```
