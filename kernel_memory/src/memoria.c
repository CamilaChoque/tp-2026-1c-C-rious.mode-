#include "../include/memoria.h"

void inicializar_memoria_del_sistema (uint32_t tamanio_inicial){
    memoria_sistema.tamanio_total = tamanio_inicial;
    memoria_sistema.tamanio_libre = tamanio_inicial;
    memoria_sistema.lista_huecos = list_create();
    memoria_sistema.lista_memory_sticks = list_create();
    memoria_sistema.lista_global_segmentos = list_create();
    pthread_mutex_init(&memoria_sistema.mutex, NULL);
}

void monitor_agregar_memoria_total (uint32_t memoria_a_agregar){
    pthread_mutex_lock(&memoria_sistema.mutex);
    memoria_sistema.tamanio_total += memoria_a_agregar;
    pthread_mutex_unlock(&memoria_sistema.mutex);
}

memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket){
    memory_stick_t* ms = malloc(sizeof (memory_stick_t));
    ms->tamanio = tamanio;
    ms->socket_ms = socket;
    pthread_mutex_init(&ms->mutex_ms, NULL); 
    return ms;
}

void monitor_agregar_memory_stick_lista (memory_stick_t* ms){
    pthread_mutex_lock(&memoria_sistema.mutex);
    list_add(memoria_sistema.lista_memory_sticks, ms);
    pthread_mutex_unlock(&memoria_sistema.mutex);
}