#ifndef GLOBALES_KERNEL_MEMORY_H
#define GLOBALES_KERNEL_MEMORY_H

#include <commons/collections/list.h>

extern int socket_kernel_scheduler;
extern char* basepath;
extern memoria_t *memoria_sistema;
extern swap_t *swap;
extern uint32_t tamanio_maximo_segmento;
extern char *estrategia_alojamiento;
extern int delay_instruccion;
extern int delay_compactacion;

//listas
extern t_list *lista_procesos;
extern t_list *lista_cpus;

//semaforos
extern pthread_mutex_t mutex_procesos; 
extern pthread_mutex_t mutex_cpus;
extern pthread_mutex_t mutex_envio_ks;
extern pthread_mutex_t mutex_socket_ks;
extern pthread_mutex_t mutex_swap_global;

extern bool compactacion_por_crear_segmento;
extern segmento_t* segmento_compactacion;

#endif