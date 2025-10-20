/*       UNIVERSIDAD DEL VALLE 
FACULTAD DE INGENIERÍA - TEC. DESARROLLO DE SOFTWARE 
Simulador de planificación MLQ (Multilevel Queue)
AUTOR: Andrés Felipe Escobar Buitrón
CÓDIGO: 202438347
ASIGNATURA: Sistemas Operativos 
FECHA: 19/10/2025
*/ 
//Se incluyen las bibliotecas necesarias para el proceso 
#include <iostream>
#include <fstream>
#include <vector>
#include <queue>
#include <algorithm>
#include <sstream>
using namespace std;

/* CLASE PROCESO 
Se define la estructura de datos que representa un proceso y sus metricas
*/
class Proceso {
public:
    string etiqueta;     // Identificador de proceso (ej. "A")
    int burstTime;       // Tiempo total de CPU que requiere (BT) 
    int arrivalTime;     // Tiempo de llegada (AT)
    int queue;           // Número de cola (Q)
    int prioridad;       // Prioridad dentro de la cola

    //Metricas que se calculan
    int waitingTime = 0;     //WT
    int completionTime = 0;  //CT
    int responseTime = -1;   //RT
    int turnaroundTime = 0;  //TAT

    int restante;            //Tiempo restante por ejecutar (inicialmente igual a burstTime)
    
    // Constructor para inicializar un proceso con los datos leídos en el txt
    Proceso(string e, int bt, int at, int q, int p) {
        etiqueta = e;
        burstTime = bt;
        arrivalTime = at;
        queue = q;
        prioridad = p;
        restante = bt;
    }
};

// ALGORITMO ROUND ROBIN (RR)

void ejecutarRoundRobin(vector<Proceso*>& procesos, int quantum, int& tiempoActual) {
    // Ordenamos por tiempo de llegada
    sort(procesos.begin(), procesos.end(), [](Proceso* a, Proceso* b) {
        return a->arrivalTime < b->arrivalTime;
    });

    queue<Proceso*> cola;
    int i = 0; // Índice de procesos por llegar

    // Mientras haya procesos pendientes o en cola
    while (i < procesos.size() || !cola.empty()) {
        // Agregar los procesos que ya hayan llegado
        while (i < procesos.size() && procesos[i]->arrivalTime <= tiempoActual) {
            cola.push(procesos[i]);
            i++;
        }

        // Si no hay procesos listos, avanzar al siguiente proceso
        if (cola.empty()) {
            tiempoActual = procesos[i]->arrivalTime;
            continue;
        }

        Proceso* p = cola.front();
        cola.pop();

        // Si nunca se ejecutó antes, RT = tiempoActual - arrivalTime
        if (p->responseTime == -1)
            p->responseTime = tiempoActual - p->arrivalTime;
        
        // Ejecutar por el quantum o lo que quede
        int tiempoEjec = min(quantum, p->restante);
        p->restante -= tiempoEjec;
        tiempoActual += tiempoEjec;

        // Agregar procesos que llegaron durante esta ejecución
        while (i < procesos.size() && procesos[i]->arrivalTime <= tiempoActual) {
            cola.push(procesos[i]);
            i++;
        }

        // Si terminó, calculamos CT, TAT y WT
        if (p->restante == 0) {
            p->completionTime = tiempoActual;
            p->turnaroundTime = p->completionTime - p->arrivalTime;
            p->waitingTime = p->turnaroundTime - p->burstTime;
        } else {
            // Si no terminó, lo volvemos a poner al final de la cola
            cola.push(p);
        }
    }
}

// ALGORITMO SHORTEST JOB FIRST (SJF)

void ejecutarSJF(vector<Proceso*>& procesos, int& tiempoActual) {
    // Ordenar por arrivalTime (orden de llegada)
    sort(procesos.begin(), procesos.end(), [](Proceso* a, Proceso* b) {
        return a->arrivalTime < b->arrivalTime;
    });

    vector<Proceso*> listaListos;
    int i = 0; // Índice del próximo proceso que aún no llegó

    while (i < procesos.size() || !listaListos.empty()) {
        // Agregar procesos que hayan llegado hasta el tiempo actual
        while (i < procesos.size() && procesos[i]->arrivalTime <= tiempoActual) {
            listaListos.push_back(procesos[i]);
            i++;
        }

        // Si no hay procesos listos, avanzar el tiempo al próximo que llegue
        if (listaListos.empty()) {
            tiempoActual = procesos[i]->arrivalTime;
            continue;
        }

        // Elegir el proceso con menor burstTime
        sort(listaListos.begin(), listaListos.end(), [](Proceso* a, Proceso* b) {
            return a->burstTime < b->burstTime;
        });

        Proceso* p = listaListos.front();
        listaListos.erase(listaListos.begin());

        if (p->responseTime == -1)
            p->responseTime = tiempoActual - p->arrivalTime;

        tiempoActual += p->burstTime;
        p->completionTime = tiempoActual;
        p->turnaroundTime = p->completionTime - p->arrivalTime;
        p->waitingTime = p->turnaroundTime - p->burstTime;
    }
}

/* FUNCIÓN PRINCIPAL */
int main() {
    vector<Proceso*> cola1, cola2, cola3;

    //Abre el archivo de entrada (en este caso "mlq002.txt")
    ifstream entrada("mlq003.txt");
    if (!entrada) {
        cout << "Error al abrir el archivo de entrada.\n";
        return 1;
    }

    string linea;
    //Lee el archivo linea por linea
    while (getline(entrada, linea)) {
        if (linea.empty()) continue;
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();

        stringstream ss(linea);
        string e, bt_s, at_s, q_s, p_s;

        //Extrae cada campo separado por un ";"
        if (!getline(ss, e, ';')) continue;
        if (!getline(ss, bt_s, ';')) continue;
        if (!getline(ss, at_s, ';')) continue;
        if (!getline(ss, q_s, ';')) continue;
        if (!getline(ss, p_s, ';')) continue;

        //Convierte de string a int 
        int bt = stoi(bt_s);
        int at = stoi(at_s);
        int q = stoi(q_s);
        int p = stoi(p_s);

        //Crea objeto en memoria y lo asigna a la cola correspondiente 
        Proceso* nuevo = new Proceso(e, bt, at, q, p);

        if (q == 1) cola1.push_back(nuevo);
        else if (q == 2) cola2.push_back(nuevo);
        else cola3.push_back(nuevo);
    }

    entrada.close();

    int tiempo = 0;

    // 🔹 Ejecutar colas en orden de prioridad
    if (!cola1.empty()) ejecutarRoundRobin(cola1, 1, tiempo); // RR(1)
    if (!cola2.empty()) ejecutarRoundRobin(cola2, 3, tiempo); // RR(3)
    if (!cola3.empty()) ejecutarSJF(cola3, tiempo);           // SJF

    //Junta todas las colas en un unico vector para escribir los resultados 
    vector<Proceso*> todos;
    todos.insert(todos.end(), cola1.begin(), cola1.end());
    todos.insert(todos.end(), cola2.begin(), cola2.end());
    todos.insert(todos.end(), cola3.begin(), cola3.end());

    //Abre un archivo de salida con el nombre 
    ofstream salida("resultado.txt");
    salida << "# etiqueta; BT; AT; Q; Pr; WT; CT; RT; TAT\n";

    //Se calculan los promedios 
    double sumWT = 0, sumCT = 0, sumRT = 0, sumTAT = 0;
    for (auto& p : todos) {
        if (p->responseTime < 0) p->responseTime = 0; // Evitar valores -1

        salida << p->etiqueta << ";" << p->burstTime << ";" << p->arrivalTime << ";" << p->queue << ";"
               << p->prioridad << ";" << p->waitingTime << ";" << p->completionTime << ";"
               << p->responseTime << ";" << p->turnaroundTime << ";\n";

        sumWT += p->waitingTime;
        sumCT += p->completionTime;
        sumRT += p->responseTime;
        sumTAT += p->turnaroundTime;
    }

    int n = todos.size();
    if (n > 0) {
        salida << "\nWT=" << sumWT / n
               << "; CT=" << sumCT / n
               << "; RT=" << sumRT / n
               << "; TAT=" << sumTAT / n << ";\n";
    } else {
        salida << "\nWT=0; CT=0; RT=0; TAT=0;\n";
    }

    salida.close();
    cout << "\nProceso completado. Se ha generado el archivo 'resultado.txt'.\n";
    return 0;
}
