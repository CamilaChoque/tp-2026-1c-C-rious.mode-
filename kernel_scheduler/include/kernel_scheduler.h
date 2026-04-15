#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H


#include "../../utils/include/utils.h"
#include <pthread.h>
typedef struct{
    int fd;
    int id;
} t_cpu;

typedef struct{
    int fd;
    char* tipo;
} t_io;

// extern t_list* cpus_conectadas;
// extern t_list* ios_conectadas;
// extern int fd_kernel_memory;

t_log* iniciar_logger();
t_config* obtener_config(void);
void* atender_cliente(void* arg);
void* atender_cpu(void* arg);
void* atender_io(void* arg);

#endif

