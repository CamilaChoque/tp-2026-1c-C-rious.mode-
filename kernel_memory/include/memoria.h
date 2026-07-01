#ifndef MEMORIA_H
#define MEMORIA_H

#include "segmento.h"
#include "kernel_memory.h"

memoria_t* inicializar_memoria_del_sistema (uint32_t tamanio_inicial);
memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket, char* ip, uint32_t puerto);
void monitor_agregar_memory_stick_lista (memory_stick_t* ms);
void enviar_ms_a_cpu(uint32_t tamanio, int cantidad_sticks);
hueco_t* crear_hueco(uint32_t base, uint32_t tamanio);
void destruir_hueco(void* hueco); 
void consolidar_huecos();

void ejecutar_rutina_compactacion();
void actualizar_tabla_segmento_local(uint32_t pid, uint32_t id, uint32_t base, uint32_t tamanio);
bool comparar_bases_segmentos (void* un_segmento, void* otro_segmento); 
bool comparar_bases_huecos (void* un_hueco, void* otro_hueco);
void enviar_plug_memory_stick(memory_stick_t* ms);
#endif
