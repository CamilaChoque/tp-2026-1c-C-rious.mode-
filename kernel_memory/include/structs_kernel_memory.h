#ifndef STRUCTS_KERNEL_MEMORY_H
#define STRUCTS_KERNEL_MEMORY_H

#include "../../utils/include/utils.h"


typedef struct
{
    uint32_t pid;
    t_registros registros;
    t_list *instrucciones;
    t_list *tabla_de_segmentos; //lista de segmentos

} t_pcb_memoria;

typedef struct
{
    uint32_t id_segmento;
    uint32_t pid;
    uint32_t base;
    uint32_t tamanio;
    //uint32_t limite; teniendo tamaño no hace falta
} segmento_t;


typedef struct
{
    int socket_ms;
    uint32_t base;
    uint32_t tamanio;
    pthread_mutex_t mutex_ms;
    //uint32_t limite;
} memory_stick_t;

typedef struct {
	uint32_t tamanio_total;
	uint32_t tamanio_libre;
    t_list* lista_huecos;
    t_list* lista_global_segmentos;
    t_list* lista_memory_sticks; 
    pthread_mutex_t mutex;
} memoria_t;

typedef struct
{
    uint32_t base;
    uint32_t tamanio;

} hueco_t;



#endif