#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h"
#include "evaluaciones.h"


void resolver_bloqueo();
void planificador_largo_plazo();
void planificador_corto_plazo();

void pasar_a_ready(t_pcb* pcb);
void pasar_a_exec();

void pasar_a_block(t_pcb* proceso,t_cpu* cpu);
void pasar_a_exit(t_pcb* proceso, t_cpu* cpu, char* motivo);


void* contador_tiempo(void* arg);
void cancelar_quantum_y_liberar_cpu(int socket);
void enviar_interrupcion(t_cpu_aux cpu);
void planificador_corto_plazo();

void enviar_pid(t_cpu* cpu_disponible, t_pcb* proceso);


#endif