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

void pedir_syscall_mutex(char *mutex_nombre, op_code codigo_syscall_mutex);
void ejecutar_mutex_create(char *nombre_mutex);
void ejecutar_mutex_lock(char *nombre_mutex);
void ejecutar_mutex_unlock(char *nombre_mutex);
void ejecutar_mem_alloc(char *id_segmento, char *segmento_size);
void ejecutar_mem_free(char *id_segmento);
void ejecutar_sleep(char *tiempo);
void pedir_syscall_io(char *registro_direccion_logica, char *registro_size, op_code codigo_syscall_io);
void ejecutar_stdout(char *registro_direccion_logica, char *registro_size);
void ejecutar_stdin(char *registro_direccion_logica, char *registro_size);
void ejecutar_init_proc(char *archivo_instrucciones, char *prioridad);
void ejecutar_exit(void);

#endif /* SYSCALLS_H_ */
