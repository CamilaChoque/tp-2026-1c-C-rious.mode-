#ifndef SYSCALLS_H_
#define SYSCALLS_H_

#include <stdlib.h>
#include <commons/string.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/protocolo.h"
#include "../../utils/include/contexto.h"
#include "registros.h"

extern int socket_kernel_scheduler;
extern uint32_t g_pid_en_ejecucion;
extern t_registros *g_registros_cpu;

t_paquete *pedir_syscall_mutex(char *mutex_nombre, op_code codigo_syscall_mutex);
t_paquete *ejecutar_mutex_create(char *nombre_mutex);
t_paquete *ejecutar_mutex_lock(char *nombre_mutex);
t_paquete *ejecutar_mutex_unlock(char *nombre_mutex);
t_paquete *ejecutar_mem_alloc(char *id_segmento, char *segmento_size);
t_paquete *ejecutar_mem_free(char *id_segmento);
t_paquete *ejecutar_sleep(char *tiempo);
t_paquete *pedir_syscall_io(char *registro_direccion_logica, char *registro_size, op_code codigo_syscall_io);
t_paquete *ejecutar_stdout(char *registro_direccion_logica, char *registro_size);
t_paquete *ejecutar_stdin(char *registro_direccion_logica, char *registro_size);
t_paquete *ejecutar_init_proc(char *archivo_instrucciones, char *prioridad);
t_paquete *ejecutar_exit(void);

#endif /* SYSCALLS_H_ */
