#define CPU_HANDLER_H_
#define CPU_HANDLER_H_

#include "admin_mutex.h"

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

void *atender_cpu(void *arg);
t_mutex *recv_contexto_mutex(int socket_cliente);
t_cxt_std *recv_contexto_std(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_alloc(int socket_cliente);
t_cxt_memoria *recv_cxt_mem_free(int socket_cliente);
t_cxt_sleep *recv_contexto_sleep(int socket_cliente);
t_cxt_init *recv_contexto_init(int socket_cliente);


#endif