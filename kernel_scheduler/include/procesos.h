#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "../include/config_kernel_scheduler.h"
#include "../include/estructuras.h"

t_pcb *crear_proceso(uint8_t prioridad, char *path);
void enviar_proceso_a_km(t_pcb *pcb_nuevo, char *path_instrucciones);
t_cpu *despachar_proceso(t_pcb *pcb);
void restaurar_proceso_consumidor_de_io(t_pcb *proceso_consumidor);
void liberar_estructuras(void (*motivo)(void*));

#endif