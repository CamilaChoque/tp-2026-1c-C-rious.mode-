#ifndef MEMORIA_H
#define MEMORIA_H

#include "kernel_memory.h"

void inicializar_memoria_del_sistema (uint32_t tamanio_inicial);
void monitor_agregar_memoria_total (uint32_t memoria_a_agregar);

#endif