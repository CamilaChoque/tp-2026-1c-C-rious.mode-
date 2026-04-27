#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include <../include/config_kernel_scheduler.h> //a evaluacion
#include "comunicaciones.h" //en revision, desconozoc si causa recursividad infinita

extern t_queue* q_new; //implementarlo en una funcion con queue_create();
//extern t_list* q_execute;
t_pcb* proc_exec;
extern t_list* l_block;
extern t_queue* q_susp_block;
extern t_queue* q_ready;
extern t_queue* q_exit;
typedef struct{
    t_cpu cpu;
    t_pcb proceso_exec;
}t_cpu_aux; //creado xq necesito del timer la cpu y el proceso en ejecucion



void resolver_bloqueo();
void planificador_largo_plazo();
void planificador_corto_plazo();

void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec();

void pasar_a_exit(t_pcb* proceso);
void pasar_a_block(t_pcb* proceso);


void* contador_tiempo(void* arg);
void enviar_interrupcion(t_cpu cpu);
void planificador_corto_plazo();

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);


#endif