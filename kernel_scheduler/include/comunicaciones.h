#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"
#include "estructuras.h"
#include "procesos.h"
#include "admin_mutex.h"

extern t_list *l_mutex_syscall;
extern sem_t sem_proceso_creado;


extern int socket_cpu;
extern int socket_io;
extern uint32_t pid_a_buscar;
extern int socket_a_buscar;

void *atender_cliente(void *arg);
void *atender_io(void *arg);

void aceptar_conexion(int socket_cliente);
void iniciar_detencion_cpu(void (*operacion)(void*));
void finalizar_procesos();



//uint32_t recv_pid(int socket_cliente);
//char *recv_string(int socket_cliente);



void cargar_paquete_stdin(t_paquete *paquete, void *arg);
void cargar_paquete_sleep(t_paquete *paquete, void *arg);
void enviar_interrupcion(t_cpu *cpu_trabajando, op_code operacion);
void enviar_desalojo_compactacion(void* arg);
void enviar_desalojo_corrupcion(void* arg);
void enviar_pid(t_cpu *cpu_disponible, t_pcb *proceso);

void atender_siguiente_en_espera(op_code peticion);

#endif
