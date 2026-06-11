#ifndef MEMORIA_H
#define MEMORIA_H

#include "kernel_memory.h"

memoria_t* inicializar_memoria_del_sistema (uint32_t tamanio_inicial);
memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket);
void monitor_agregar_memory_stick_lista (memory_stick_t* ms);
hueco_t* crear_hueco(uint32_t base, uint32_t tamanio);
void destruir_hueco(void* hueco); 
void consolidar_huecos();

void ejecutar_rutina_compactacion();
bool comparar_bases_segmentos (void* un_segmento, void* otro_segmento); 
bool comparar_bases_huecos (void* un_hueco, void* otro_hueco);
memory_stick_t* obtener_stick_de_direccion (uint32_t dir_fisica);

#endif