#ifndef ENVIOS_H_
#define ENVIOS_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"

void enviar_KM(op_code operacion, void *arg);
void enviar_IO(op_code operacion, t_pcb* proceso);
void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso);

#endif