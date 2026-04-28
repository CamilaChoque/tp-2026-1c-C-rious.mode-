#ifndef CONFIG_KERNEL_SCHEDULER_H_
#define CONFIG_KERNEL_SCHEDULER_H_

#include <stdlib.h>
#include <signal.h>
#include <commons/log.h>
#include <commons/config.h>
#include "../../utils/include/utils.h"
#include "globales.h"


t_config* obtener_config();
t_log* iniciar_logger();
int handshake_kernel_memory(t_log *logger, char *ip, char *puerto_kernel_memory);
void inicializar(argv[2]);

#endif