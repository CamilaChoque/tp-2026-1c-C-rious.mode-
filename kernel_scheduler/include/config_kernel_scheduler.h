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
extern char* planification_algorithm;
extern char** queue_algorithms;
extern char* queue_preemption;
extern int cantidad_de_colas;
extern int rr_quantum;
extern int suspension_timeout;

extern uint32_t pid_global;

//Esto no esta en el utils.h? Ysaac: no los encontre, esto igual esta desde el check1, creo que el unico que hay es el logger y en utils.c
extern t_config *config;
extern t_log_level log_level;

extern pthread_t h_memory;

extern t_queue* cola_new;
extern t_queue** colas_ready;
extern t_queue** colas_desalojados_compactacion;
extern t_queue* cola_desalojados_corrupcion;

extern t_list* l_susp_ready;
extern t_list* l_block;
extern t_list* l_exec;

extern t_list* cpus_conectadas;
extern t_list* ios_conectadas;
extern t_list* pid_susp_evaluados;
extern t_list* lista_global_mutex; // Se debe inizializar en la funcion inicializar()

extern pthread_mutex_t mtx_new;
extern pthread_mutex_t mtx_ready;
extern pthread_mutex_t mtx_susp_ready;
extern pthread_mutex_t mtx_block;
extern pthread_mutex_t mtx_susp_block;
extern pthread_mutex_t mtx_exec;
extern pthread_mutex_t mtx_desalojados;
extern pthread_mutex_t mtx_desalojados_corrupcion;
extern pthread_mutex_t mtx_cpus;
extern pthread_mutex_t mtx_ios;
extern pthread_mutex_t mtx_interrupcion;
extern pthread_mutex_t mtx_mutex; //preguntar si este es igual que interrupcion. por ahora solo lo uso para syscall_mutex_create, por eso
extern pthread_mutex_t mtx_pid_nuevo;
extern pthread_mutex_t mtx_fin_programa;
extern pthread_mutex_t* mtx_colas_ready;
extern pthread_mutex_t* mtx_colas_desalojados;
extern pthread_mutex_t mtx_socket_memoria;
extern pthread_mutex_t mtx_los_evaluados;
extern pthread_mutex_t mtx_peor_prioridad; 


extern sem_t sem_hay_cpus_libre;
extern sem_t sem_hay_proceso_ready;
extern sem_t sem_hay_proceso_new;
extern sem_t sem_hay_proceso_block;
extern sem_t sem_permitir_planificacion_CP;
extern sem_t sem_permitir_planificacion_LP;
extern sem_t sem_proceso_creado;


t_config* obtener_config(char* archivo_config);
t_log* iniciar_logger();
int handshake_kernel_memory(t_log *logger, char *ip, char *puerto_kernel_memory);
void inicializar(char* config, char* path_proceso_inicial);
void crear_colas_multinivel();
void inicializar_semaforos();
void liberar_semaforos();
void inicializar_mutex();
void liberar_mutex();
void liberar_configuraciones();
void liberar_estructuras();

void destruir_mutex_particular(void *arg);
void destruir_cpu_particular(void *arg); //tiene cpu->mtx integrada
void destruir_io_particular(void *arg);
#endif