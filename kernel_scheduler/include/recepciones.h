#ifndef RECEPCIONES_H_
#define RECEPCIONES_H_

#include "../../utils/include/utils.h"
#include "../include/config_kernel_scheduler.h"

extern t_list *l_mutex_syscall;
extern sem_t sem_proceso_creado;

typedef struct
{
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t tamanio;
} t_cxt_memoria;
typedef struct
{
    uint32_t pid;
    uint32_t direc_fisica;
    uint32_t tamanio;
}t_cxt_std;

typedef struct{
    uint32_t pid;
    uint8_t tiempo;
}t_cxt_sleep;
typedef struct
{
    uint32_t pid;
    char *path_intrucciones;
    uint32_t prioridad;
}t_cxt_init;

typedef struct
{
    u_int32_t pid;
    char* bytes;
}t_pedido_io_stdout;
typedef struct
{
    u_int32_t pid;
    uint32_t direc_fisica;
    char* caracteres_leidos;
}t_pedido_km;

t_cxt_std *recv_contexto_std(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_alloc(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_free(int socket_cliente);
t_cxt_sleep *recv_contexto_sleep(int socket_cliente);
t_cxt_init *recv_contexto_init(int socket_cliente);
t_mutex *recv_contexto_mutex(int socket_cliente);
uint32_t recv_pid(int socket_cliente);
char *recv_string(int socket_cliente);

#endif
