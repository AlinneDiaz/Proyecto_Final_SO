#pragma once

// Logica de la simulacion (sin interfaz grafica).

#include <random>
#include <string>
#include <vector>

struct Proceso {
    int id;
    int tamano;
    int cuanto;
};

struct Bloque {
    bool libre;
    int tamano;
    Proceso proceso;
};

struct Ciclo {
    int numero = 0;

    bool entro = false;
    bool memoriaLlena = false;
    Proceso nuevo = {0, 0, 0};
    int hueco = -1;
    int sobran = 0;
    int huecosAntes = 0;
    int huecosCaben = 0;
};

class Simulador {
public:
    int algoritmo = 1;          // 1 = primer ajuste, 2 = mejor ajuste
    int memoriaTotal = 1024;
    int quantum = 4;
    int maxTamanoKB = 1024;
    int maxCuanto = 20;

    std::vector<Bloque> memoria;

    Simulador() : generador(std::random_device{}()) {}

    void iniciar(int alg, int memTotal, int q, int maxTam, int maxCu) {

        algoritmo = alg;
        memoriaTotal = memTotal;
        quantum = q;
        maxTamanoKB = maxTam;
        maxCuanto = maxCu;

        memoria.clear();

        siguienteID = 1;

        Bloque inicial;
        inicial.libre = true;
        inicial.tamano = memTotal;
        inicial.proceso = {0, memTotal, 0};
        memoria.push_back(inicial);

        siguiente = generarProceso();
    }

    const char* nombreAjuste() const {
        return (algoritmo == 1) ? "Primer ajuste" : "Mejor ajuste";
    }

    static std::string textoProceso(const Proceso& p) {
        return "[" + std::to_string(p.id) + ", "
                   + std::to_string(p.tamano) + ", "
                   + std::to_string(p.cuanto) + "]";
    }

private:
    std::mt19937 generador;
    Proceso siguiente = {0, 0, 0};
    int siguienteID = 1;

    Proceso generarProceso() {

        std::uniform_int_distribution<int> distTamano(1, maxTamanoKB);
        std::uniform_int_distribution<int> distCuanto(1, maxCuanto);

        Proceso p;

        p.id = 0;
        p.tamano = distTamano(generador);
        p.cuanto = distCuanto(generador);

        return p;
    }
};
