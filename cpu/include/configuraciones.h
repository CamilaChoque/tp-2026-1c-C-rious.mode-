#ifndef CONFIGURACIONES_H_
#define CONFIGURACIONES_H_

#include <commons/error.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include "kernel_memory_handler.h"

extern int socket_kernel_scheduler;
extern int socket_kernel_memory;
extern t_list *lista_memory_sticks;
extern pthread_mutex_t g_mx_lista_memory_sticks;
extern t_config *config;
extern t_log *logger;
extern t_log_level log_level;
extern char *ip_kernel_scheduler;
extern char *puerto_kernel_scheduler;
extern char *ip_kernel_memory;
extern char *puerto_kernel_memory;
extern pthread_mutex_t g_mx_logg;

void obtener_config(char *ruta_config);
int conectar_kernel_scheduler(uint32_t cpu_id);
int conectar_kernel_memory(uint32_t cpu_id);
void conectar_memory_stick(char *ip, char *puerto);
void *hilo_de_conexiones_memory_stick(void *argumento);

#endif /* CONFIGURACIONES_H_ */