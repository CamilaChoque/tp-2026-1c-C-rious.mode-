#ifndef KERNEL_H
#define KERNEL_H

#include "../../utils/include/utils.h"
#include <pthread.h>

//t_config* iniciar_config();
t_config* obtener_config(void);
t_log* iniciar_logger();
void* atender_cliente(void* arg);
void* int_message(void* ptr);
int recibir_operacion(int socket_cliente);
void atender_cliente(void* arg);
void esperar_clientes(int socket_servidor, t_log* logger);

#endif