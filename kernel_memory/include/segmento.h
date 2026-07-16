#ifndef SEGMENTO_H
#define SEGMENTO_H

#include "memoria.h"
#include "kernel_memory.h"



hueco_t* buscar_hueco_libre(uint32_t tamanio);
void reservar_hueco(hueco_t* hueco, uint32_t tamanio);
segmento_t* crear_estructura_segmento(uint32_t pid, uint32_t id_segmento, uint32_t base, uint32_t tamanio);
void agregar_segmento_a_tabla(t_pcb_memoria* proceso, segmento_t* segmento);
void agregar_segmento_lista_global(segmento_t* segmento);
void actualizar_memoria_libre(uint32_t tamanio);
hueco_t* buscar_hueco_best_fit(uint32_t tamanio);
hueco_t* buscar_hueco_worst_fit(uint32_t tamanio);
segmento_t* buscar_segmento_por_id(t_pcb_memoria* proceso, uint32_t id_segmento);
void eliminar_segmento_lista_global(segmento_t* segmento);
void liberar_memoria(uint32_t tamanio);
void crear_segmento(int socket_kernel_scheduler, uint32_t pid, uint32_t id_segmento,uint32_t tamanio);
void eliminar_segmento(int socket_kernel_scheduler, uint32_t pid, uint32_t id_segmento);
void eliminar_segmento_lista_local(segmento_t* segmento, t_pcb_memoria* pcb);
void debug_huecos();



#endif