#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include "../../utils/include/utils.h"
#include "../../utils/include/contexto.h"
#include "../../utils/include/serializacion.h"
#include <commons/bitarray.h>
#include "structs_kernel_memory.h"
#include "globales_kernel_memory.h"
#include "procesos.h"
#include "handlers.h"
#include "memoria.h"

t_config *obtener_config(char* config_path);
t_log *iniciar_logger();
void *atender_cliente(void *arg);
//void *int_message(void *ptr);
void esperar_clientes(int socket_servidor, t_log *logger);
extern char* estrategia_alojamiento;

#endif