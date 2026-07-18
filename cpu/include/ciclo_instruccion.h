#ifndef CICLO_INSTRUCCION_H_
#define CICLO_INSTRUCCION_H_

#include <commons/string.h>
#include "../../utils/include/utils.h"
#include "../../utils/include/serializacion.h"
#include "../../utils/include/contexto.h"
#include "../../utils/include/protocolo.h"
#include "instrucciones.h"
#include "syscalls.h"

extern t_log *logger;
extern bool g_interrupciones_pendientes;
extern int socket_kernel_memory;
extern t_registros *g_registros_cpu;
extern pthread_mutex_t g_mx_interrupciones;
extern bool g_cpu_ocupada;
extern sem_t sem_contexto;
extern sem_t sem_instruccion_obtenida;
extern char *g_instruccion_a_ejecutar;
extern pthread_mutex_t g_mx_instruccion_a_ejecutar;
extern uint32_t g_pid_en_ejecucion;
extern op_code g_respuesta_por_desalojo;
extern sem_t g_sem_proceso_desalojado;
extern pthread_mutex_t g_mx_respuesta_por_desalojo;
extern pthread_mutex_t g_mx_logg;
extern pthread_mutex_t g_mx_pid_en_ejecucion;

void ejecutar_proceso(void);
void guardar_contexto(void);
void fetch(uint32_t pid, uint32_t pc);
t_instruccion_deserializada *decode(char *instruccion_string);
t_paquete *execute(t_instruccion_deserializada *instruccion_a_ejecutar);
bool chequear_interrupciones(void);
void obtener_contexto_de_ejecucion(uint32_t pid);
void desalojar_proceso(void);

#endif /* CICLO_INSTRUCCION_H_ */