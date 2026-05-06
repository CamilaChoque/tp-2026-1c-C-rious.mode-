#ifndef EVALUACIONES_H_
#define EVALUACIONES_H_

#include "../../utils/include/utils.h"
#include "estructuras.h"
#include "config_kernel_scheduler.h" 

bool en_io_sleep(void* arg);
bool en_io_stdin(void* arg);
bool en_io_stdout(void* arg);
bool esta_disponible_cpu(void* arg);
bool esta_disponible_io(void* arg);
char* cod_op_a_string(op_code cod_op);

t_pcb* extraer_proceso_por_pid(t_list* lista, int pid_buscado, pthread_mutex_t* mutex);
t_pcb* extraer_proceso_por_operacion(op_code operacion);
t_pcb* extraer_proceso_por_mutex(t_syscall_mutex* mutex);
t_cpu* extraer_cpu(t_list* lista, int socket_buscado);
#endif