// Pruebas automaticas de la logica de la simulacion (src/logica_simulador.h).
// No necesita Qt: solo el compilador de C++. Se ejecuta con "ctest" o directamente.
//
// Cada prueba corre muchas simulaciones aleatorias (varios tamanos de memoria,
// quantums y algoritmos) y revisa que se cumplan las reglas del simulador.

#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "logica_simulador.h"

namespace {

int fallas = 0;
std::string pruebaActual;

#define EXIGIR(cond, contexto)                                                        \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::printf("  FALLO en %s (linea %d): %s\n    contexto: %s\n",           \
                        pruebaActual.c_str(), __LINE__, #cond, std::string(contexto).c_str()); \
            fallas++;                                                                 \
            return;                                                                   \
        }                                                                             \
    } while (0)

struct Escenario {
    int algoritmo, memoria, quantum, maxTamano, maxCuanto;

    std::string texto() const {
        return "algoritmo=" + std::to_string(algoritmo) + " memoria=" + std::to_string(memoria) +
               " quantum=" + std::to_string(quantum) + " maxTam=" + std::to_string(maxTamano) +
               " maxCuanto=" + std::to_string(maxCuanto);
    }
};

// Combinaciones de configuracion que usan todas las pruebas.
std::vector<Escenario> escenarios(const std::vector<int>& algoritmos) {
    std::vector<Escenario> r;
    for (int alg : algoritmos)
        for (int mem : {1024, 4096, 8192})
            for (int maxTam : {300, mem})
                for (int q : {1, 4, 7})
                    for (int maxCu : {5, 20})
                        r.push_back({alg, mem, q, maxTam, maxCu});
    return r;
}

const int CICLOS = 300;
const int REPETICIONES = 3;

// Corre cada escenario varias veces y llama a revisar(sim, ciclo) despues de cada paso.
void correr(const std::vector<int>& algoritmos,
            const std::function<void(const Simulador&, const Ciclo&, const Escenario&)>& revisar) {
    for (const Escenario& e : escenarios(algoritmos)) {
        for (int rep = 0; rep < REPETICIONES; rep++) {
            Simulador s;
            s.iniciar(e.algoritmo, e.memoria, e.quantum, e.maxTamano, e.maxCuanto);
            for (int k = 0; k < CICLOS; k++) {
                const Ciclo& c = s.paso();
                revisar(s, c, e);
                if (fallas > 0) return;
            }
        }
    }
}

int sumaBloques(const std::vector<Bloque>& m) {
    int s = 0;
    for (const auto& b : m) s += b.tamano;
    return s;
}

bool hayHuecosContiguos(const std::vector<Bloque>& m) {
    for (size_t i = 0; i + 1 < m.size(); i++)
        if (m[i].libre && m[i + 1].libre) return true;
    return false;
}

// ---------------------------------------------------------------- pruebas

void memoria_inicial() {
    Simulador s;
    s.iniciar(1, 4096, 4, 1024, 20);
    EXIGIR(s.memoria.size() == 1, "al iniciar hay un unico bloque");
    EXIGIR(s.memoria[0].libre, "el bloque inicial esta libre");
    EXIGIR(s.memoria[0].tamano == 4096, "el bloque ocupa toda la memoria");
    EXIGIR(s.historial.empty(), "no hay ciclos todavia");
    EXIGIR(s.procesosAdmitidos == 0 && s.procesosTerminados == 0, "contadores en cero");
    EXIGIR(s.colaRR.empty(), "cola vacia");
}

void iniciar_reinicia_todo() {
    Simulador s;
    s.iniciar(2, 1024, 4, 500, 10);
    for (int i = 0; i < 50; i++) s.paso();
    s.iniciar(1, 8192, 2, 800, 6);
    EXIGIR(s.memoria.size() == 1 && s.memoria[0].tamano == 8192, "memoria reiniciada");
    EXIGIR(s.historial.empty() && s.registro.empty() && s.colaRR.empty(), "historial, registro y cola vacios");
    EXIGIR(s.procesosAdmitidos == 0 && s.procesosTerminados == 0, "contadores reiniciados");
    const Ciclo& c = s.paso();
    EXIGIR(c.numero == 1, "el primer ciclo despues de reiniciar es el 1");
    EXIGIR(!c.memoriaLlena && c.entro && c.nuevo.id == 1, "el primer proceso tiene id 1");
}

void invariantes_de_memoria() {
    correr({1, 2}, [](const Simulador& s, const Ciclo&, const Escenario& e) {
        EXIGIR(sumaBloques(s.memoria) == e.memoria, e.texto() + " | los bloques deben sumar la memoria total");

        std::set<int> ids;
        int enMemoria = 0;
        for (const auto& b : s.memoria) {
            EXIGIR(b.tamano > 0, e.texto() + " | no puede haber bloques de tamano 0");
            if (!b.libre) {
                EXIGIR(b.proceso.tamano == b.tamano, e.texto() + " | tamano del bloque = tamano del proceso");
                EXIGIR(b.proceso.cuanto > 0, e.texto() + " | un proceso en memoria aun tiene quantum pendiente");
                EXIGIR(ids.insert(b.proceso.id).second, e.texto() + " | ids repetidos en memoria");
                enMemoria++;
            }
        }
        EXIGIR(enMemoria == s.procesosAdmitidos - s.procesosTerminados, e.texto() + " | en memoria = admitidos - terminados");
        EXIGIR((int)s.colaRR.size() == enMemoria, e.texto() + " | la cola tiene los mismos procesos que la memoria");
    });
}

void huecos_contiguos_se_unen() {
    correr({1, 2}, [](const Simulador& s, const Ciclo& c, const Escenario& e) {
        EXIGIR(!hayHuecosContiguos(s.memoria), e.texto() + " | nunca deben quedar dos huecos libres seguidos");
        EXIGIR(!hayHuecosContiguos(c.memoriaDespues), e.texto() + " | tampoco en la foto del ciclo " + std::to_string(c.numero));
    });
}

void primer_ajuste_elige_el_primer_hueco() {
    correr({1}, [](const Simulador&, const Ciclo& c, const Escenario& e) {
        if (!c.entro) return;
        const auto& antes = c.memoriaAntes;
        std::string ctx = e.texto() + " | ciclo " + std::to_string(c.numero);
        EXIGIR(c.hueco >= 0 && c.hueco < (int)antes.size(), ctx);
        EXIGIR(antes[c.hueco].libre && antes[c.hueco].tamano >= c.nuevo.tamano, ctx + " | el hueco elegido debe caber");
        EXIGIR(c.sobran == antes[c.hueco].tamano - c.nuevo.tamano, ctx + " | sobrante bien calculado");
        for (int i = 0; i < c.hueco; i++)
            EXIGIR(!(antes[i].libre && antes[i].tamano >= c.nuevo.tamano), ctx + " | habia un hueco anterior donde cabia");
    });
}

void mejor_ajuste_elige_el_hueco_mas_pequeno() {
    correr({2}, [](const Simulador&, const Ciclo& c, const Escenario& e) {
        if (!c.entro) return;
        const auto& antes = c.memoriaAntes;
        std::string ctx = e.texto() + " | ciclo " + std::to_string(c.numero);
        EXIGIR(antes[c.hueco].libre && antes[c.hueco].tamano >= c.nuevo.tamano, ctx + " | el hueco elegido debe caber");
        for (int i = 0; i < (int)antes.size(); i++) {
            if (!(antes[i].libre && antes[i].tamano >= c.nuevo.tamano)) continue;
            EXIGIR(antes[c.hueco].tamano <= antes[i].tamano, ctx + " | habia un hueco mas pequeno donde cabia");
            if (i < c.hueco)
                EXIGIR(antes[i].tamano > antes[c.hueco].tamano, ctx + " | en empate debe ganar el primero");
        }
    });
}

void round_robin_respeta_el_quantum() {
    correr({1, 2}, [](const Simulador& s, const Ciclo& c, const Escenario& e) {
        std::string ctx = e.texto() + " | ciclo " + std::to_string(c.numero);
        if (!c.atendio) {
            EXIGIR(s.colaRR.empty(), ctx + " | si no atendio a nadie la cola estaba vacia");
            return;
        }
        int esperado = std::min(s.quantum, c.atendidoAntes.cuanto);
        EXIGIR(c.ejecutado == esperado, ctx + " | ejecuta min(quantum, cuanto restante)");
        EXIGIR(c.atendidoDespues.cuanto == c.atendidoAntes.cuanto - esperado, ctx + " | descuenta lo ejecutado");
        EXIGIR(c.termino == (c.atendidoDespues.cuanto == 0), ctx + " | termina solo si llega a 0");
        if (c.termino) EXIGIR(c.libera == c.atendidoAntes.tamano, ctx + " | libera su tamano");

        bool encontrado = false;
        for (const auto& b : c.memoriaTrasAsignar)
            if (!b.libre && b.proceso.id == c.atendidoAntes.id) {
                encontrado = true;
                EXIGIR(b.proceso.cuanto == c.atendidoAntes.cuanto, ctx + " | el proceso atendido estaba en memoria");
            }
        EXIGIR(encontrado, ctx + " | el proceso atendido debe estar en memoria");
    });
}

void round_robin_atiende_en_orden() {
    // Con memoria de sobra todos los procesos entran: la cola debe rotar sin saltarse a nadie.
    Simulador s;
    s.iniciar(1, 8192, 3, 50, 12);
    std::vector<int> cola;     // ids en el orden esperado de atencion
    for (int k = 0; k < 40; k++) {
        const Ciclo& c = s.paso();
        if (c.entro) cola.push_back(c.nuevo.id);
        EXIGIR(c.atendio, "con procesos en cola siempre se atiende a alguien");
        EXIGIR(!cola.empty() && c.atendidoAntes.id == cola.front(), "se atiende al primero de la cola");
        int id = cola.front();
        cola.erase(cola.begin());
        if (!c.termino) cola.push_back(id);
    }
}

void proceso_en_espera_no_se_regenera() {
    // Memoria chica y procesos grandes: hay ciclos con memoria llena.
    // El proceso que espera debe ser el mismo hasta que logre entrar.
    bool hubo = false;
    for (int rep = 0; rep < 30; rep++) {
        Simulador s;
        s.iniciar(1, 1024, 4, 1024, 20);
        const Ciclo* anterior = nullptr;
        Ciclo copia;
        for (int k = 0; k < CICLOS; k++) {
            const Ciclo& c = s.paso();
            if (anterior && anterior->memoriaLlena) {
                hubo = true;
                EXIGIR(c.nuevo.tamano == anterior->nuevo.tamano && c.nuevo.cuanto == anterior->nuevo.cuanto,
                       "el proceso en espera debe ser el mismo en el ciclo " + std::to_string(c.numero));
            }
            if (c.memoriaLlena) {
                EXIGIR(!c.entro && c.huecosCaben == 0, "memoria llena implica que no entro y que no cabia");
            } else {
                EXIGIR(c.entro, "si la memoria no esta llena el proceso entra");
            }
            copia = c;
            anterior = &copia;
        }
    }
    EXIGIR(hubo, "la prueba debio generar al menos un ciclo con memoria llena");
}

void registro_del_ajuste_cumple_su_condicion() {
    bool hubo = false;
    correr({1, 2}, [&hubo](const Simulador& s, const Ciclo& c, const Escenario& e) {
        std::string ctx = e.texto() + " | ciclo " + std::to_string(c.numero);
        if (!c.entro) { EXIGIR(!c.registrado, ctx); return; }
        bool debe = c.huecosAntes >= 3 && c.huecosCaben >= 3;
        EXIGIR(c.registrado == debe, ctx + " | se registra solo con >=3 huecos y cabida en >=3");
        EXIGIR(c.huecosCaben <= c.huecosAntes && c.huecosCaben >= 1, ctx + " | huecos donde cabia entre 1 y huecos totales");
        if (c.registrado) hubo = true;
        for (const auto& ev : s.registro) {
            EXIGIR(ev.huecosAntes >= 3 && ev.huecosCaben >= 3, ctx + " | evento del registro invalido");
        }
    });
    EXIGIR(hubo, "la prueba debio producir al menos un evento en el registro");
}

void zona_ampliada_valida() {
    correr({1, 2}, [](const Simulador&, const Ciclo& c, const Escenario& e) {
        std::string ctx = e.texto() + " | ciclo " + std::to_string(c.numero);
        EXIGIR(c.zona >= 0 && c.zona <= 3, ctx);
        if (c.zona == 0) return;
        EXIGIR(c.zonaDesde >= 0 && c.zonaDesde < c.zonaHasta && c.zonaHasta <= e.memoria, ctx + " | zona dentro de la memoria");
        // La zona se calcula con dos fotos: (antes, tras asignar) si entra un proceso,
        // o (tras asignar, despues) si se atiende uno. En ambas debe empezar y terminar
        // justo en limites de bloque.
        const bool entra = (c.zona == 1);
        const std::vector<Bloque>* fotos[2] = {entra ? &c.memoriaAntes : &c.memoriaTrasAsignar,
                                               entra ? &c.memoriaTrasAsignar : &c.memoriaDespues};
        for (const auto* foto : fotos) {
            int dir = 0;
            bool desdeEsLimite = (c.zonaDesde == 0), hastaEsLimite = false;
            for (const auto& b : *foto) {
                if (dir == c.zonaDesde) desdeEsLimite = true;
                dir += b.tamano;
                if (dir == c.zonaHasta) hastaEsLimite = true;
            }
            EXIGIR(desdeEsLimite && hastaEsLimite, ctx + " | la zona no corta bloques por la mitad");
        }
    });
}

void historial_coherente() {
    Simulador s;
    s.iniciar(2, 4096, 4, 1024, 20);
    int anteriorGenerados = 0, anteriorTerminados = 0;
    for (int k = 1; k <= 200; k++) {
        const Ciclo& c = s.paso();
        EXIGIR(c.numero == k && s.cicloActual() == k && (int)s.historial.size() == k, "numeracion de ciclos");
        EXIGIR(c.generados >= anteriorGenerados && c.terminados >= anteriorTerminados, "los contadores nunca bajan");
        EXIGIR(c.generados - anteriorGenerados == (c.entro ? 1 : 0), "se admite como maximo un proceso por ciclo");
        EXIGIR(c.terminados - anteriorTerminados == (c.termino ? 1 : 0), "termina como maximo un proceso por ciclo");
        EXIGIR(sumaBloques(c.memoriaAntes) == 4096 && sumaBloques(c.memoriaTrasAsignar) == 4096 &&
               sumaBloques(c.memoriaDespues) == 4096, "las tres fotos suman la memoria total");
        anteriorGenerados = c.generados;
        anteriorTerminados = c.terminados;
    }
    EXIGIR(anteriorGenerados == s.procesosAdmitidos && anteriorTerminados == s.procesosTerminados,
           "el ultimo ciclo coincide con los contadores del simulador");
}

void textos_de_reporte() {
    Simulador s;
    s.iniciar(1, 4096, 4, 1024, 20);
    for (int i = 0; i < 30; i++) s.paso();
    EXIGIR(Simulador::textoProceso({3, 120, 7}) == "[3, 120, 7]", "formato de un proceso");
    EXIGIR(std::string(s.nombreAjuste()) == "Primer ajuste", "nombre del algoritmo 1");
    s.iniciar(2, 4096, 4, 1024, 20);
    EXIGIR(std::string(s.nombreAjuste()) == "Mejor ajuste", "nombre del algoritmo 2");
    for (int i = 0; i < 30; i++) s.paso();

    std::string enCurso = s.textoFinal(false), terminada = s.textoFinal(true);
    EXIGIR(enCurso.find("EN CURSO") != std::string::npos, "texto de simulacion en curso");
    EXIGIR(terminada.find("DETENIDA") != std::string::npos, "texto de simulacion detenida");
    EXIGIR(terminada.find("Generados: " + std::to_string(s.procesosAdmitidos)) != std::string::npos, "muestra los generados");
    EXIGIR(terminada.find("Terminados: " + std::to_string(s.procesosTerminados)) != std::string::npos, "muestra los terminados");
    EXIGIR(terminada.find("REGISTRO DEL MEJOR AJUSTE") != std::string::npos, "titulo del registro");
}

}  // namespace

int main() {
    struct Prueba { const char* nombre; void (*f)(); };
    const Prueba pruebas[] = {
        {"memoria_inicial", memoria_inicial},
        {"iniciar_reinicia_todo", iniciar_reinicia_todo},
        {"invariantes_de_memoria", invariantes_de_memoria},
        {"huecos_contiguos_se_unen", huecos_contiguos_se_unen},
        {"primer_ajuste_elige_el_primer_hueco", primer_ajuste_elige_el_primer_hueco},
        {"mejor_ajuste_elige_el_hueco_mas_pequeno", mejor_ajuste_elige_el_hueco_mas_pequeno},
        {"round_robin_respeta_el_quantum", round_robin_respeta_el_quantum},
        {"round_robin_atiende_en_orden", round_robin_atiende_en_orden},
        {"proceso_en_espera_no_se_regenera", proceso_en_espera_no_se_regenera},
        {"registro_del_ajuste_cumple_su_condicion", registro_del_ajuste_cumple_su_condicion},
        {"zona_ampliada_valida", zona_ampliada_valida},
        {"historial_coherente", historial_coherente},
        {"textos_de_reporte", textos_de_reporte},
    };

    int total = 0, falladas = 0;
    for (const Prueba& p : pruebas) {
        pruebaActual = p.nombre;
        int antes = fallas;
        p.f();
        total++;
        if (fallas == antes) {
            std::printf("[ OK ] %s\n", p.nombre);
        } else {
            std::printf("[FALLA] %s\n", p.nombre);
            falladas++;
        }
    }

    std::printf("\n%d pruebas, %d fallidas\n", total, falladas);
    return falladas == 0 ? 0 : 1;
}
