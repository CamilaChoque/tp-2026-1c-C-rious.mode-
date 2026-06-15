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

void enviar_segmento_a_swap(segmento_t* segmento, void *buffer){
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

    //variables contadores para modificar en cada iteracion
    uint32_t bloques_restantes = cant_bloques;
    uint32_t indice_bloque_actual = 0;
    uint32_t desplazamiento_buffer = 0;
    int tamanio_bitmap = bitarray_get_max_bit(swap->bitmap_bloques);

    while (bloques_restantes > 0) {
        int posicion_libre_swap = -1;

        pthread_mutex_lock(&swap->mutex_bitmap);
        //busca un bit libre en el bitarray y lo setea como ocupado
        for (int i = 0; i < tamanio_bitmap; i++) {
            if (bitarray_test_bit(swap->bitmap_bloques, i)) {
                bitarray_set_bit(swap->bitmap_bloques, i);
                posicion_libre_swap = i;
                break;
            }
        }
        pthread_mutex_unlock(&swap->mutex_bitmap);

        if (posicion_libre_swap == -1) {
            log_error(logger, "Error: No hay bloques libres en Swap.\n");
            break; 
        }

        //pone un tamanio a escribir = a 1 bloque si hay mas, < a 1 bloque si no hay mas bloques
        uint32_t tamanio_a_escribir;
        if(bloques_restantes == 1) tamanio_a_escribir = segmento->tamanio - desplazamiento_buffer;
        else tamanio_a_escribir = swap->tamanio_bloque;

        if (!escribir_bloque_swap((uint32_t) posicion_libre_swap,  tamanio_a_escribir, buffer + desplazamiento_buffer)) {
            log_error(logger, "Error al escribir en el bloque %d de Swap\n", posicion_libre_swap);
        }

        //indica bloque de swap en el que se encuentra lo escrito
        segmento->bloques_swap[indice_bloque_actual] = posicion_libre_swap;
        
        desplazamiento_buffer += tamanio_a_escribir;
        indice_bloque_actual++;
        bloques_restantes--;
    }
    segmento->esta_en_swap = true;
    hueco_t *nuevo_hueco = crear_hueco(segmento->base, segmento->tamanio);
    pthread_mutex_lock(&memoria_sistema->mutex);
    list_add(memoria_sistema->lista_huecos, nuevo_hueco);
    pthread_mutex_unlock(&memoria_sistema->mutex);
}

bool leer_bloque_swap (uint32_t numero_bloque, uint32_t bytes_a_leer, void* buffer){
    enviar_paquete_con_pid(swap->socket_swap, LECTURA_SWAP, numero_bloque);

    op_code codigo = recibir_operacion(swap->socket_swap);
    if (cod_op_respuesta != FINALIZACION_LECTURA_SWAP) return false;

    t_buffer* buffer_paquete = crear_buffer(swap->tamanio_bloque + uint32_t);
    uint32_t tamanio_datos;
    char* datos_recibidos = leer_string_de_buffer(buffer_paquete, &tamanio_datos);
    liberar_buffer(buffer_paquete);

    memcpy(buffer, datos_recibidos, bytes_a_leer);
    free(datos_recibidos);
    return true;
}

