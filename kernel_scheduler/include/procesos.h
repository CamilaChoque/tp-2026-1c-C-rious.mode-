#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
typedef struct {
    int socket_cpu;
    int id_cpu;
    t_pcb* proceso_actual;
    pthread_t h_quantum;
} t_cpu_info;

t_pcb* crear_proceso(int pid, int prioridad);
void enviar_proceso_a_km(t_pcb* pcb, char* path_instrucciones);


#endif