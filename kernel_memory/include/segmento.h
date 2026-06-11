#ifndef MEMORIA_H
#define MEMORIA_H

#include "kernel_memory.h"



hueco_t* buscar_hueco_libre(uint32_t tamanio);
void reservar_hueco(hueco_t* hueco, uint32_t tamanio);
hueco_t* crear_hueco(uint32_t base, uint32_t tamanio);
void destruir_hueco(void* hueco); 
segmento_t* crear_estructura_segmento(uint32_t id_segmento, uint32_t base, uint32_t tamanio);
void agregar_segmento_a_tabla(t_pcb_memoria* proceso, segmento_t* segmento);


#endif