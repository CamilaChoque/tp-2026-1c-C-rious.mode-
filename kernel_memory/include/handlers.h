#ifndef HANDLERS_H
#define HANDLERS_H

#include "../include/kernel_memory.h"

//del KS handler
t_pcb_memoria* crear_proceso(uint32_t pid, char* path, char* directorio, t_log* logger);
void enviar_op_code(int socket_cliente, op_code codigo);

//del cpu handler
//void recibir_solicitud_de_contexto(int socket_cpu);
t_contexto* armar_contexto_con_pcb (t_pcb_memoria* pcb);
void enviar_contexto (int socket_cpu, t_contexto* contexto);

#endif