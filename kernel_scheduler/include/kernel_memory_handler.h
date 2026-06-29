#ifndef KERNEL_MEMORY_HANDLER_H_
#define KERNEL_MEMORY_HANDLER_H_

#include "handlers.h"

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

void *atender_memoria(void *arg);

void evaluar_el_siguiente_desuspendido();

#endif