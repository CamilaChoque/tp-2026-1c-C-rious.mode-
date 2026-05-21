#ifndef GLOBALES_KERNEL_MEMORY_H
#define GLOBALES_KERNEL_MEMORY_H

#include <commons/collections/list.h>

extern int socket_kernel_scheduler;
extern char* basepath;
extern t_list* lista_procesos;
extern pthread_mutex_t mutex_procesos; 
extern pthread_mutex_t mutex_cpus;
extern t_list *lista_cpus;

#endif