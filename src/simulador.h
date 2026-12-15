#pragma once

// Logica de la simulacion (sin interfaz grafica).

#include <algorithm>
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

    bool atendio = false;
    Proceso atendidoAntes = {0, 0, 0};
    Proceso atendidoDespues = {0, 0, 0};
    int ejecutado = 0;
    bool termino = false;
    int libera = 0;
    bool unioHuecos = false;
};

class Simulador {
public:
    int algoritmo = 1;          // 1 = primer ajuste, 2 = mejor ajuste
    int memoriaTotal = 1024;
    int quantum = 4;
    int maxTamanoKB = 1024;
    int maxCuanto = 20;

    std::vector<Bloque> memoria;
    std::vector<Proceso> colaRR;
    std::vector<Ciclo> historial;   // historial[n-1] = ciclo n

    int procesosAdmitidos = 0;
    int procesosTerminados = 0;

    Simulador() : generador(std::random_device{}()) {}

    void iniciar(int alg, int memTotal, int q, int maxTam, int maxCu) {

        algoritmo = alg;
        memoriaTotal = memTotal;
        quantum = q;
        maxTamanoKB = maxTam;
        maxCuanto = maxCu;

        memoria.clear();
        colaRR.clear();
        historial.clear();

        siguienteID = 1;
        procesosAdmitidos = 0;
        procesosTerminados = 0;

        Bloque inicial;
        inicial.libre = true;
        inicial.tamano = memTotal;
        inicial.proceso = {0, memTotal, 0};
        memoria.push_back(inicial);

        siguiente = generarProceso();
    }

    const Ciclo& paso() {

        Ciclo c;
        c.numero = (int)historial.size() + 1;

        ingresarProceso(c);

        turnoRoundRobin(c);

        historial.push_back(c);
        return historial.back();
    }

    int cicloActual() const { return (int)historial.size(); }

    const char* nombreAjuste() const {
        return (algoritmo == 1) ? "Primer ajuste" : "Mejor ajuste";
    }

    static std::string textoProceso(const Proceso& p) {
        return "[" + std::to_string(p.id) + ", "
                   + std::to_string(p.tamano) + ", "
                   + std::to_string(p.cuanto) + "]";
    }

    static int contarHuecosEn(const std::vector<Bloque>& m) {
        int total = 0;
        for (const auto& b : m) {
            if (b.libre) total++;
        }
        return total;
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

    int contarHuecos() const {
        return contarHuecosEn(memoria);
    }

    int contarHuecosQueCaben(int tamano) const {

        int total = 0;

        for (const auto& bloque : memoria) {
            if (bloque.libre && bloque.tamano >= tamano) {
                total++;
            }
        }

        return total;
    }

    void colocar(int i, const Proceso& p, int& sobran) {

        sobran = memoria[i].tamano - p.tamano;

        memoria[i].libre = false;
        memoria[i].tamano = p.tamano;
        memoria[i].proceso = p;

        if (sobran > 0) {

            Bloque hueco;
            hueco.libre = true;
            hueco.tamano = sobran;
            hueco.proceso = {0, sobran, 0};

            memoria.insert(memoria.begin() + i + 1, hueco);
        }
    }

    int primerAjuste(const Proceso& p, int& sobran) {

        for (int i = 0; i < (int)memoria.size(); i++) {

            if (memoria[i].libre && memoria[i].tamano >= p.tamano) {
                colocar(i, p, sobran);
                return i;
            }
        }

        return -1;
    }

    int mejorAjuste(const Proceso& p, int& sobran) {

        int mejor = -1;

        for (int i = 0; i < (int)memoria.size(); i++) {

            if (memoria[i].libre && memoria[i].tamano >= p.tamano) {

                if (mejor == -1 ||
                    memoria[i].tamano < memoria[mejor].tamano) {

                    mejor = i;
                }
            }
        }

        if (mejor == -1) {
            return -1;
        }

        colocar(mejor, p, sobran);
        return mejor;
    }

    int asignar(const Proceso& p, int& sobran) {

        if (algoritmo == 1) {
            return primerAjuste(p, sobran);
        }

        return mejorAjuste(p, sobran);
    }

    bool unirHuecos() {

        bool seUnieron = false;

        for (int i = 0; i < (int)memoria.size() - 1; i++) {

            if (memoria[i].libre && memoria[i + 1].libre) {

                memoria[i].tamano += memoria[i + 1].tamano;
                memoria[i].proceso = {0, memoria[i].tamano, 0};

                memoria.erase(memoria.begin() + i + 1);

                seUnieron = true;
                i--;
            }
        }

        return seUnieron;
    }

    bool liberarMemoria(int id) {

        for (auto& bloque : memoria) {

            if (!bloque.libre && bloque.proceso.id == id) {

                bloque.libre = true;
                bloque.proceso = {0, bloque.tamano, 0};
                break;
            }
        }

        return unirHuecos();
    }

    void ingresarProceso(Ciclo& c) {

        int sobran = 0;

        c.huecosAntes = contarHuecos();
        c.huecosCaben = contarHuecosQueCaben(siguiente.tamano);
        c.nuevo = siguiente;

        if (c.huecosCaben == 0) {
            c.memoriaLlena = true;
            return;
        }

        Proceso p = siguiente;
        p.id = siguienteID;

        int pos = asignar(p, sobran);

        if (pos < 0) {
            c.memoriaLlena = true;
            return;
        }

        siguienteID++;

        c.entro = true;
        c.nuevo = p;
        c.hueco = pos;
        c.sobran = sobran;

        colaRR.push_back(p);
        procesosAdmitidos++;

        siguiente = generarProceso();
    }

    void turnoRoundRobin(Ciclo& c) {

        if (colaRR.empty()) {
            c.atendio = false;
            return;
        }

        Proceso actual = colaRR.front();
        colaRR.erase(colaRR.begin());

        c.atendio = true;
        c.atendidoAntes = actual;

        int tiempoEjecutado = std::min(quantum, actual.cuanto);

        actual.cuanto -= tiempoEjecutado;

        c.ejecutado = tiempoEjecutado;
        c.atendidoDespues = actual;

        for (auto& bloque : memoria) {

            if (!bloque.libre && bloque.proceso.id == actual.id) {
                bloque.proceso.cuanto = actual.cuanto;
                break;
            }
        }

        if (actual.cuanto == 0) {

            procesosTerminados++;

            c.termino = true;
            c.libera = actual.tamano;
            c.unioHuecos = liberarMemoria(actual.id);

        } else {

            colaRR.push_back(actual);
        }
    }
};
