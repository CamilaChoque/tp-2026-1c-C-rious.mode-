#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h"

extern sem_t sem_proceso_creado;

t_pcb *crear_proceso(uint32_t pid, uint32_t prioridad, char *path);
op_code enviar_proceso_a_km(t_pcb *pcb, char *path_instrucciones);
t_cpu *despachar_proceso(t_pcb *pcb);

#endif