#ifndef MEMORIA_H
#define MEMORIA_H

#include "kernel_memory.h"

void inicializar_memoria_del_sistema (uint32_t tamanio_inicial);
memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket);
void monitor_agregar_memory_stick_lista (memory_stick_t* ms);

#endif