#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h"

typedef struct {
    int socket_cpu;
    int id_cpu;
    t_pcb* proceso_actual;
} t_cpu_info;

t_pcb* crear_proceso(int pid, int prioridad);
void enviar_proceso_a_km(t_pcb* pcb, char* path_instrucciones);
void pasar_a_ready(t_pcb* pcb);

#endif