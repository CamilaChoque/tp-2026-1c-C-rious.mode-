#ifndef GLOBALES_H_
#define GLOBALES_H_

#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>
#include <semaphore.h>
#include "../../utils/include/utils.h"

// Config_kernel_scheduler
extern int socket_kernel_memory;
extern char* puerto_kernel_scheduler;
extern char* ip_kernel_memory;
extern char* puerto_kernel_memory;
extern int socket_servidor;
extern char* algoritmo;

//Esto no esta en el utils.h?
extern t_log *logger;
extern t_config *config;
extern t_log_level log_level;

// config_kernel_scheduler.c
// procesos.c
// planificacion.c
extern t_queue* cola_new;
extern t_queue* cola_ready;
extern t_queue* cola_block;
extern t_list*  lista_procesos;
extern t_list* l_block;
extern int proximo_pid;
extern t_pcb* proc_exec;

// comunicaciones.c
// config_kernel_scheduler.c
// kernel_scheduler.c
// planificacion.c
extern t_list* cpus_conectadas;
extern t_list* ios_conectadas;

// planificacion.c
// config_kernel_scheduler.c
// procesos.c
extern pthread_mutex_t mtx_new;
extern pthread_mutex_t mtx_ready;
extern pthread_mutex_t mtx_block;
extern pthread_mutex_t mtx_exec;
extern pthread_mutex_t mtx_lista_procesos;
extern pthread_mutex_t mtx_cpus;
extern pthread_mutex_t mtx_interrupcion;
extern sem_t sem_hay_cpu_libre;
extern sem_t sem_hay_proceso_ready;
extern sem_t sem_hay_proceso_new;
extern sem_t sem_hay_proceso_block;

#endif