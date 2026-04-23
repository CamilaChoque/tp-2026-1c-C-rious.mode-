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
    uint32_t pid;
    t_registros *registros;
} t_contexto;

t_buffer *serializar_contexto(t_contexto *contexto);
t_contexto *deserializar_contexto(t_buffer *buffer);

#endif /* CONTEXTO_H_ */