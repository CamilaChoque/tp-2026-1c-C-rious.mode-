#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "config_kernel_scheduler.h"
#include "comunicaciones.h"


void resolver_bloqueo();
void planificador_largo_plazo();
void planificador_corto_plazo();
void planificador_mediano_plazo();

void pasar_a_ready(t_pcb* pcb);
void pasar_a_susp_ready(t_pcb* pcb);
void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible);
void pasar_a_susp_block(t_pcb* proceso);
void pasar_a_block(t_pcb* proceso);
void pasar_a_exit(t_pcb* proceso, char* motivo);


void* contador_quantum(void* arg);
void* contador_espera(void* arg);
void cancelar_quantum(void *arg); //tiene cpu->mtx integrado
void cancelar_quantum_sin_mutex(void *arg); //no tiene cpu->mtx integrado
void cancelar_h_espera(void *arg);

t_pcb* buscar_siguiente_proceso_CMN();
void buscar_peor_prioridad_CMN(void* elemento);
void evaluar_desalojo_por_prioridad(t_pcb* proceso_entrante);
estados_t cambiar_estado(t_pcb* proceso, estados_t nuevo_estado);

#endif