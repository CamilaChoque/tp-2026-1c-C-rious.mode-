#ifndef KERNEL_MEMORY_HANDLER_H_
#define KERNEL_MEMORY_HANDLER_H_

#include <stdint.h>
#include "../include/config_kernel_scheduler.h" 

void *atender_memoria(void *arg);
void enviar_desalojo_io(void* arg);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void evaluar_el_siguiente_desuspendido();
void actualizar_times_total_procesos();
bool todavia_falta_evaluar();
//extern bool hay_corrupcion;
extern pthread_mutex_t mutex_corrupcion;
void finalizar_procesos();

#endif