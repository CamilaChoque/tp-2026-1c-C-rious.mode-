#ifndef CPU_HANDLER_H_
#define CPU_HANDLER_H_

#include "admin_mutex.h"
#include "../include/comunicaciones.h"
#include "../include/config_kernel_scheduler.h" 
#include "../include/estructuras.h"

void *atender_cpu(void *arg);
t_mutex *recv_contexto_mutex(int socket_cliente);
t_cxt_std *recv_contexto_std(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_alloc(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_free(int socket_cliente);
t_cxt_sleep *recv_contexto_sleep(int socket_cliente);
t_cxt_init *recv_contexto_init(int socket_cliente);
void descartar_payload_del_socket(int socket);
t_pcb *atender_syscall_mutex(void(*aplicar_mutex)(t_mutex*),t_cpu *cpu_actual,op_code operacion_pedida); //solo aplicable para create y unlock del mutex
extern bool hay_corrupcion;
//extern bool ks_activo;
//extern pthread_mutex_t mtx_ks_activo;
extern pthread_mutex_t mutex_corrupcion;


#endif