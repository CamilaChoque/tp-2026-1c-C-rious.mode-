#ifndef HANDLERS_H_
#define HANDLERS_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"
#include "evaluaciones.h"
#include "../include/planificacion.h"

//sector donde estos metodos son usado por mas de un handler
void enviar_IO(op_code operacion, t_pcb* proceso);
void enviar_KM(op_code operacion, void *arg);

void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso);
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion);
void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
#endif