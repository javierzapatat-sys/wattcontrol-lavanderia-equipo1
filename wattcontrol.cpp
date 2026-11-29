// ============================================================================
// WattControl v1 - Gestor de Energía para Lavandería (El Niño 2026)
// Asignatura: Programación Orientada a Objetos
// Negocio: Lavandería (Dígito final 4)
// ============================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>
#include <cstdlib>

using namespace std;

#define HORAS_DIA 24
#define MAX_CARGAS 3
#define SEMILLA 2026
#define DIAS_SEMANA 7

// --- CONSTANTES DEL NEGOCIO: LAVANDERÍA ---
const float POTENCIA_CRITICA = 1.2;     // Bomba de agua y Recepción (kW)
const float POTENCIA_APLAZ1 = 7.0;      // Lavadora Industrial (kW)
const float POTENCIA_APLAZ2 = 5.0;      // Secadora Industrial (kW)
const float POTENCIA_CONTRATADA = 11.0; // Potencia máxima contratada (kW)

const float PRECIO_CARO = 850.0;        // COP/kWh (Umbral precio caro)
const float PRECIO_ESCASEZ = 1500.0;    // COP/kWh (Límite racionamiento)
const float EMBALSES_ALERTA = 40.0;     // % Alerta de embalses

const int PICO_INICIO = 18;             // Hora pico inicio (6 pm)
const int PICO_FIN = 20;                // Hora pico fin (8 pm)

const int MIN_HORAS_APLAZ1 = 6;         // Mínimo horas al día Lavadora
const int MIN_HORAS_APLAZ2 = 5;         // Mínimo horas al día Secadora

const int FALLA_CADA = 20;              // 1 de cada 20 lecturas falla// ============================================================================
// 1. CLASE BASE ABSTRACTA: Carga
// ============================================================================
class Carga {
protected:
    string nombre;
    float potenciaKW;
    bool encendida;
    int horasUso;

public:
    Carga(string n, float p) {
        nombre = n;
        potenciaKW = p;
        encendida = false;
        horasUso = 0;
    }

    virtual ~Carga() {}

    // Polimorfismo: método virtual puro
    virtual bool debeEncender(int hora, float precio, float embalses) = 0;

    void encender() {
        encendida = true;
        horasUso++;
    }

    void apagar() {
        encendida = false;
    }

    float costoHora(float precio) {
        if (encendida) {
            return potenciaKW * precio;
        }
        return 0.0f;
    }

    void reiniciarHoras() { horasUso = 0; }

    string getNombre() { return nombre; }
    float getPotencia() { return potenciaKW; }
    bool estaEncendida() { return encendida; }
    int getHorasUso() { return horasUso; }
};// ============================================================================
// 2. HERENCIA: CargaCritica
// ============================================================================
class CargaCritica : public Carga {
public:
    CargaCritica(string n, float p) : Carga(n, p) {}

    // Regla 1: Nunca se apaga
    bool debeEncender(int hora, float precio, float embalses) override {
        return true;
    }
};

// ============================================================================
// 3. HERENCIA: CargaAplazable
// ============================================================================
class CargaAplazable : public Carga {
private:
    int horasMinimas;

public:
    CargaAplazable(string n, float p, int hMin) : Carga(n, p) {
        horasMinimas = hMin;
    }

    // Reglas 2 a 5: Condición compuesta con operadores lógicos
    bool debeEncender(int hora, float precio, float embalses) override {
        bool horaPico = (hora >= PICO_INICIO && hora <= PICO_FIN);
        bool condicionAplazamiento = (embalses < EMBALSES_ALERTA) || horaPico || (precio > PRECIO_CARO);
        
        return !condicionAplazamiento;
    }

    int getHorasMinimas() { return horasMinimas; }
};


// ============================================================================
// 4. COMPOSICIÓN: Medidor
// ============================================================================
class Medidor {
private:
    float totalKWh;
    float costoTotal;

public:
    Medidor() : totalKWh(0.0f), costoTotal(0.0f) {}

    void registrarConsumo(float kw, float precioHora) {
        totalKWh += kw;
        costoTotal += (kw * precioHora);
    }

    void reiniciar() {
        totalKWh = 0.0f;
        costoTotal = 0.0f;
    }

    float getTotalKWh() const { return totalKWh; }
    float getCostoTotal() const { return costoTotal; }
};


// ============================================================================
// 5. ASOCIACIÓN: Mercado (Semana real XM: 21 al 27 de sep. de 2026)
// ============================================================================
class Mercado {
private:
    // Matriz de 7 dias  (COP/kWh)
    const float PRECIOS[DIAS_SEMANA][HORAS_DIA] = {
        {398,398,461,502,502,511,511,502,511,502,511,565,565,565,596,596,753,753,1093,1093,884,753,596,565}, // Lun 21
        {415,415,421,499,499,538,538,510,499,499,538,573,538,573,661,712,1040,712,1611,837,860,712,661,661}, // Mar 22
        {463,465,465,465,465,467,465,467,465,465,465,465,465,465,504,648,656,656,1612,1273,940,656,648,580}, // Mie 23
        {569,569,569,569,569,569,569,569,569,495,569,569,569,569,712,712,712,712,1601,1601,928,712,712,712}, // Jue 24
        {526,526,526,526,526,537,537,642,537,537,537,642,537,970,970,970,970,970,1603,1603,970,970,970,833}, // Vie 25
        {584,584,598,603,603,640,640,603,598,598,598,705,705,705,705,705,705,705,1602,751,705,705,640,598}, // Sab 26
        {456,570,518,609,609,609,570,456,456,456,456,456,456,456,609,609,641,644,890,890,890,817,644,620}  // Dom 27
    };

public:
    // Nuevo metodo EA3: devuelve el precio real de un dia (0..6) y una hora (0..23)
    float precio(int dia, int hora) const {
        if (dia >= 0 && dia < DIAS_SEMANA && hora >= 0 && hora < HORAS_DIA) {
            return PRECIOS[dia][hora];
        }
        return 0.0f;
    }

    // Mantenemos este metodo usando el dia 0 para que no se dañe la opcion 3 (simular 1 dia)
    float precioHora(int hora) const {
        return precio(0, hora);
    }

    float nivelEmbalses(int hora) const {
        float nivel = 50.0f - (hora * 0.5f);
        return (nivel < 20.0f) ? 20.0f : nivel;
    }
};
    // Sobrecarga 1: costo de una hora a partir de kW y precio
float costo(float kw, float precio) {
    return kw * precio;
}

// Sobrecarga 2: suma total de un arreglo de costos de n elementos
float costo(float costos[], int n) {
    float total = 0.0f;
    for (int i = 0; i < n; i++) {
        total += costos[i];
    }
    return total;
}

//4 funciones propias con parámetros y retorno
float promedio(float costos[], int n) {
    if (n <= 0) return 0.0f;
    return costo(costos, n) / static_cast<float>(n);
}

int horaMasCara(const float costosDia[], int horas) {
    int indiceMax = 0;
    for (int h = 1; h < horas; h++) {
        if (costosDia[h] > costosDia[indiceMax]) {
            indiceMax = h;
        }
    }
    return indiceMax;
}

int diaMasCaro(const float costosSemana[][HORAS_DIA], int dias) {
    int mejorDia = 0;
    float maxCosto = -1.0f;
    for (int d = 0; d < dias; d++) {
        float sumaDia = 0.0f;
        for (int h = 0; h < HORAS_DIA; h++) {
            sumaDia += costosSemana[d][h];
        }
        if (sumaDia > maxCosto) {
            maxCosto = sumaDia;
            mejorDia = d;
        }
    }
    return mejorDia;
}

float costoSemana(const float costosSemana[][HORAS_DIA], int dias) {
    float total = 0.0f;
    for (int d = 0; d < dias; d++) {
        for (int h = 0; h < HORAS_DIA; h++) {
            total += costosSemana[d][h];
        }
    }
    return total;
}
    



// ============================================================================
// 6. AGREGACIÓN, COMPOSICIÓN Y ASOCIACIÓN: Negocio (Lavandería) - Parte 1
// ============================================================================
class Negocio {
private:
    string nombre;
    string responsable;          // Nuevo atributo 
    Medidor medidor;             // Composición: el medidor nace y muere con el negocio
    Carga* cargas[MAX_CARGAS];   // Agregación: arreglo de punteros a Carga creadas afuera
    int numCargas;
    Mercado* mercado;            // Asociación: conoce el mercado pero no lo crea

    float costos[DIAS_SEMANA][HORAS_DIA]; //  Matriz semanal de costos
    float costoConSemana;                 // NUEVO
    float costoSinSemana;                 //  NUEVO
    int diasCumplidos[MAX_CARGAS];        // NUEVO

    float costoCon;
    float costoSin;
    int horasSimuladas;
    int fallas;

      // Resto de atributos

    public:
    Negocio(string n, string resp, Mercado* m) 
        : nombre(n), responsable(resp), mercado(m), numCargas(0), 
          costoConSemana(0.0f), costoSinSemana(0.0f),
          costoCon(0.0f), costoSin(0.0f), horasSimuladas(0), fallas(0) {
        for (int i = 0; i < MAX_CARGAS; i++) {
            diasCumplidos[i] = 0;
        }
        for (int d = 0; d < DIAS_SEMANA; d++) {
            for (int h = 0; h < HORAS_DIA; h++) {
                costos[d][h] = 0.0f;
            }
        }
    }

public:
    Negocio(string n, Mercado* m) 
        : nombre(n), mercado(m), numCargas(0), costoCon(0.0f), costoSin(0.0f), horasSimuladas(0), fallas(0) {}

    ~Negocio() {}

    void agregarCarga(Carga* c) {
        if (numCargas < MAX_CARGAS) {
            cargas[numCargas++] = c;
        }
    }

    void mostrar() {
        cout << "Negocio: " << nombre << endl;
        cout << "Cargas registradas (" << numCargas << "):" << endl;
        for (int i = 0; i < numCargas; i++) {
            cout << " - " << cargas[i]->getNombre() << " (" << cargas[i]->getPotencia() << " kW)" << endl;
        }
    }

    void evaluar(int hora, float precio, float embalses) {
        cout << "\nLectura manual -> Hora: " << hora << ":00 | Precio: $" << precio 
             << " COP | Embalses: " << embalses << "%" << endl;
        for (int i = 0; i < numCargas; i++) {
            bool dec = cargas[i]->debeEncender(hora, precio, embalses);
            cout << " - " << left << setw(18) << cargas[i]->getNombre() 
                 << ": " << (dec ? "ENCENDER" : "APAGAR / ESPERAR") << endl;
        }
    }
    

    // ============================================================================
    // SIMULACIÓN 24H Y CONTROL DE DEMANDA - Parte 2 (Dentro de Negocio)
    // ============================================================================
    void simularDia() {
        costoCon = 0.0f;
        costoSin = 0.0f;
        horasSimuladas = 0;
        fallas = 0;
        medidor.reiniciar();

        for (int i = 0; i < numCargas; i++) {
            cargas[i]->reiniciarHoras();
        }

        cout << fixed << setprecision(2);
        cout << "\n=======================================================================================" << endl;
        cout << "                       SIMULACIÓN DE 24 HORAS - WATTCONTROL V1                         " << endl;
        cout << "=======================================================================================" << endl;
        cout << left << setw(6)  << "Hora" 
             << setw(12) << "Precio(COP)" 
             << setw(12) << "Embalses(%)" 
             << setw(15) << cargas[0]->getNombre() 
             << setw(15) << cargas[1]->getNombre() 
             << setw(15) << cargas[2]->getNombre() 
             << setw(12) << "Costo Hora" << endl;
        cout << "---------------------------------------------------------------------------------------" << endl;

        for (int h = 0; h < HORAS_DIA; h++) {
            float precio = mercado->precioHora(h);
            float embalses = mercado->nivelEmbalses(h);

            // Escenario Sin Gestor: todas las cargas encendidas sin optimización
            costoSin += (POTENCIA_CRITICA + POTENCIA_APLAZ1 + POTENCIA_APLAZ2) * precio;

            // Uso de break: Interrupción por precio de escasez y alerta de embalses
            if (precio > PRECIO_ESCASEZ && embalses < EMBALSES_ALERTA) {
                cout << setw(6) << (to_string(h) + ":00") 
                     << setw(12) << precio 
                     << " [ALERTA] PRECIO DE ESCASEZ: Simulacion interrumpida" << endl;
                break;
            }

            horasSimuladas++;

            // Uso de continue: Falla aleatoria de lectura de sensor
            if (rand() % FALLA_CADA == 0) {
                for (int i = 0; i < numCargas; i++) cargas[i]->apagar();
                fallas++;
                cout << setw(6) << (to_string(h) + ":00") 
                     << setw(12) << "--" 
                     << setw(12) << embalses 
                     << " [FALLA SENSOR] Lectura perdida: Equipos apagados" << endl;
                continue;
            }

            // Gestión inteligente y reglas operativas
            int horasRestantesDia = HORAS_DIA - h;
            bool deseoEncender[MAX_CARGAS];

            deseoEncender[0] = cargas[0]->debeEncender(h, precio, embalses);

            for (int i = 1; i < numCargas; i++) {
                CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
                bool estado = cap->debeEncender(h, precio, embalses);

                // Regla de forzado por cumplimiento de horas mínimas
                int faltantes = cap->getHorasMinimas() - cap->getHorasUso();
                if (faltantes > 0 && horasRestantesDia <= faltantes) {
                    estado = true;
                }
                deseoEncender[i] = estado;
            }

            // Control de Demanda / Potencia Contratada (Máximo 11.0 kW)
            float potenciaTotalPrevista = 0.0f;
            for (int i = 0; i < numCargas; i++) {
                if (deseoEncender[i]) potenciaTotalPrevista += cargas[i]->getPotencia();
            }

            if (potenciaTotalPrevista > POTENCIA_CONTRATADA) {
                // Deslastre: Apaga Secadora (menor prioridad) para no superar la potencia contratada
                if (deseoEncender[2]) deseoEncender[2] = false;
            }

            float kwHoraActual = 0.0f;
            for (int i = 0; i < numCargas; i++) {
                if (deseoEncender[i]) {
                    cargas[i]->encender();
                    kwHoraActual += cargas[i]->getPotencia();
                } else {
                    cargas[i]->apagar();
                }
            }

            float costoHoraActual = kwHoraActual * precio;
            medidor.registrarConsumo(kwHoraActual, precio);
            costoCon += costoHoraActual;

            cout << left << setw(6)  << (to_string(h) + ":00")
                 << setw(12) << precio
                 << setw(12) << setprecision(1) << embalses
                 << setw(15) << (cargas[0]->estaEncendida() ? "ON" : "off")
                 << setw(15) << (cargas[1]->estaEncendida() ? "ON" : "off")
                 << setw(15) << (cargas[2]->estaEncendida() ? "ON" : "off")
                 << setw(12) << setprecision(2) << costoHoraActual << endl;
        }

        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "Simulacion terminada. Vea el resumen detallado con la Opcion 4." << endl;
    }

    // ============================================================================
    // SIMULACIÓN SEMANA REAL (7 DÍAS x 24 HORAS) - Punto 5 EA3
    // ============================================================================
    void simularSemana() {
        const string NOMBRES_DIAS[DIAS_SEMANA] = {
            "Lun 21", "Mar 22", "Mie 23", "Jue 24", "Vie 25", "Sab 26", "Dom 27"
        };

        costoConSemana = 0.0f;
        costoSinSemana = 0.0f;
        medidor.reiniciar();

        for (int i = 0; i < numCargas; i++) {
            diasCumplidos[i] = 0;
        }

        // Dos ciclos for anidados: 7 dias x 24 horas
        for (int d = 0; d < DIAS_SEMANA; d++) {
            // Reiniciar el contador de horas diarias de cada carga al iniciar el dia
            for (int i = 0; i < numCargas; i++) {
                cargas[i]->reiniciarHoras();
            }

            for (int h = 0; h < HORAS_DIA; h++) {
                float precioHora = mercado->precio(d, h);
                float embalses = mercado->nivelEmbalses(h);

                // Escenario sin gestor (todas las cargas encendidas las 24h)
                float potenciaTotalPosible = POTENCIA_CRITICA + POTENCIA_APLAZ1 + POTENCIA_APLAZ2;
                costoSinSemana += costo(potenciaTotalPosible, precioHora);

                int horasRestantesDia = HORAS_DIA - h;
                bool deseoEncender[MAX_CARGAS];

                // Polimorfismo: carga critica
                deseoEncender[0] = cargas[0]->debeEncender(h, precioHora, embalses);


                if (numCargas == 0) {
                     cout << " [ERROR] No hay cargas registradas en el negocio." << endl;
                     return;
                    }

                // Polimorfismo + regla de horas minimas en cargas aplazables
                for (int i = 1; i < numCargas; i++) {
                    CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
                    bool estado = cargas[i]->debeEncender(h, precioHora, embalses);

                    if (cap) {
                        int faltantes = cap->getHorasMinimas() - cargas[i]->getHorasUso();
                        if (faltantes > 0 && horasRestantesDia <= faltantes) {
                            estado = true;
                        }
                    }
                    deseoEncender[i] = estado;
                }

                // Control de potencia contratada (deslastre si supera el limite)
                float potenciaPrevista = 0.0f;
                for (int i = 0; i < numCargas; i++) {
                    if (deseoEncender[i]) {
                        potenciaPrevista += cargas[i]->getPotencia();
                    }
                }
                if (potenciaPrevista > POTENCIA_CONTRATADA && numCargas > 2) {
                    if (deseoEncender[2]) deseoEncender[2] = false;
                }

                // Encender/apagar equipos y calcular kW activos en esta hora
                float kwHoraActual = 0.0f;
                for (int i = 0; i < numCargas; i++) {
                    if (deseoEncender[i]) {
                        cargas[i]->encender();
                        kwHoraActual += cargas[i]->getPotencia();
                    } else {
                        cargas[i]->apagar();
                    }
                }

                // Guardar el costo de esta hora en la matriz costos[7][24]
                float costoHoraActual = costo(kwHoraActual, precioHora);
                costos[d][h] = costoHoraActual;
                costoConSemana += costoHoraActual;
                medidor.registrarConsumo(kwHoraActual, precioHora);
            }

            // Al terminar las 24h del dia d, verificar si cada carga aplazable cumplio sus horas minimas
            for (int i = 1; i < numCargas; i++) {
                CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
                if (cap && cargas[i]->getHorasUso() >= cap->getHorasMinimas()) {
                    diasCumplidos[i]++;
                }
            }
        }

        cout << "\n[OK] Simulacion de la semana real (21 al 27 de sep. de 2026) completada." << endl;
        cout << "     Los 168 costos horarios se guardaron en la matriz costos[7][24]." << endl;
    }

    // ============================================================================
    // REPORTE SEMANAL Y PROYECCIÓN MENSUAL - Punto 6 EA3
    // ============================================================================
    void reporteSemanal() {
        const string NOMBRES_DIAS[DIAS_SEMANA] = {
            "Lunes 21 sep", "Martes 22 sep", "Miercoles 23 sep",
            "Jueves 24 sep", "Viernes 25 sep", "Sabado 26 sep", "Domingo 27 sep"
        };

        cout << fixed << setprecision(2);
        cout << "\n=======================================================================================" << endl;
        cout << "                    REPORTE SEMANAL REAL - WATTCONTROL (21 - 27 SEP)                   " << endl;
        cout << "=======================================================================================" << endl;
        cout << "Negocio     : " << nombre << endl;
        cout << "Responsable : " << responsable << endl;
        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << left << setw(20) << "Dia"
             << setw(22) << "Costo Total Dia (COP)"
             << setw(22) << "Promedio Hora (COP)"
             << setw(20) << "Hora Mas Cara Dia" << endl;
        cout << "---------------------------------------------------------------------------------------" << endl;

        // Buscar tambien la hora mas cara de toda la semana
        int diaHoraMax = 0;
        int horaMaxSemana = 0;
        float valorHoraMax = costos[0][0];

        for (int d = 0; d < DIAS_SEMANA; d++) {
            float totalDia = costo(costos[d], HORAS_DIA);        // Usa sobrecarga 2
            float promDia = promedio(costos[d], HORAS_DIA);      // Usa funcion propia promedio()
            int hCaraDia = horaMasCara(costos[d], HORAS_DIA);    // Usa funcion propia horaMasCara()

            for (int h = 0; h < HORAS_DIA; h++) {
                if (costos[d][h] > valorHoraMax) {
                    valorHoraMax = costos[d][h];
                    diaHoraMax = d;
                    horaMaxSemana = h;
                }
            }

            cout << left << setw(20) << NOMBRES_DIAS[d]
                 << "$" << setw(21) << totalDia
                 << "$" << setw(21) << promDia
                 << setw(2) << hCaraDia << ":00 ($" << costos[d][hCaraDia] << ")" << endl;
        }

        int idxDiaCaro = diaMasCaro(costos, DIAS_SEMANA);        // Usa funcion propia diaMasCaro()
        float totalConGestor = costoSemana(costos, DIAS_SEMANA); // Usa funcion propia costoSemana()
        float ahorroSemanal = costoSinSemana - totalConGestor;
        float ahorroMensual = ahorroSemanal * 4.0f;

        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "INDICADORES CLAVE DE LA SEMANA:" << endl;
        cout << " - Dia mas caro de la semana  : " << NOMBRES_DIAS[idxDiaCaro]
             << " ($" << costo(costos[idxDiaCaro], HORAS_DIA) << " COP)" << endl;
        cout << " - Hora mas cara de la semana : " << NOMBRES_DIAS[diaHoraMax]
             << " a las " << horaMaxSemana << ":00 ($" << valorHoraMax << " COP)" << endl;

        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "CUMPLIMIENTO DE HORAS MINIMAS (CARGAS APLAZABLES):" << endl;
        for (int i = 1; i < numCargas; i++) {
            CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
            if (cap) {
                cout << " - " << left << setw(18) << cargas[i]->getNombre()
                     << ": " << diasCumplidos[i] << " de " << DIAS_SEMANA
                     << " dias cumplidos (minimo " << cap->getHorasMinimas() << " h/dia)" << endl;
            }
        }

        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "BALANCE ECONOMICO Y PROYECCION:" << endl;
        cout << " - Costo SIN gestor (semana)  : $" << costoSinSemana << " COP" << endl;
        cout << " - Costo CON gestor (semana)  : $" << totalConGestor << " COP" << endl;
        cout << " - Ahorro semanal obtenido    : $" << ahorroSemanal << " COP";
        if (costoSinSemana > 0.0f) {
            float pct = (ahorroSemanal / costoSinSemana) * 100.0f;
            cout << " (" << setprecision(1) << pct << "%)" << setprecision(2);
        }
        cout << endl;
        cout << " - Proyeccion ahorro mensual  : $" << ahorroMensual << " COP (4 semanas)" << endl;
        cout << "=======================================================================================\n" << endl;
    }


    // ============================================================================
    // REPORTE DE RESUMEN Y AHORRO - Parte 3 (Dentro de Negocio)
    // ============================================================================
    void resumen() {
        cout << fixed << setprecision(2);
        cout << "\n=======================================================================================" << endl;
        cout << "                           RESUMEN DE CONSUMO Y AHORRO ENERGÉTICO                      " << endl;
        cout << "=======================================================================================" << endl;
        cout << "Negocio                 : " << nombre << endl;
        cout << "Horas Simuladas         : " << horasSimuladas << " / " << HORAS_DIA << " horas" << endl;
        cout << "Fallas de Sensor        : " << fallas << " eventos" << endl;
        cout << "Consumo Total Registrado: " << medidor.getTotalKWh() << " kWh" << endl;
        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "DETALLE POR CARGA:" << endl;

        for (int i = 0; i < numCargas; i++) {
            float kwhEquipo = cargas[i]->getHorasUso() * cargas[i]->getPotencia();
            cout << " - " << left << setw(20) << cargas[i]->getNombre()
                 << ": " << setw(2) << cargas[i]->getHorasUso() << " h operadas | "
                 << setw(6) << kwhEquipo << " kWh";

            CargaAplazable* cap = dynamic_cast<CargaAplazable*>(cargas[i]);
            if (cap) {
                cout << " (Requeridas: " << cap->getHorasMinimas() << "h)";
                if (cargas[i]->getHorasUso() >= cap->getHorasMinimas()) {
                    cout << " [OK]";
                } else {
                    cout << " [INCOMPLETO]";
                }
            } else {
                cout << " (Critica - 24h)";
            }
            cout << endl;
        }

        cout << "---------------------------------------------------------------------------------------" << endl;
        cout << "COSTOS Y METRICAS DE AHORRO:" << endl;
        cout << "Costo Con Gestor        : $" << costoCon << " COP" << endl;
        cout << "Costo Sin Gestor        : $" << costoSin << " COP" << endl;

        if (horasSimuladas > 0) {
            cout << "Costo Promedio Por Hora : $" << (costoCon / horasSimuladas) << " COP/hora" << endl;
        }

        float ahorroCOP = costoSin - costoCon;
        cout << "Ahorro Total Obtenido   : $" << ahorroCOP << " COP";

        if (costoSin > 0) {
            float porcentajeAhorro = (ahorroCOP / costoSin) * 100.0f;
            cout << " (" << fixed << setprecision(1) << porcentajeAhorro << "%)";
        }
        cout << endl;
        cout << "=======================================================================================\n" << endl;
    }
};


// ============================================================================
// VALIDACIÓN DE TEXTOS CON STRING (empty, length/size, at)
// ============================================================================
string leerTextoValido(string etiqueta) {
    string texto;
    bool valido = false;

    do {
        cout << "Ingrese " << etiqueta << ": ";
        getline(cin, texto);

        if (texto.empty()) {
            cout << " [ERROR] El campo no puede estar vacio." << endl;
        } else if (texto.length() < 3) {
            cout << " [ERROR] Debe tener al menos 3 caracteres (actual: " 
                 << texto.size() << ")." << endl;
        } else if (!isupper(static_cast<unsigned char>(texto.at(0)))) {
            cout << " [ERROR] La primera letra debe ser mayuscula (encontrada: '" 
                 << texto.at(0) << "')." << endl;
        } else {
            valido = true;
        }
    } while (!valido);

    return texto;
}

// ============================================================================
// 7. MAIN: Menú Interactivo do-while y switch (Sistema Completo)
// ============================================================================
int main() {
    srand(SEMILLA);

    Mercado mercado;
    CargaCritica bomba("Bomba/Recep", POTENCIA_CRITICA);
    CargaAplazable lavadora("Lavadora Ind", POTENCIA_APLAZ1, MIN_HORAS_APLAZ1);
    CargaAplazable secadora("Secadora Ind", POTENCIA_APLAZ2, MIN_HORAS_APLAZ2);
    

    cout << "===== CONFIGURACION INICIAL WATTCONTROL =====" << endl;
    string nombreNegocio = leerTextoValido("el nombre del negocio");
    string nombreResponsable = leerTextoValido("el nombre del responsable");

    Negocio negocio(nombreNegocio, nombreResponsable, &mercado);
    negocio.agregarCarga(&bomba);
    negocio.agregarCarga(&lavadora);
    negocio.agregarCarga(&secadora);

    int horaManual = 12;
    float embalsesManual = 50.0f;
    float precioManual = 500.0f;
    bool haySimulacion = false;
    bool haySemana = false; // <--- NUEVO
    int opcion = 0;

    do {
        cout << "\n===== WATTCONTROL V1 - GESTOR DE ENERGIA =====" << endl;
        cout << "1. Ingresar lectura manual (Hora, Embalses, Precio)" << endl;
        cout << "2. Evaluar decision de cada equipo" << endl;
        cout << "3. Simular un dia completo (24 h)" << endl;
        cout << "4. Ver resumen y ahorro" << endl;
        cout << "5. Simular la semana real (7 dias x 24 h)" << endl; // NUEVO
        cout << "6. Ver reporte semanal y proyeccion mensual" << endl; // NUEVO
        cout << "0. Salir" << endl;
        cout << "----------------------------------------------" << endl;
        cout << "Opcion: ";

        cin >> opcion;

        switch (opcion) {
            case 1:
                do {
                    cout << "Hora (0 a 23): ";
                    cin >> horaManual;
                    if (horaManual < 0 || horaManual > 23) cout << " [ERROR] Hora invalida." << endl;
                } while (horaManual < 0 || horaManual > 23);

                do {
                    cout << "Nivel de embalses (0 a 100%): ";
                    cin >> embalsesManual;
                    if (embalsesManual < 0.0f || embalsesManual > 100.0f) cout << " [ERROR] Nivel invalido." << endl;
                } while (embalsesManual < 0.0f || embalsesManual > 100.0f);

                do {
                    cout << "Precio de bolsa (COP/kWh > 0): ";
                    cin >> precioManual;
                    if (precioManual <= 0.0f) cout << " [ERROR] El precio debe ser mayor a 0." << endl;
                } while (precioManual <= 0.0f);

                cout << "Lectura guardada correctamente." << endl;
                break;

            case 2:
                negocio.evaluar(horaManual, precioManual, embalsesManual);
                break;

            case 3:
                negocio.simularDia();
                haySimulacion = true;
                break;

            case 4:
                if (haySimulacion) {
                    negocio.resumen();
                } else {
                    cout << "Primero simule un dia con la opcion 3." << endl;
                }
                break;
            
            case 5:
                negocio.simularSemana();
                haySemana = true;
                break;

            case 6:
                if (haySemana) {
                    negocio.reporteSemanal();
                } else {
                    cout << "Primero simule la semana real con la opcion 5." << endl;
                }
                break;

            case 0:
                cout << "Hasta luego." << endl;
                break;

            default:
                cout << "Opcion invalida." << endl;
                break;
        }
    } while (opcion != 0);

    return 0;
}
