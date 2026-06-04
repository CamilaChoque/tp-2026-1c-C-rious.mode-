#ifndef STRUCTS_KERNEL_MEMORY_H
#define STRUCTS_KERNEL_MEMORY_H

#include "../../utils/include/utils.h"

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
    tabla_de_segmentos_t * tabla_de_segmentos; //lista de segmentos

} t_pcb_memoria;

typedef struct
{
    uint32_t base;
    uint32_t limite;

} segmento_t;

typedef struct 
{
    segmento_t segmento;
    tabla_de_segmentos_t *siguiente;

} tabla_de_segmentos_t

typedef struct
{
    uint32_t tamanio;
    int socket_ms;
    memory_stick_t *siguiente;

} memory_stick_t

typedef struct {
	uint32_t tamanio_total;
	uint32_t tamanio_libre;
    pthread_mutex_t mutex;
} memoria_t;



#endif