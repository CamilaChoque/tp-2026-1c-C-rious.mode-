#ifndef CONFIGURACIONES_H_
#define CONFIGURACIONES_H_

#include <commons/error.h>
#include "../../utils/include/utils.h"

typedef struct
{
    int socket;
    char *ip;
    char *puerto;
} t_memory_stick;

extern int socket_kernel_scheduler;
extern int socket_kernel_memory;
extern t_list *lista_memory_sticks;
extern sem_t sem_lista_memory_sticks;
extern t_config *config;
extern t_log *logger;
extern t_log_level log_level;
extern char *ip_kernel_scheduler;
extern char *puerto_kernel_scheduler;
extern char *ip_kernel_memory;
extern char *puerto_kernel_memory;

void obtener_config(char *ruta_config);
int conectar_kernel_scheduler(void);
int conectar_kernel_memory(void);
void conectar_memory_stick(char *ip, char *puerto);
void *hilo_de_conexiones_memory_stick(void *argumento);

#endif /* CONFIGURACIONES_H_ */