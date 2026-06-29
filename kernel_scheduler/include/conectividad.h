#ifndef CONECTIVIDAD_H_
#define CONECTIVIDAD_H_

#include "../include/config_kernel_scheduler.h"

extern t_list *l_mutex_syscall;

extern int socket_cpu;
extern int socket_io;
extern uint32_t pid_a_buscar;
extern int socket_a_buscar;

void *atender_cliente(void *arg);

void aceptar_conexion(int socket_cliente);







#endif
