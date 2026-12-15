cmake_minimum_required(VERSION 3.16)
project(SimuladorSO LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Funciona con Qt 6 o Qt 5 (5.15 o mas reciente)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(SimuladorSO WIN32 src/ventana_principal.cpp src/logica_simulador.h src/widgets_visualizacion.h)

target_link_libraries(SimuladorSO PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(MSVC)
    target_compile_options(SimuladorSO PRIVATE /utf-8)
endif()
