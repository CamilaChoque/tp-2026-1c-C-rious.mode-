#ifndef SYSCALLS_H_
#define SYSCALLS_H_

#include <stdlib.h>
#include <commons/string.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/contexto.h"

extern int socket_kernel_scheduler;
extern uint32_t g_pid_en_ejecucion;
extern t_registros *g_registros_cpu;

void execute_mutex_create(char *nombre_mutex);
void execute_mutex_lock(char *nombre_mutex);
void execute_mutex_unlock(char *nombre_mutex);
void execute_mem_alloc(char *id_segmento, char *segmento_size);
void execute_mem_free(char *id_segmento);
void execute_sleep(char *tiempo);
void execute_stdout(char *registro_direccion_logica, char *registro_size);
void execute_stdin(char *registro_direccion_logica, char *registro_size);
void execute_init_proc(char *archivo_instrucciones, char *prioridad);
void execute_exit(void);

#endif /* SYSCALLS_H_ */
