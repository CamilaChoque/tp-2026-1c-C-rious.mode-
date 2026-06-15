#include "../include/handlers.h"

void inicializar_swap(int socket_cliente, uint32_t tamanio_bloque, uint32_t tamanio_swap){
    swap = malloc(sizeof(swap_t));
    if(swap == NULL){
        log_error(logger, "fallo el malloc del swap");
        exit(1);
    }
    swap->socket_swap = socket_cliente;
    swap->tamanio_bloque = tamanio_bloque;
    swap->tamanio_swap = tamanio_swap;
    swap->cantidad_bloques = tamanio_swap / tamanio_bloque;
    /*if (tamanio_swap % tamanio_bloque != 0) {
        uint32_t bytes_desperdiciados = tamanio_swap % tamanio_bloque;
        log_warning(logger, "Configuración ineficiente: El tamaño del SWAP (%d) no es múltiplo perfecto del bloque (%d).", tamanio_swap, tamanio_bloque);
        log_warning(logger, "Se desperdiciarán %d bytes de espacio", bytes_desperdiciados);
    }*/
    pthread_mutex_init(&swap->mutex_bitmap, NULL);
    //el +7 es para asegurarse que la division entera siempre de un resultado techo comparado con la division real, size_t porque lo pide bitarray, divido en 8 para que sean bytes
    size_t tamanio = (size_t) (swap->cantidad_bloques + 7) / 8;
    //hago calloc para que inicialice todos en 0 (indicando que estan libres)
    char* memoria_bitmap = calloc(1, tamanio);
    if (memoria_bitmap == NULL) {
        log_error(logger, "Fallo al reservar memoria para el Bitmap.");
        exit(1);
    }
    swap->bitmap_bloques = bitarray_create_with_mode (memoria_bitmap, tamanio, LSB_FIRST);
}

void eliminar_swap(){
    pthread_mutex_destroy(&swap->mutex_bitmap);
    bitarray_destroy(swap->bitmap_bloques);
    close(swap->socket_swap);
    free(swap);
}

bool escribir_bloque_swap(uint32_t numero_bloque, uint32_t tamanio_datos, void* datos){
    t_paquete *paquete = crear_paquete(ESCRITURA_SWAP);
    paquete->buffer = crear_buffer(tamanio_datos + 2*sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, numero_bloque);
    agregar_string_a_buffer(paquete->buffer, tamanio_datos, (char *) datos);
    enviar_paquete(paquete, swap->socket_swap);

    op_code codigo = recibir_operacion(swap->socket_swap);
    return codigo==CONFIRMACION_ESCRITURA_SWAP;
}

void enviar_bloques_a_swap(segmento_t* segmento, void *buffer){
    //obtengo el numero entero (redondeado hacia arriba) de en cuantos bloques entra el segmento
    uint32_t cant_bloques = (segmento->tamanio + swap->tamanio_bloque - 1) / swap->tamanio_bloque;
    //creo el array dinamico de los bloques_swap, a los que se les ira asignando los respectivos bloques despues
    segmento->bloques_swap = malloc(cant_bloques * sizeof(uint32_t));
    if (segmento->bloques_swap == NULL) {
        log_error(logger, "Error al asignar memoria para bloques_swap");
        exit(1);
    }
    //asigna al campo del segmento
    segmento->cantidad_bloques_swap = cant_bloques;


}