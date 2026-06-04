#include "../include/memoria.h"

void inicializar_memoria_del_sistema (uint32_t tamanio_inicial){
    memoria_sistema.tamanio_total = tamanio_inicial;
    memoria_sistema.tamanio_libre = tamanio_inicial;
    pthread_mutex_init(&memoria_sistema.mutex, NULL);
}

void monitor_agregar_memoria_total (uint32_t memoria_a_agregar){
    pthread_mutex_lock(&memoria_sistema.mutex);
    memoria_sistema.tamanio_total += memoria_a_agregar;
    pthread_mutex_unlock(&memoria_sistema.mutex);
}