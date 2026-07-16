#ifndef KERNEL_SCHEDULER_HANDLER_H_
#define KERNEL_SCHEDULER_HANDLER_H_

#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include "../../utils/include/contexto.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/utils.h"
#include "ciclo_instruccion.h"

extern t_log *logger;

extern bool g_cpu_ocupada;
extern t_registros *g_registros_cpu;
extern uint32_t g_pid_en_ejecucion;
extern bool g_interrupciones_pendientes;
extern pthread_mutex_t g_mx_estado_cpu;
extern pthread_mutex_t g_mx_interrupciones;
extern sem_t sem_contexto;
extern int socket_kernel_scheduler;
extern op_code g_respuesta_por_desalojo;
extern sem_t g_sem_proceso_desalojado;
extern pthread_mutex_t g_mx_respuesta_por_desalojo;
extern pthread_mutex_t g_mx_logg;
extern pthread_mutex_t g_mx_pid_en_ejecucion;

void kernel_scheduler_handler(void);
void recibir_interrupcion(int socket);

#endif /* KERNEL_SCHEDULER_HANDLER_H_ */