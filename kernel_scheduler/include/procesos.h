#ifndef PROCESOS_H_
#define PROCESOS_H_

#include <../include/config_kernel_scheduler.h>
#include "../../utils/include/utils.h"

typedef enum {
    NEW, READY, EXEC, BLOCK,
    SUSP_READY, SUSP_BLOCK, EXIT_STATE
} t_estado;

// Revisar si es mejor poner el PCB aca, mi duda es si tener el PCB de manera global puede crashear por si 2 procesos lo llaman a la vez.
// Y si es mejor mas bien crear pcb alojados en cada modulo

t_pcb* crear_proceso(int pid,int prioridad);
void enviar_procesos_a_km(t_pcb* pcb, char* path_instrucciones);
void pasar_a_ready(t_pcb* pcb);
// Falta enlistar las CPU en la lista y poner el tipo LIBRE/OCUPADO.

#endif