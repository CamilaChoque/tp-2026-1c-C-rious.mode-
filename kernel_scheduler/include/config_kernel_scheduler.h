#ifndef CONFIG_KERNEL_SCHEDULER_H_
#define CONFIG_KERNEL_SCHEDULER_H_

#include <stdlib.h>
#include <signal.h>
#include <commons/log.h>
#include <commons/config.h>
#include "../../utils/include/utils.h"


extern t_log *logger;
extern t_config *config;
extern t_log_level log_level;

t_config* obtener_config();
t_log* iniciar_logger();


#endif