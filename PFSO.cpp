#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <string>

#ifdef _WIN32
    #include <conio.h>
    void activarTecla() {}
    void restaurarTerminal() {}
#else
    #include <termios.h>
    #include <unistd.h>
    #include <sys/select.h>
    #include <cstdio>

    termios terminalOriginal;

    void activarTecla() {
        tcgetattr(STDIN_FILENO, &terminalOriginal);
        termios nueva = terminalOriginal;
        nueva.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &nueva);
    }

    void restaurarTerminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &terminalOriginal);
    }

    int _kbhit() {
        timeval tv = {0, 0};
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        return select(STDIN_FILENO + 1, &fds, nullptr, nullptr, &tv) > 0;
    }

    int _getch() {
        return getchar();
    }
#endif

using namespace std;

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

vector<Bloque> memoria;
vector<Proceso> colaRR;
vector<Proceso> pendientes;

// REGISTRO DE LO QUE PASO CON EL AJUSTE EN CADA CICLO
struct EventoAjuste {
    int ciclo;
    Proceso proceso;
    int hueco;          // numero de hueco donde entro
    int sobran;
    bool eraPendiente;
    int huecosAntes;    // huecos libres que habia al aplicar el ajuste
};
vector<EventoAjuste> registro;

struct estadoCiclo{
    int ciclo;
    int admitidos;
    int pendientes;
    int huecos;
};
vector<estadoCiclo> historial;

int cicloActual = 0;

int algoritmo = 1;      // 1 = primer ajuste, 2 = mejor ajuste

int siguienteID = 1;
int quantumSistema;
int procesosAdmitidos = 0;
int procesosTerminados = 0;

int maxTamanoKB;
int maxCuanto;
int intervaloMs;

random_device rd;
mt19937 generador(rd());

// LIMPIAR PANTALLA
void limpiarPantalla() {

#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H" << flush;
#endif
}

// TITULO QUE SE MUESTRA EN CADA PANTALLA DE OPCIONES
void mostrarTitulo() {

    cout << "SIMULADOR DE SISTEMAS OPERATIVOS\n";
    cout << "EQUIPO 13\n\n";
}

// NOMBRE DEL AJUSTE ELEGIDO
const char* nombreAjuste() {

    return (algoritmo == 1) ? "Primer ajuste" : "Mejor ajuste";
}

// GENERAR PROCESO ALEATORIO
Proceso generarProceso() {

    uniform_int_distribution<int> distTamano(1, maxTamanoKB);
    uniform_int_distribution<int> distCuanto(1, maxCuanto);

    Proceso p;

    p.id = siguienteID++;
    p.tamano = distTamano(generador);
    p.cuanto = distCuanto(generador);

    return p;
}

// MOSTRAR PROCESO
void mostrarProceso(const Proceso& p) {

    cout << "[" << p.id << ","
         << p.tamano << ","
         << p.cuanto << "]";
}

// MOSTRAR MEMORIA (los huecos son los bloques [0,tamano,0])
void mostrarMemoria() {

    cout << "  Memoria: ";

    for (const auto& bloque : memoria) {

        if (bloque.libre) {
            cout << "[0," << bloque.tamano << ",0]";
        } else {
            mostrarProceso(bloque.proceso);
        }

        cout << " ";
    }

    cout << "\n";
}

// CONTAR CUANTOS HUECOS LIBRES HAY EN MEMORIA
int contarHuecos() {

    int total = 0;

    for (const auto& bloque : memoria) {
        if (bloque.libre) {
            total++;
        }
    }

    return total;
}

// COLOCAR UN PROCESO EN EL HUECO i (ya se sabe que le cabe)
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

        memoria.insert(
            memoria.begin() + i + 1, hueco
        );
    }
}

// PRIMER AJUSTE (FIRST FIT): el primer hueco donde cabe
// Devuelve el numero de bloque donde entro el proceso, o -1 si no cabe
int primerAjuste(const Proceso& p, int& sobran) {

    for (int i = 0; i < (int)memoria.size(); i++) {

        if (memoria[i].libre &&
            memoria[i].tamano >= p.tamano) {

            colocar(i, p, sobran);
            return i;
        }
    }

    return -1;
}

// MEJOR AJUSTE (BEST FIT): el hueco mas pequeno donde cabe
// Devuelve el numero de bloque donde entro el proceso, o -1 si no cabe
int mejorAjuste(const Proceso& p, int& sobran) {

    int mejor = -1;

    for (int i = 0; i < (int)memoria.size(); i++) {

        if (memoria[i].libre &&
            memoria[i].tamano >= p.tamano) {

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

// ASIGNAR MEMORIA SEGUN EL AJUSTE ELEGIDO
int asignar(const Proceso& p, int& sobran) {

    if (algoritmo == 1) {
        return primerAjuste(p, sobran);
    }

    return mejorAjuste(p, sobran);
}

// UNIR ESPACIOS LIBRES CONTIGUOS
bool unirHuecos() {

    bool seUnieron = false;

    for (int i = 0; i < (int)memoria.size() - 1; i++) {

        if (memoria[i].libre &&
            memoria[i + 1].libre) {

            memoria[i].tamano += memoria[i + 1].tamano;

            memoria[i].proceso = {
                0, memoria[i].tamano, 0
            };

            memoria.erase(memoria.begin() + i + 1);

            seUnieron = true;
            i--;
        }
    }

    return seUnieron;
}

// LIBERAR MEMORIA (devuelve true si se unieron huecos)
bool liberarMemoria(int id) {

    for (auto& bloque : memoria) {

        if (!bloque.libre &&
            bloque.proceso.id == id) {

            bloque.libre = true;

            bloque.proceso = {
                0, bloque.tamano, 0
            };

            break;
        }
    }

    return unirHuecos();
}

// MOSTRAR COLA ROUND ROBIN Y PENDIENTES (UNA SOLA LINEA)
void mostrarColas() {

    cout << "  Cola: ";

    if (colaRR.empty()) {
        cout << "vacia ";
    } else {
        for (const auto& p : colaRR) {
            mostrarProceso(p);
            cout << " ";
        }
    }

    cout << "| Pendientes: ";

    if (pendientes.empty()) {
        cout << "ninguno";
    } else {
        for (const auto& p : pendientes) {
            mostrarProceso(p);
            cout << " ";
        }
    }

    cout << "\n";
}

// INGRESAR PROCESOS A MEMORIA CON EL AJUSTE ELEGIDO
// idNuevo: proceso que acaba de llegar (0 si no hay ninguno)
void ingresarProcesos(int idNuevo) {

    for (auto it = pendientes.begin();
         it != pendientes.end();) {

        int sobran = 0;

        // HUECOS QUE HAY JUSTO ANTES DE APLICAR EL AJUSTE
        int huecosAntes = contarHuecos();

        int pos = asignar(*it, sobran);

        if (pos >= 0) {

            // GUARDAR EL EVENTO (se imprime al final)
            registro.push_back({
                cicloActual, *it, pos, sobran,
                it->id != idNuevo, huecosAntes
            });

            colaRR.push_back(*it);
            procesosAdmitidos++;

            it = pendientes.erase(it);

        } else {
            ++it;
        }
    }
}

// REVISAR LOS 2 CICLOS SIGUIENTES A UN CICLO CON 3 O MAS HUECOS
void verificarSiguientes(int ciclo) {

    int sinAdmitirLlena = 0;

    cout << "  Verificacion de los 2 ciclos siguientes:\n";

    for (int k = 1; k <= 2; k++) {

        int c = ciclo + k;

        cout << "    Ciclo " << c << ": ";

        // Los ciclos se numeran desde 1 sin saltos
        if (c > (int)historial.size()) {
            cout << "la simulacion termino antes de este ciclo\n";
            continue;
        }

        const estadoCiclo& h = historial[c - 1];

        if (h.admitidos > 0) {
            cout << "se admitieron " << h.admitidos
                 << " procesos\n";
        } else if (h.pendientes > 0) {
            cout << "no se admitio ningun proceso, memoria llena ("
                 << h.pendientes << " pendientes, "
                 << h.huecos << " huecos)\n";
            sinAdmitirLlena++;
        } else {
            cout << "no se admitio ningun proceso, pero no habia "
                 << "pendientes\n";
        }
    }

    if (sinAdmitirLlena == 2) {
        cout << "  => Se cumplio: 2 ciclos sin admitir procesos "
             << "por memoria llena\n";
    } else {
        cout << "  => No se cumplio: " << sinAdmitirLlena
             << " de 2 ciclos sin admitir por memoria llena\n";
    }
}

// CUANTOS DE LOS 2 CICLOS SIGUIENTES NO ADMITIERON PROCESOS POR MEMORIA LLENA
int contarSinAdmitir(int ciclo) {

    int n = 0;

    for (int k = 1; k <= 2; k++) {

        int c = ciclo + k;

        if (c > (int)historial.size()) {
            continue;
        }

        const estadoCiclo& h = historial[c - 1];

        if (h.admitidos == 0 && h.pendientes > 0) {
            n++;
        }
    }

    return n;
}

// MOSTRAR EL REGISTRO DEL AJUSTE (AL FINALIZAR)
void mostrarRegistro() {

    cout << "\nREGISTRO DEL "
         << ((algoritmo == 1) ? "PRIMER AJUSTE" : "MEJOR AJUSTE")
         << "\n";

    cout << "(ciclos con 3 o mas huecos al aplicar el ajuste y\n"
         << " 2 ciclos siguientes sin admitir procesos por memoria llena)\n";

    bool hubo = false;
    size_t i = 0;

    while (i < registro.size()) {

        int cicloEvento = registro[i].ciclo;

        // Agrupar todos los eventos de este ciclo
        size_t j = i;
        bool tresHuecos = false;

        while (j < registro.size() &&
               registro[j].ciclo == cicloEvento) {
            if (registro[j].huecosAntes >= 3) {
                tresHuecos = true;
            }
            j++;
        }

        if (tresHuecos && contarSinAdmitir(cicloEvento) == 2) {

            hubo = true;
            cout << "\nCiclo " << cicloEvento << "\n";

            for (size_t k = i; k < j; k++) {

                const auto& e = registro[k];

                if (e.huecosAntes < 3) {
                    continue;
                }

                cout << "  Proceso ";
                mostrarProceso(e.proceso);
                cout << " entro en el hueco " << e.hueco;

                if (e.sobran > 0) {
                    cout << ", sobraron " << e.sobran << " KB";
                } else {
                    cout << ", ajuste exacto";
                }

                cout << " | habia " << e.huecosAntes << " huecos";

                if (e.eraPendiente) {
                    cout << " (estaba pendiente)";
                }

                cout << "\n";
            }

            verificarSiguientes(cicloEvento);
        }

        i = j;
    }

    if (!hubo) {
        cout << "Ningun ciclo cumplio la condicion\n";
    }
}


// PLANIFICADOR ROUND ROBIN
void planificadorRoundRobin() {

    if (colaRR.empty()) {
        cout << "  No hay procesos para ejecutar\n";
        return;
    }

    Proceso actual = colaRR.front();
    colaRR.erase(colaRR.begin());

    cout << "  Atiende ";
    mostrarProceso(actual);

    int tiempoEjecutado = min(
        quantumSistema, actual.cuanto
    );

    actual.cuanto -= tiempoEjecutado;

    cout << " -> ";
    mostrarProceso(actual);

    // Actualizar el cuanto restante en memoria
    for (auto& bloque : memoria) {

        if (!bloque.libre &&
            bloque.proceso.id == actual.id) {

            bloque.proceso.cuanto = actual.cuanto;
            break;
        }
    }

    if (actual.cuanto == 0) {

        procesosTerminados++;

        bool unio = liberarMemoria(actual.id);

        cout << " termina, libera " << actual.tamano << " KB";

        if (unio) {
            cout << " (une huecos)";
        }

        cout << "\n";

    } else {

        colaRR.push_back(actual);
        cout << "\n";
    }
}

// INICIALIZAR MEMORIA
void inicializarMemoria(int tamano) {

    memoria.clear();

    Bloque inicial;

    inicial.libre = true;
    inicial.tamano = tamano;
    inicial.proceso = {0, tamano, 0};

    memoria.push_back(inicial);
}

// LEER UN NUMERO ENTERO (devuelve -1 si lo escrito no es un numero)
int leerNumero() {

    int n;

    if (!(cin >> n)) {

        if (cin.eof()) {
            exit(0);
        }

        cin.clear();
        cin.ignore(10000, '\n');
        return -1;
    }

    // Descartar lo que quede en la linea (incluye el Enter)
    cin.ignore(10000, '\n');

    return n;
}

// PROGRAMA PRINCIPAL
int main() {

    int opcion = 0;
    int memoriaTotal = 0;
    int vel = 0;
    string error;

    // PANTALLA: TIPO DE AJUSTE
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Seleccione el tipo de ajuste:\n";
        cout << "1. Primer ajuste\n";
        cout << "2. Mejor ajuste\n";
        cout << "Opcion: ";

        algoritmo = leerNumero();
        error = "Opcion no valida, intente de nuevo.";

    } while (algoritmo != 1 && algoritmo != 2);

    // PANTALLA: TAMANO DE MEMORIA
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Seleccione el tamano de memoria:\n";
        cout << "1. 1 MB\n";
        cout << "2. 4 MB\n";
        cout << "3. 8 MB\n";
        cout << "Opcion: ";

        opcion = leerNumero();
        error = "Opcion no valida, intente de nuevo.";

    } while (opcion < 1 || opcion > 3);

    if (opcion == 1) {
        memoriaTotal = 1024;
    } else if (opcion == 2) {
        memoriaTotal = 4096;
    } else {
        memoriaTotal = 8192;
    }

    // PANTALLA: QUANTUM
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Ingrese el quantum del sistema: ";

        quantumSistema = leerNumero();
        error = "El quantum debe ser un numero mayor que cero.";

    } while (quantumSistema <= 0);

    // PANTALLA: TAMANO MAXIMO DE PROCESO
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Tamano maximo de proceso en KB (1 a "
             << memoriaTotal << "): ";

        maxTamanoKB = leerNumero();
        error = "Tamano no valido, debe estar entre 1 y "
                + to_string(memoriaTotal) + ".";

    } while (maxTamanoKB < 1 || maxTamanoKB > memoriaTotal);

    // PANTALLA: CUANTO MAXIMO DE PROCESO
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Cuanto maximo de proceso (mayor que 0): ";

        maxCuanto = leerNumero();
        error = "El cuanto maximo debe ser un numero mayor que cero.";

    } while (maxCuanto <= 0);

    // PANTALLA: VELOCIDAD
    error = "";
    do {
        limpiarPantalla();
        mostrarTitulo();

        if (!error.empty()) {
            cout << error << "\n\n";
        }

        cout << "Velocidad de llegada de procesos:\n";
        cout << "1. Lenta (5 segundos)\n";
        cout << "2. Media (3 segundos)\n";
        cout << "3. Rapida (1.5 segundos)\n";
        cout << "Opcion: ";

        vel = leerNumero();
        error = "Opcion no valida, intente de nuevo.";

    } while (vel < 1 || vel > 3);

    if (vel == 1) {
        intervaloMs = 5000;
    } else if (vel == 2) {
        intervaloMs = 3000;
    } else {
        intervaloMs = 1500;
    }

    inicializarMemoria(memoriaTotal);

    // PANTALLA: INICIA LA SIMULACION
    limpiarPantalla();

    cout << "Ajuste: " << nombreAjuste()
         << " | Memoria: " << memoriaTotal << " KB"
         << " | Quantum: " << quantumSistema
         << " | Max tamano: " << maxTamanoKB << " KB"
         << " | Max cuanto: " << maxCuanto << "\n";

    cout << "Formato de proceso: [id,tamano,cuanto]. "
         << "Hueco libre: [0,tamano,0]\n";

    cout << "Presione cualquier tecla para detener.\n\n";

    int ciclo = 1;

    activarTecla();

    auto ultimo = chrono::steady_clock::now()
                  - chrono::milliseconds(intervaloMs);

    while (true) {

        if (_kbhit()) {
            _getch();
            break;
        }

        auto ahora = chrono::steady_clock::now();

        auto transcurrido =
            chrono::duration_cast<chrono::milliseconds>(
                ahora - ultimo
            ).count();

        if (transcurrido < intervaloMs) {
            this_thread::sleep_for(chrono::milliseconds(1));
            continue;
        }

        ultimo = ahora;

        cicloActual = ciclo;

        int admitidosAntes = procesosAdmitidos;
        
        // GENERAR PROCESO
        Proceso nuevo = generarProceso();

        cout << "Ciclo " << ciclo << ": entra ";
        mostrarProceso(nuevo);
        cout << "\n";

        pendientes.push_back(nuevo);

        // AJUSTE PARA EL PROCESO NUEVO
        ingresarProcesos(nuevo.id);

        // UN TURNO DE ROUND ROBIN
        planificadorRoundRobin();

        // SI SE LIBERO MEMORIA, ENTRAN PENDIENTES
        ingresarProcesos(0);

        mostrarMemoria();
        mostrarColas();
        cout << "\n";

        historial.push_back({
            ciclo,
            procesosAdmitidos - admitidosAntes,
            (int)pendientes.size(),
            contarHuecos()
        });

        ciclo++;
    }

    restaurarTerminal();

    // TERMINAR LOS PROCESOS RESTANTES
    // (los ciclos siguen numerandose, ya no llegan procesos nuevos)
    cout << "\nTerminando procesos restantes (ya no llegan procesos)\n\n";

    while (!colaRR.empty() || !pendientes.empty()) {

        if (colaRR.empty()) {
            cout << "Quedan pendientes que no caben en memoria.\n";
            break;
        }

        cicloActual = ciclo;
        
        int admitidosAntes = procesosAdmitidos;

        cout << "Ciclo " << ciclo << ":\n";

        planificadorRoundRobin();
        ingresarProcesos(0);

        mostrarMemoria();
        mostrarColas();
        cout << "\n";

        historial.push_back({
            ciclo,
            procesosAdmitidos - admitidosAntes,
            (int)pendientes.size(),
            contarHuecos()
        });
        
        ciclo++;
    }

    cout << "\nFIN DE LA SIMULACION (" << nombreAjuste() << ")\n";
    mostrarMemoria();
    mostrarColas();

    mostrarRegistro();

    cout << "\nGenerados: " << siguienteID - 1
         << " | Admitidos: " << procesosAdmitidos
         << " | Terminados: " << procesosTerminados
         << " | Pendientes: " << pendientes.size() << "\n";

    return 0;
}
