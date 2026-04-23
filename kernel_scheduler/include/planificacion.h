#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include <../include/config_kernel_scheduler.h> //a evaluacion
#include "comunicaciones.h" //en revision, desconozoc si causa recursividad infinita

t_list* cpus_conectadas;

void push_a_ready(t_pcb* proceso);


bool esta_disponible(t_cpu cpu);
void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);

void pasar_a_exec(t_pcb* proceso);
void pasar_a_exit(t_pcb* proceso);
void pasar_a_block(op_code cod,t_pcb* proceso);
t_pcb* ejecutar_algoritmo();
t_pcb* ejecutar_RR();


#endif