#ifndef SERVER_H_
#define SERVER_H_

#include <commons/collections/list.h>
#include <commons/log.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/protocolo.h"
#include "configuraciones.h"
#include "datos.h"

extern int socket_server_memory_stick;
extern t_log *logger;
extern t_configuraciones *configuraciones;

void iniciar_servidor_memory_stick();
void atender_cpu(int *socket_cpu);

#endif