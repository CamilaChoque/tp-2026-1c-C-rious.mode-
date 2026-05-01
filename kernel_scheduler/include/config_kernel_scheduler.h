#ifndef CONFIG_KERNEL_SCHEDULER_H_
#define CONFIG_KERNEL_SCHEDULER_H_

#include <stdlib.h>
#include <signal.h>
#include <commons/log.h>
#include <commons/config.h>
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

extern t_list* cpus_conectadas;
extern t_list* ios_conectadas;

extern pthread_mutex_t mtx_new;
extern pthread_mutex_t mtx_ready;
extern pthread_mutex_t mtx_block;
extern pthread_mutex_t mtx_exec;
extern pthread_mutex_t mtx_lista_procesos; //pregunta:que hace?
extern pthread_mutex_t mtx_cpus;
extern pthread_mutex_t mtx_interrupcion;
extern sem_t sem_hay_cpu_libre;
extern sem_t sem_hay_proceso_ready;
extern sem_t sem_hay_proceso_new;
extern sem_t sem_hay_proceso_block;


t_config* obtener_config();
t_log* iniciar_logger();
int handshake_kernel_memory(t_log *logger, char *ip, char *puerto_kernel_memory);
void inicializar(char* path_proceso_inicial);

#endif