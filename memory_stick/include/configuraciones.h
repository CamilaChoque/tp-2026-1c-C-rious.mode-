#ifndef CONFIGURACIONES_H_
#define CONFIGURACIONES_H_

#include <stdlib.h>
#include <signal.h>
#include <commons/log.h>
#include <commons/config.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
typedef struct
{
    char *ip_kernel_memory;
    char *puerto_kernel_memory;
    t_log_level log_level;
    int memory_delay;
    char *ip_memory_stick;
    char *puerto_memory_stick;
} t_configuraciones;

extern pthread_mutex_t mx_memoria;
extern void *g_memory;
extern uint32_t g_memory_size;

extern t_configuraciones *configuraciones;
extern t_config *config;
extern t_log *logger;
extern int socket_kernel_memory;
extern int socket_server_memory_stick;
extern pthread_mutex_t g_mx_logg;

typedef enum
{
    M_KERNEL_MEMORY,
    M_CPU
} t_cod_modulo_atencion;

typedef struct
{
    t_cod_modulo_atencion modulo_atencion;
    int *socket_atencion; 
} t_modulo;

void obtener_config(char *config_path);
void iniciar_log();
void conectar_kernel_memory();
void finalizar();
void sign_handler(int signum);
char *cod_modulo_a_string(t_cod_modulo_atencion modulo);

#endif