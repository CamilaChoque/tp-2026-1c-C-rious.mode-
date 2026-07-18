#include "../include/handlers.h"

void inicializar_swap(int socket_cliente, uint32_t tamanio_bloque, uint32_t tamanio_swap){
    pthread_mutex_lock(&mutex_swap_global);
    swap = malloc(sizeof(swap_t));
    if(swap == NULL){
        log_error(logger, "fallo el malloc del swap");
        exit(1);
    }
    swap->socket_swap = socket_cliente;
    swap->tamanio_bloque = tamanio_bloque;
    swap->tamanio_swap = tamanio_swap;
    swap->cantidad_bloques = tamanio_swap / tamanio_bloque;
    pthread_mutex_init(&swap->mutex_envio, NULL);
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
    pthread_mutex_unlock(&mutex_swap_global);
    log_debug(logger, "Inicializo la estructura de swap");
}

void eliminar_swap(){
    pthread_mutex_destroy(&swap->mutex_bitmap);
    pthread_mutex_destroy(&swap->mutex_envio);
    bitarray_destroy(swap->bitmap_bloques);
    close(swap->socket_swap);
    free(swap);
    pthread_mutex_destroy(&mutex_swap_global);
}

bool escribir_bloque_swap(uint32_t numero_bloque, uint32_t tamanio_datos, void* datos){
    t_paquete *paquete = crear_paquete(ESCRITURA_SWAP);
    paquete->buffer = crear_buffer(tamanio_datos + 2*sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, numero_bloque);
    agregar_string_a_buffer(paquete->buffer, tamanio_datos, (char *) datos);
    pthread_mutex_lock(&swap->mutex_envio);
    enviar_paquete(paquete, swap->socket_swap);
    op_code codigo = recibir_operacion(swap->socket_swap);
    pthread_mutex_unlock(&swap->mutex_envio);
    eliminar_paquete(paquete);
    return codigo==CONFIRMACION_ESCRITURA_SWAP;
}

void enviar_segmento_a_swap(segmento_t* segmento, void *buffer){
    pthread_mutex_lock(&mutex_swap_global);
    //obtengo el numero entero (redondeado hacia arriba) de en cuantos bloques entra el segmento
    uint32_t cant_bloques = (segmento->tamanio + swap->tamanio_bloque - 1) / swap->tamanio_bloque;
    //creo el array dinamico de los bloques_swap, a los que se les ira asignando los respectivos bloques despues
    pthread_mutex_lock(&segmento->mutex_segmento);
    segmento->bloques_swap = malloc(cant_bloques * sizeof(uint32_t));
    if (segmento->bloques_swap == NULL) {
        pthread_mutex_unlock(&segmento->mutex_segmento);
        log_error(logger, "Error al asignar memoria para bloques_swap");
        exit(1);
    }
    //asigna al campo del segmento
    segmento->cantidad_bloques_swap = cant_bloques;
    pthread_mutex_unlock(&segmento->mutex_segmento);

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
            if (!bitarray_test_bit(swap->bitmap_bloques, i)) {
                bitarray_set_bit(swap->bitmap_bloques, i);
                posicion_libre_swap = i;
                break;
            }
        }
        pthread_mutex_unlock(&swap->mutex_bitmap);

        if (posicion_libre_swap == -1) {
            log_error(logger, "Error: No hay bloques libres en Swap");
            break; 
        }

        //pone un tamanio a escribir = a 1 bloque si hay mas, < a 1 bloque si no hay mas bloques
        uint32_t tamanio_a_escribir;
        if(bloques_restantes == 1) tamanio_a_escribir = segmento->tamanio - desplazamiento_buffer;
        else tamanio_a_escribir = swap->tamanio_bloque;

        if (!escribir_bloque_swap((uint32_t) posicion_libre_swap,  tamanio_a_escribir, buffer + desplazamiento_buffer)) {
            log_error(logger, "Error al escribir en el bloque %d de Swap", posicion_libre_swap);
        }
        pthread_mutex_lock(&segmento->mutex_segmento);
        //indica bloque de swap en el que se encuentra lo escrito
        segmento->bloques_swap[indice_bloque_actual] = posicion_libre_swap;
        pthread_mutex_unlock(&segmento->mutex_segmento);
        
        desplazamiento_buffer += tamanio_a_escribir;
        indice_bloque_actual++;
        bloques_restantes--;
    }
    pthread_mutex_unlock(&mutex_swap_global);
    pthread_mutex_lock(&segmento->mutex_segmento);
    log_debug(logger, "Se escribieron todos los bloques del segmento en swap");
    segmento->esta_en_swap = true;
    hueco_t *nuevo_hueco = crear_hueco(segmento->base, segmento->tamanio);
    pthread_mutex_unlock(&segmento->mutex_segmento);
    pthread_mutex_lock(&memoria_sistema->mutex);
    pthread_mutex_lock(&segmento->mutex_segmento);
    memoria_sistema->tamanio_libre += segmento->tamanio;
    pthread_mutex_unlock(&segmento->mutex_segmento);
    list_add(memoria_sistema->lista_huecos, nuevo_hueco);
    pthread_mutex_unlock(&memoria_sistema->mutex);
}

bool leer_bloque_swap (uint32_t numero_bloque, uint32_t bytes_a_leer, void* buffer){
    
    pthread_mutex_lock(&swap->mutex_envio);    
    enviar_paquete_con_pid(swap->socket_swap, LECTURA_SWAP, numero_bloque);
    op_code codigo = recibir_operacion(swap->socket_swap);
    if (codigo != FINALIZACION_LECTURA_SWAP){
        pthread_mutex_unlock(&swap->mutex_envio);
        return false;
    }
    t_buffer* buffer_paquete = obtener_buffer(swap->socket_swap);
    pthread_mutex_unlock(&swap->mutex_envio);

    uint32_t tamanio_datos;
    char* datos_recibidos = leer_string_de_buffer(buffer_paquete, &tamanio_datos);
    liberar_buffer(buffer_paquete);

    //copia lo leido en el buffer del parametro
    memcpy(buffer, datos_recibidos, bytes_a_leer);
    free(datos_recibidos);
    return true;
}

bool traer_segmento_de_swap (segmento_t* segmento){
    void* buffer_segmento = malloc(segmento->tamanio);
    if (buffer_segmento == NULL) {
        log_error(logger, "Error de malloc al intentar desuspender segmento");
        return false;
    }
    uint32_t desplazamiento_buffer = 0;
    pthread_mutex_lock(&mutex_swap_global);

    for (int i = 0; i < segmento->cantidad_bloques_swap; i++) {
        int posicion_swap = segmento->bloques_swap[i];

        // calcula los bytes a leer para evitar leer basura por fragmentación interna en el último bloque
        uint32_t bytes_a_leer;
        if (i == segmento->cantidad_bloques_swap - 1) bytes_a_leer = segmento->tamanio - desplazamiento_buffer;
        else bytes_a_leer = swap->tamanio_bloque;

        if (!leer_bloque_swap((uint32_t) posicion_swap, bytes_a_leer, buffer_segmento + desplazamiento_buffer)){
            free(buffer_segmento);
            log_error(logger, "Error I/O al leer bloque %d de Swap", posicion_swap);
            return false;
        }

        //actualiza el bitmap y cambia el desplazamiento previo a iterar
        pthread_mutex_lock(&swap->mutex_bitmap);
        bitarray_clean_bit(swap->bitmap_bloques, posicion_swap);
        pthread_mutex_unlock(&swap->mutex_bitmap);
        desplazamiento_buffer += bytes_a_leer;
    }
    pthread_mutex_unlock(&mutex_swap_global);
    // actualizo la info del segmento sobre swap
    pthread_mutex_lock(&segmento->mutex_segmento);
    free(segmento->bloques_swap);
    segmento->bloques_swap = NULL;
    segmento->cantidad_bloques_swap = 0;
    segmento->esta_en_swap = false;
    pthread_mutex_unlock(&segmento->mutex_segmento);
    log_debug(logger, "se trajo segmento de swap");

    // busco hueco libre y asigno ese espacio al segmento
    pthread_mutex_lock(&memoria_sistema->mutex);
    hueco_t* hueco_libre = buscar_hueco_libre(segmento->tamanio);
    if(hueco_libre == NULL){
        log_error(logger, "fallo al encontrar un hueco libre");
        pthread_mutex_unlock(&memoria_sistema->mutex);
        return false;
    }
    //actualizo la base del segmento 
    pthread_mutex_lock(&segmento->mutex_segmento);
    segmento->base = hueco_libre->base;
    reservar_hueco(hueco_libre, segmento->tamanio);
    memoria_sistema->tamanio_libre -= segmento->tamanio;
    pthread_mutex_unlock(&segmento->mutex_segmento);
    pthread_mutex_unlock(&memoria_sistema->mutex);
    
    //escribo en el memory stick
    escritura_memory_stick_general_mutex(segmento->pid, segmento->base, segmento->tamanio, buffer_segmento);
    free(buffer_segmento); 
    return true;
}