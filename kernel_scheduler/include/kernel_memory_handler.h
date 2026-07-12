#ifndef KERNEL_MEMORY_HANDLER_H_
#define KERNEL_MEMORY_HANDLER_H_

#include <stdint.h>

void *atender_memoria(void *arg);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void evaluar_el_siguiente_desuspendido();
void actualizar_times_total_procesos();
bool todavia_falta_evaluar();

void finalizar_procesos();

#endif