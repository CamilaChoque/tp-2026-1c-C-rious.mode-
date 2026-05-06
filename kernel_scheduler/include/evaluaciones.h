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

void* extraer_elemento(t_list* lista,bool(*condicion)(void*,void*),void* valor_buscado);
void* por_operacion(t_pcb* proceso, op_code operacion);
void* por_mutex(t_pcb* proceso,t_syscall_mutex mutex);
void* por_pid(t_pcb* proceso,int pid_buscado);
void* por_cpu(t_cpu* cpu, int socket_buscado);

#endif