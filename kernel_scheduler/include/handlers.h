#ifndef HANDLERS_H_
#define HANDLERS_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"
#include "evaluaciones.h"
#include "../include/planificacion.h"


void enviar_IO(op_code operacion, t_pcb* proceso);
void enviar_KM(op_code operacion, void *arg);
#endif