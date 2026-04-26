#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include <../include/config_kernel_scheduler.h> //a evaluacion
#include "comunicaciones.h" //en revision, desconozoc si causa recursividad infinita

typedef struct{
    t_cpu cpu;
    t_pcb proceso_exec;
}t_cpu_aux; //creado xq necesito del timer la cpu y el proceso en ejecucion



void planificador_largo_plazo();
void planificador_corto_plazo();
void pasar_a_ready(t_pcb* pcb);

void pasar_a_exec();
bool esta_disponible_cpu(void* arg);
bool esta_disponible_io(void* arg);

void pasar_a_exit(t_pcb* proceso);
void pasar_a_block(t_pcb* proceso);
bool son_iguales(t_pcb proceso_aux , t_pcb proceso_original);
//t_pcb* ejecutar_algoritmo();
//t_pcb* ejecutar_RR();
void* contador_tiempo(void* arg);
void enviar_interrupcion(t_cpu cpu);

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);


#endif