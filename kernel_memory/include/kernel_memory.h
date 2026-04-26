#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include "../../utils/include/utils.h"
#include "procesos.h"
#include "globales_kernel_memory.h"
#include "structs_kernel_memory.h"
#include "handlers.h"

//t_config* iniciar_config();
t_config* obtener_config(void);
t_log* iniciar_logger();
void* atender_cliente(void* arg);
void* int_message(void* ptr);
void esperar_clientes(int socket_servidor, t_log* logger);

#endif