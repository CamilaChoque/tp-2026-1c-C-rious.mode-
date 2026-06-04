#ifndef GLOBALES_KERNEL_MEMORY_H
#define GLOBALES_KERNEL_MEMORY_H

#include <commons/collections/list.h>

extern int socket_kernel_scheduler;
extern char* basepath;
extern memoria_t memoria;

//listas
extern t_list *lista_procesos;
extern t_list *lista_cpus;
extern t_list *lista_memory_sticks;

//semaforos
extern pthread_mutex_t mutex_procesos; 
extern pthread_mutex_t mutex_cpus;
extern pthread_mutex_t mutex_memory_stick;
extern pthread_mutex_t mutex_memoria;

#endif