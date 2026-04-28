#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include "globales.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h" //en revision, desconozoc si causa recursividad infinita
#include "evaluaciones.h"


typedef struct{
    t_cpu cpu;
    t_pcb proceso_exec;
}t_cpu_aux; //creado xq necesito del timer la cpu y el proceso en ejecucion



void resolver_bloqueo();
void planificador_largo_plazo();
void planificador_corto_plazo();

void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec();

void pasar_a_block(t_pcb* proceso);
void pasar_a_exit(t_pcb* proceso);


void* contador_tiempo(void* arg);
void enviar_interrupcion(t_cpu cpu);
void planificador_corto_plazo();

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);


#endif