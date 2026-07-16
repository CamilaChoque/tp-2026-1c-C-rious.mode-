#ifndef STRUCTS_KERNEL_MEMORY_H
#define STRUCTS_KERNEL_MEMORY_H

#include "../../utils/include/utils.h"
#include <commons/bitarray.h>

typedef struct
{
    uint32_t pid;
    t_registros* registros;
    t_list *instrucciones;
    t_list *tabla_de_segmentos; //lista de segmentos
    pthread_mutex_t mutex_t_pcb_memoria;
} t_pcb_memoria;

typedef struct
{
    uint32_t pid;
    uint32_t id_segmento;
    uint32_t base;
    uint32_t tamanio;
    bool esta_en_swap;
    uint32_t cantidad_bloques_swap;
    uint32_t* bloques_swap; //para arreglo dinamico si es que ocupa mas de un bloque de swap
    pthread_mutex_t mutex_segmento;
} segmento_t;

typedef struct
{
    int socket_cpu;
    pthread_mutex_t mutex_cpu;
    uint32_t cpuID;
} cpu_t;

typedef struct
{
    int socket_ms;
    uint32_t memory_stick_id;
    char* ip;
    char* puerto;
    uint32_t base;
    uint32_t tamanio;
    pthread_mutex_t mutex_ms;
    bool estaActivo;
    sem_t sem_respuesta;
    void* buffer;
    uint32_t bytes_leidos;
} memory_stick_t;

typedef struct 
{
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

typedef struct
{
    int socket_swap;
    uint32_t tamanio_bloque;
    uint32_t tamanio_swap;
    uint32_t cantidad_bloques;
    t_bitarray *bitmap_bloques;
    pthread_mutex_t mutex_bitmap; 
    pthread_mutex_t mutex_envio;
} swap_t;


#endif