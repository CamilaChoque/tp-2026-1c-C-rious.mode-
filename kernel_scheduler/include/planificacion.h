#ifndef PLANIFICACION_H_
#define PLANIFICACION_H_

#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h"
#include "evaluaciones.h"


void resolver_bloqueo();
void planificador_largo_plazo();
void planificador_corto_plazo();
void planificador_mediano_plazo();

void pasar_a_ready(t_pcb* pcb);
void pasar_a_susp_ready(t_pcb* pcb);
void pasar_a_exec(t_pcb* proceso, t_cpu* cpu_disponible);
void pasar_a_susp_block(t_pcb* proceso);
void pasar_a_block(t_pcb* proceso,t_cpu* cpu);
void pasar_a_exit(t_pcb* proceso, t_cpu* cpu, char* motivo);


void* contador_quantum(void* arg);
void* contador_espera(void* arg);
void cancelar_quantum(int socket);

uint64_t obtener_time_actual_ms();
t_pcb* buscar_siguiente_proceso_CMN();
void buscar_peor_prioridad_CMN(void* elemento);
void evaluar_desalojo_por_prioridad(t_pcb* proceso_entrante);

#endif