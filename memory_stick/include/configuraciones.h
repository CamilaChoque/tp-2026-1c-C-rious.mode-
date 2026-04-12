#ifndef CONFIGURACIONES_H_
#define CONFIGURACIONES_H_

#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include "../../utils/include/utils.h"

typedef struct
{
    char *ip_kernel_memory;
    int puerto_kernel_memory;
    t_log_level log_level;
    int memory_delay;
} t_configuraciones;

void obtener_config();
void iniciar_log();
void conectar_kernel_memory();
void finalizar();

#endif