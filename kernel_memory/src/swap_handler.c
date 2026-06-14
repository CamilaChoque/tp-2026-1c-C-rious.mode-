#include "../include/handlers.h"
#include <math.h>

void inicializar_swap(uint32_t tamanio_bloque, uint32_t tamanio_swap){
    swap = malloc(sizeof(swap_t));
    if(swap == NULL){
        log_error(logger, "fallo el malloc del swap");
        exit(1);
    }

    swap->tamanio_bloque = tamanio_bloque;
    swap->tamanio_swap = tamanio_swap;
    swap->cantidad_bloques = tamanio_swap / tamanio_bloque;
    /*if (tamanio_swap % tamanio_bloque != 0) {
        uint32_t bytes_desperdiciados = tamanio_swap % tamanio_bloque;
        log_warning(logger, "Configuración ineficiente: El tamaño del SWAP (%d) no es múltiplo perfecto del bloque (%d).", tamanio_swap, tamanio_bloque);
        log_warning(logger, "Se desperdiciarán %d bytes de espacio", bytes_desperdiciados);
    }*/
    pthread_mutex_init(&swap->mutex_bitmap, NULL);
    //ceil para asegurarse la ultima parte, size_t porque lo pide bitarray, divido en 8 para que sean bytes
    size_t tamanio = (size_t) ceil( swap->cantidad_bloques / 8.0);
    //hago calloc para que inicialice todos en 1(indicando que estan libres)
    char* memoria_bitmap = calloc(1, tamanio);
    if (memoria_bitmap == NULL) {
        log_error(logger, "Fallo al reservar memoria para el Bitmap.");
        exit(1);
    }
    swap->bitmap_bloques = bitarray_create_with_mode (memoria_bitmap, tamanio, LSB_FIRST);
}