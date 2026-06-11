#include "../include/memoria.h"

void inicializar_memoria_del_sistema (uint32_t tamanio_inicial){
    memoria_sistema->tamanio_total = tamanio_inicial;
    memoria_sistema->tamanio_libre = tamanio_inicial;
    memoria_sistema->lista_huecos = list_create();
    memoria_sistema->lista_memory_sticks = list_create();
    memoria_sistema->lista_global_segmentos = list_create();
    pthread_mutex_init(&memoria_sistema->mutex, NULL);
}


memory_stick_t* inicializar_memory_stick (uint32_t tamanio, int socket){
    memory_stick_t* ms = malloc(sizeof (memory_stick_t));
    ms->tamanio = tamanio;
    ms->socket_ms = socket;
    pthread_mutex_init(&ms->mutex_ms, NULL); 
    return ms;
}

void monitor_agregar_memory_stick_lista (memory_stick_t* ms){
    pthread_mutex_lock(&memoria_sistema->mutex);
    memoria_sistema->tamanio_total += ms->tamanio;
    list_add(memoria_sistema->lista_memory_sticks, ms);
    pthread_mutex_unlock(&memoria_sistema->mutex);
}

void ejecutar_rutina_compactacion(){
    pthread_mutex_lock(&memoria_sistema->mutex);
    list_sort(memoria_sistema->lista_global_segmentos, comparar_bases_segmentos);
    uint32_t puntero_aux_base = 0;
    int cantidad_segmentos = list_size(memoria_sistema->lista_global_segmentos);
    for(int i = 0; i<cantidad_segmentos; i++){

    }
}

//castea a segmento_t(dado que debe ser void el argumento para usarlo en list sort)
bool comparar_bases_segmentos(void* un_segmento, void* otro_segmento) {
    return ((segmento_t*) un_segmento)->base < ((segmento_t*) otro_segmento)->base;
}