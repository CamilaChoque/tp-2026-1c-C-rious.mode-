#include "../include/handlers.h"


/**
 * @brief NO BLOQUEA MUTEX devuelve el ms de la lista que tiene esa direccion fisica
 * 
 * @param dir_fisica 
 * @return memory_stick_t* 
 */
memory_stick_t* obtener_stick_de_direccion (uint32_t dir_fisica){
    for(int i = 0; i < list_size(memoria_sistema->lista_memory_sticks); i++) {
        memory_stick_t* ms = list_get(memoria_sistema->lista_memory_sticks, i);
        if(dir_fisica >= ms->base && dir_fisica < (ms->base + ms->tamanio)) {
            return ms;
        }
    }
    return NULL;
}

/**
 * @brief NO BLOQUEA MUTEX, envia al socket con op_code LEER_DATOS
 * 
 * @param socket 
 * @param pid 
 * @param tamanio_lectura 
 * @param dir_base 
 */
void enviar_lectura_datos(int socket_cliente, uint32_t pid, uint32_t tamanio_lectura, uint32_t dir_base){
    t_buffer *buffer = crear_buffer(sizeof (uint32_t)*3);
    t_paquete *paquete = crear_paquete(LEER_DATOS);

    agregar_uint32_a_buffer(buffer, pid);
    agregar_uint32_a_buffer(buffer, tamanio_lectura);
    agregar_uint32_a_buffer(buffer, dir_base);

    paquete->buffer = buffer;
    enviar_paquete(paquete, socket_cliente);
    eliminar_paquete(paquete);
}

/**
 * @brief NO BLOQUEA MUTEX, recibe el paquete de datos leidos, retorna el sring de los datos leidos 
 * 
 * @param socket_cliente  
 * @param  bytes_leidos 
 * @return void* 
 */
void* recibir_lectura_datos(int socket_cliente, uint32_t* bytes_leidos){
    op_code respuesta = recibir_operacion(socket_cliente);
    if(respuesta != DATOS_LEIDOS){
        log_error(logger, "El op_code de recibir lectura ms es incorrecto. BSOD.");
        //manejar error, queda interpretar si es que se desconecta
        exit(EXIT_FAILURE);
    }
    else{
        t_buffer* buffer = obtener_buffer(socket_cliente);
        uint32_t pid = leer_uint32_de_buffer(buffer);
        uint32_t length_lectura;
        char* datos_leidos = leer_string_de_buffer(buffer, &length_lectura);

        if (bytes_leidos_out != NULL) *bytes_leidos_out = length_lectura;
        liberar_buffer(buffer);
        return datos_leidos;
    }
}

/*
void enviar_peticion_escritura(int socket, uint32_t offset, uint32_t size, void* buffer) {
    t_paquete* paquete = crear_paquete(PETICION_ESCRITURA);
    agregar_a_paquete(paquete, &offset, sizeof(uint32_t));
    agregar_a_paquete(paquete, &size, sizeof(uint32_t));
    agregar_a_paquete(paquete, buffer, size); 
    
    if(enviar_paquete(paquete, socket) <= 0) {
        exit(EXIT_FAILURE);
    }
    eliminar_paquete(paquete);
}
*/

void leer_memory_stick_generico(uint32_t base, uint32_t tamanio, void* buffer){

}

/**
 * @brief bloquea mutex ms, no bloquea mutex mem_sistema, realiza la operacion lectura_datos y su recepcion
 * 
 * @param ms 
 * @param pid 
 * @param dir_fisica_interna 
 * @param tamanio 
 * @param buffer parametro al que le quedara lo leido
 */
void leer_memory_stick_privado (memory_stick_t* ms, uint32_t pid, uint32_t dir_fisica_interna, uint32_t tamanio, void* buffer){
    pthread_mutex_lock(&ms->mutex_ms);
    enviar_lectura_datos(ms->socket_ms, pid, tamanio, dir_fisica_interna);

    uint32_t bytes_recibidos = 0;
    void* datos_temporales = recibir_lectura_datos(ms->socket_ms, &bytes_recibidos);
    //chequeo con los bytes recibidos y el tamaño
    uint32_t bytes_a_copiar;
    if (bytes_recibidos < tamanio) bytes_a_copiar = bytes_recibidos;
    else bytes_a_copiar = tamanio;

    memcpy(buffer, datos_temporales, bytes_a_copiar);
    free(datos_temporales);

    pthread_mutex_unlock(&ms->mutex_ms);
}

