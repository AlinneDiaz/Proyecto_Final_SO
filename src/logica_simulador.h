#pragma once

// Logica de la simulacion (sin interfaz grafica).

#include <algorithm>
#include <random>
#include <sstream>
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

struct EventoAjuste {
    int ciclo;
    Proceso proceso;
    int hueco;          // posicion del bloque en memoria (empieza en 0)
    int sobran;
    int huecosAntes;
    int huecosCaben;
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
    bool registrado = false;

    bool atendio = false;
    Proceso atendidoAntes = {0, 0, 0};
    Proceso atendidoDespues = {0, 0, 0};
    int ejecutado = 0;
    bool termino = false;
    int libera = 0;
    bool unioHuecos = false;

    std::vector<Bloque> memoriaAntes;
    std::vector<Bloque> memoriaTrasAsignar;
    std::vector<Bloque> memoriaDespues;
    std::vector<Proceso> cola;
    int generados = 0;
    int terminados = 0;

    // zona ampliada en pantalla: 0 = ninguna, 1 = entra un proceso,
    // 2 = termina un proceso, 3 = turno Round Robin sin terminar
    int zona = 0;
    int zonaDesde = 0;
    int zonaHasta = 0;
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
    std::vector<EventoAjuste> registro;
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
        registro.clear();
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
        c.memoriaAntes = memoria;

        ingresarProceso(c);

        c.memoriaTrasAsignar = memoria;

        turnoRoundRobin(c);

        c.memoriaDespues = memoria;
        calcularZona(c);
        c.cola = colaRR;
        c.generados = procesosAdmitidos;
        c.terminados = procesosTerminados;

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

    static std::vector<Bloque> bloquesEnZona(const std::vector<Bloque>& m,
                                             int x0, int x1,
                                             int* primero = nullptr,
                                             int* ultimo = nullptr)
    {
        std::vector<Bloque> r;
        int dir = 0;

        if (primero) *primero = -1;
        if (ultimo) *ultimo = -1;

        for (int i = 0; i < (int)m.size(); i++) {

            int ini = dir;
            int fin = dir + m[i].tamano;
            dir = fin;

            if (ini >= x0 && fin <= x1) {
                if (primero && *primero < 0) *primero = i;
                if (ultimo) *ultimo = i;
                r.push_back(m[i]);
            }
        }

        return r;
    }

    std::string textoMemoria() const {
        std::string s;
        for (const auto& b : memoria) {
            if (b.libre) {
                s += "[0, " + std::to_string(b.tamano) + ", 0] ";
            } else {
                s += textoProceso(b.proceso) + " ";
            }
        }
        return s;
    }

    std::string textoCola() const {
        if (colaRR.empty()) return "vacía";
        std::string s;
        for (const auto& p : colaRR) {
            s += textoProceso(p) + " ";
        }
        return s;
    }

    // Un renglon por ciclo, listo para abrir en Excel o Google Sheets.
    // Los campos que no aplican al ciclo (por ejemplo, el hueco si no entro nadie) van vacios.
    std::string registroCSV(char separador = ',') const {

        const char* encabezados[] = {
            "ciclo", "ingreso", "proceso_id", "tamano_kb", "quantum_proceso",
            "hueco", "sobran_kb", "huecos_antes", "huecos_caben", "en_registro_ajuste",
            "atendido_id", "ejecutado", "quantum_restante", "termino", "libera_kb",
            "une_huecos", "generados", "terminados"
        };

        std::ostringstream o;

        for (size_t i = 0; i < sizeof(encabezados) / sizeof(encabezados[0]); i++) {
            if (i > 0) o << separador;
            o << encabezados[i];
        }
        o << "\n";

        const char s = separador;
        auto siNo = [](bool v) { return v ? "si" : "no"; };

        for (const Ciclo& c : historial) {

            o << c.numero << s;

            o << (c.entro ? "entra" : (c.memoriaLlena ? "memoria_llena" : "")) << s;
            if (c.entro) o << c.nuevo.id;
            o << s << c.nuevo.tamano << s << c.nuevo.cuanto << s;

            if (c.entro) o << c.hueco << s << c.sobran << s;
            else         o << s << s;

            o << c.huecosAntes << s << c.huecosCaben << s << siNo(c.registrado) << s;

            if (c.atendio) {
                o << c.atendidoAntes.id << s << c.ejecutado << s
                  << c.atendidoDespues.cuanto << s << siNo(c.termino) << s;
            } else {
                o << s << s << s << s;
            }

            if (c.termino) o << c.libera << s << siNo(c.unioHuecos) << s;
            else           o << s << s;

            o << c.generados << s << c.terminados << "\n";
        }

        return o.str();
    }

    std::string textoRegistro() const {

        std::ostringstream o;

        o << "REGISTRO DEL "
          << ((algoritmo == 1) ? "PRIMER AJUSTE" : "MEJOR AJUSTE") << "\n";

        o << "(solo ciclos con 3 o más huecos y donde el proceso\n"
          << " que entra cabía en al menos 3 de esos huecos)\n";

        int ultimo = -1;
        bool hubo = false;

        for (const auto& e : registro) {

            hubo = true;

            if (e.ciclo != ultimo) {
                o << "\nCiclo " << e.ciclo << "\n";
                ultimo = e.ciclo;
            }

            o << "  Proceso " << textoProceso(e.proceso)
              << " entró en el hueco #" << e.hueco;

            if (e.sobran > 0) {
                o << ", sobraron " << e.sobran << " KB";
            } else {
                o << ", ajuste exacto";
            }

            o << " | había " << e.huecosAntes << " huecos"
              << ", cabía en " << e.huecosCaben << "\n";
        }

        if (!hubo) {
            o << "Ningún ciclo cumplió la condición\n";
        }

        return o.str();
    }

    std::string textoFinal(bool terminada) const {

        std::ostringstream o;

        if (terminada) {
            o << "SIMULACIÓN DETENIDA (" << nombreAjuste() << ")\n\n";
        } else {
            o << "SIMULACIÓN EN CURSO (" << nombreAjuste() << ")\n\n";
        }

        o << "Memoria: " << textoMemoria() << "\n";
        o << "Cola: " << textoCola() << "\n\n";
        o << textoRegistro() << "\n";
        o << "Generados: " << procesosAdmitidos
          << " | Terminados: " << procesosTerminados << "\n";

        return o.str();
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

        if (c.huecosAntes >= 3 && c.huecosCaben >= 3) {

            registro.push_back({
                c.numero, p, pos, sobran,
                c.huecosAntes, c.huecosCaben
            });

            c.registrado = true;
        }

        colaRR.push_back(p);
        procesosAdmitidos++;

        siguiente = generarProceso();
    }

    static void expandirZona(const std::vector<Bloque>& A,
                             const std::vector<Bloque>& B,
                             int& x0, int& x1)
    {
        const std::vector<Bloque>* fotos[2] = {&A, &B};
        bool cambio = true;

        while (cambio) {

            cambio = false;

            for (const std::vector<Bloque>* m : fotos) {

                int dir = 0;

                for (const auto& b : *m) {

                    int ini = dir;
                    int fin = dir + b.tamano;
                    dir = fin;

                    if (ini < x0 && fin > x0) { x0 = ini; cambio = true; }
                    if (ini < x1 && fin > x1) { x1 = fin; cambio = true; }
                }
            }
        }
    }

    void calcularZona(Ciclo& c) const {

        const std::vector<Bloque>* A = nullptr;
        const std::vector<Bloque>* B = nullptr;
        int foco = -1;

        if (c.entro) {

            A = &c.memoriaAntes;
            B = &c.memoriaTrasAsignar;
            foco = c.hueco;
            c.zona = 1;

        } else if (c.atendio) {

            A = &c.memoriaTrasAsignar;
            B = &c.memoriaDespues;
            c.zona = c.termino ? 2 : 3;

            for (int i = 0; i < (int)A->size(); i++) {
                if (!(*A)[i].libre && (*A)[i].proceso.id == c.atendidoAntes.id) {
                    foco = i;
                    break;
                }
            }
        }

        if (A == nullptr || foco < 0) {
            c.zona = 0;
            return;
        }

        int a = std::max(0, foco - 2);
        int b = std::min((int)A->size() - 1, foco + 2);

        int x0 = 0;
        for (int i = 0; i < a; i++) x0 += (*A)[i].tamano;

        int x1 = x0;
        for (int i = a; i <= b; i++) x1 += (*A)[i].tamano;

        expandirZona(*A, *B, x0, x1);

        c.zonaDesde = x0;
        c.zonaHasta = x1;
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
