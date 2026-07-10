#ifndef CONTEXTO_H_
#define CONTEXTO_H_

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include "utils.h"

typedef struct
{
    uint32_t pc;
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros;

typedef struct
{
    uint32_t id;
    uint32_t base;
    uint32_t limite;
} t_segmento;

typedef struct
{
    t_list *segmentos;
} t_tabla_segmentos;

typedef struct
{
    uint32_t pid;
    t_registros *registros;
    t_tabla_segmentos *tabla_segmentos;
} t_contexto;

t_buffer *serializar_contexto(t_contexto *contexto);
t_contexto *deserializar_contexto(t_buffer *buffer);
void eliminar_contexto(t_contexto *contexto);

#endif