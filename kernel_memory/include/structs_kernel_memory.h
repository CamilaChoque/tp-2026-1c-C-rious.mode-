#ifndef STRUCTS_KERNEL_MEMORY_H
#define STRUCTS_KERNEL_MEMORY_H

#include "../../utils/include/utils.h"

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
   // void *tabla_segmentos;
} t_pcb_memoria;

typedef struct
{
    uint32_t pid;
    t_registros *registros;
} t_contexto;


#endif