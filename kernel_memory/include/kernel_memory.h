#ifndef KERNEL_H
#define KERNEL_H

#include "../../utils/include/utils.h"
#include "procesos.h"

typedef struct
{
    uint32_t pc;
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros;

typedef struct
{
    uint32_t id;
    uint32_t direccion;
    uint32_t tamanio;
    } t_segmentos;

typedef struct
{
    uint32_t pid;
    t_registros registros;
    t_list *instrucciones;
    void *tabla_segmentos;
} t_pcb_memoria;

typedef struct
{
    uint32_t pid;
    t_registros *registros;
} t_contexto;


extern t_list* lista_procesos;
extern int socket_kernel_scheduler;

//t_config* iniciar_config();
t_config* obtener_config(void);
t_log* iniciar_logger();
void* atender_cliente(void* arg);
void* int_message(void* ptr);
void esperar_clientes(int socket_servidor, t_log* logger);

#endif