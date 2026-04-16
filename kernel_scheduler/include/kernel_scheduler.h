#ifndef KERNEL_SCHEDULER_H
#define KERNEL_SCHEDULER_H

#include <pthread.h>
#include "../../utils/include/utils.h"
#include "config_kernel_scheduler.h"
#include "comunicaciones.h"

// extern t_list* cpus_conectadas;
// extern t_list* ios_conectadas;
// extern int fd_kernel_memory;

// Esto es para hacer una lista con los modulos conectados;


extern int socket_servidor;

extern char* puerto;
extern char* ip_kernel_memory;
extern char* puerto_kernel_memory;

#endif

