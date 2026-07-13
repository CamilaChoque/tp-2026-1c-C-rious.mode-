#ifndef CONFIGURACIONES_H_
#define CONFIGURACIONES_H_

#include <stdlib.h>
#include <signal.h>
#include <commons/log.h>
#include <commons/config.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include "server.h"

extern pthread_mutex_t mx_memoria;

extern void *g_memory;
extern uint32_t g_memory_size;

extern t_configuraciones *configuraciones;
extern t_config *config;
extern t_log *logger;
extern int socket_kernel_memory;

typedef struct
{
    char *ip_kernel_memory;
    char *puerto_kernel_memory;
    t_log_level log_level;
    int memory_delay;
    char *ip_memory_stick;
    char *puerto_memory_stick;
} t_configuraciones;

extern t_log *logger;
extern t_configuraciones *configuraciones;

void obtener_config();
void iniciar_log();
void conectar_kernel_memory();
void finalizar();
void sign_handler(int signum);

#endif