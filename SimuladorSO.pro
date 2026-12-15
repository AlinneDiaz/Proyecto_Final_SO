# Para abrir en Qt Creator con qmake (Qt 5.15+ o Qt 6)
QT       += widgets
CONFIG   += c++17
TARGET    = SimuladorSO
TEMPLATE  = app

SOURCES  += src/main.cpp

msvc: QMAKE_CXXFLAGS += /utf-8
