#ifndef EVALUACIONES_H_
#define EVALUACIONES_H_

#include "../../utils/include/utils.h"
#include "comunicaciones.h"

bool en_io_sleep(void* arg);
bool en_io_stdin(void* arg);
bool en_io_stdout(void* arg);
bool esta_disponible_cpu(void* arg);
bool esta_disponible_io(void* arg);
char* cod_op_a_string(op_code cod_op);
bool socket_cpu_encontrado(void* p);
t_pcb* extraer_proceso_por_pid(t_list* lista, int pid_buscado, pthread_mutex_t* mutex);
t_pcb* extraer_proceso_por_operacion(op_code operacion);
#endif