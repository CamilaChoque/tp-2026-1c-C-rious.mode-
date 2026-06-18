#include "../include/handlers.h"


/**
 * @brief NO BLOQUEA MUTEX devuelve el ms de la lista que tiene esa direccion fisica, PARA USARLA RECORDA LOCKEAR EL MUTEX GLOBAL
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
void* recibir_lectura_datos(int socket_cliente, uint32_t* bytes_leidos, uint32_t pid){
   /* op_code respuesta = recibir_operacion(socket_cliente);
    if(respuesta == HANDSHAKE_ERROR){
        ejecutar_bsod();
        log_error(logger, "El op_code de recibir lectura ms es incorrecto. BSOD.");
        return NULL;
    }*/  //esperar para ver si lo uso por manejo de hilos, es prefeible 
    op_code respuesta = recibir_operacion(socket_cliente);
    if(respuesta != DATOS_LEIDOS){
        log_error(logger, "El op_code de recibir lectura ms es incorrecto. BSOD.");
        //manejar error, queda interpretar si es que se desconecta
        exit(EXIT_FAILURE);
    }
    else{
        t_buffer* buffer = obtener_buffer(socket_cliente);
        uint32_t pid_recibido = leer_uint32_de_buffer(buffer); 
        uint32_t length_lectura;
        char* datos_leidos = leer_string_de_buffer(buffer, &length_lectura);

        if (pid_recibido != pid) {
        log_error(logger, "me mandaron confirmacion de un pid equivocado");
        }
        if (bytes_leidos != NULL) *bytes_leidos = length_lectura;
        liberar_buffer(buffer);
        return datos_leidos;
    }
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
void lectura_memory_stick_individual (memory_stick_t* ms, uint32_t pid, uint32_t dir_fisica_interna, uint32_t tamanio, void* buffer){
    pthread_mutex_lock(&ms->mutex_ms);
    enviar_lectura_datos(ms->socket_ms, pid, tamanio, dir_fisica_interna);

    uint32_t bytes_recibidos = 0;
    void* datos_temporales = recibir_lectura_datos(ms->socket_ms, &bytes_recibidos, pid);
    //chequeo con los bytes recibidos y el tamaño
    uint32_t bytes_a_copiar;
    if (bytes_recibidos < tamanio) bytes_a_copiar = bytes_recibidos;
    else bytes_a_copiar = tamanio;

    memcpy(buffer, datos_temporales, bytes_a_copiar);
    free(datos_temporales);

    pthread_mutex_unlock(&ms->mutex_ms);
}

/**
 * @brief NO BLOQUEA MUTEX MEM_SIST, realiza la lectura, teniendo en cuenta si esta en dos ms distintos, PARA USARLA RECORDA LOCKEAR EL MUTEX GLOBAL
 * 
 * @param pid 
 * @param direccion_fisica_inicial 
 * @param tamanio 
 * @param buffer 
 */
void lectura_memory_stick_general(uint32_t pid, uint32_t direccion_fisica_inicial, uint32_t tamanio, void* buffer){
    uint32_t bytes_pendientes = tamanio; //todo lo que debe leer
    uint32_t direccion_fisica_actual = direccion_fisica_inicial; //base desde la que comienza a leer
    uint32_t bytes_leidos = 0; //como contador

    while (bytes_pendientes > 0) { //itera por si el segmento esta entre 2 ms distintos
        
        memory_stick_t* memory_stick_actual = obtener_stick_de_direccion(direccion_fisica_actual);
        if (memory_stick_actual == NULL) exit(EXIT_FAILURE); //si falla termina

        uint32_t posicion_relativa = direccion_fisica_actual - memory_stick_actual->base; //para mandarle la dir_fisica relativa al ms 
        uint32_t espacio_ms = memory_stick_actual->tamanio - posicion_relativa; //puede escribir todo el segmento en ese ms?
        uint32_t bytes_a_leer;
        if (bytes_pendientes < espacio_ms) bytes_a_leer = bytes_pendientes;
        else bytes_a_leer = espacio_ms; //si no puede escribirlo entero, escribe hasta donde puede

        void* puntero_destino_actual = (char*)buffer + bytes_leidos; //por si itera, mueve el buffer para no sobreescribir el buffer
        lectura_memory_stick_individual(memory_stick_actual, pid, posicion_relativa, bytes_a_leer, puntero_destino_actual); //hace la operacion con ms

        bytes_pendientes -= bytes_a_leer;
        direccion_fisica_actual += bytes_a_leer;
        bytes_leidos += bytes_a_leer; //modifica valores previo a iterar
    }
    log_info(logger, "## PID: %d - <Lectura> - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica_inicial, tamanio);
}

/**
 * @brief BLOQUEA MUTEX MEM_SIST, realiza la lectura, teniendo en cuenta si esta en dos ms distintos
 * 
 * @param pid 
 * @param direccion_fisica_inicial 
 * @param tamanio 
 * @param buffer 
 */
void lectura_memory_stick_general_mutex(uint32_t pid, uint32_t direccion_fisica_inicial, uint32_t tamanio, void* buffer){
    uint32_t bytes_pendientes = tamanio; //todo lo que debe leer
    uint32_t direccion_fisica_actual = direccion_fisica_inicial; //base desde la que comienza a leer
    uint32_t bytes_leidos = 0; //como contador

    while (bytes_pendientes > 0) { //itera por si el segmento esta entre 2 ms distintos
        
        pthread_mutex_lock(&memoria_sistema->mutex);
        memory_stick_t* memory_stick_actual = obtener_stick_de_direccion(direccion_fisica_actual);
        pthread_mutex_unlock(&memoria_sistema->mutex);

        if (memory_stick_actual == NULL) exit(EXIT_FAILURE); //si falla termina

        uint32_t posicion_relativa = direccion_fisica_actual - memory_stick_actual->base; //para mandarle la dir_fisica relativa al ms 
        uint32_t espacio_ms = memory_stick_actual->tamanio - posicion_relativa; //puede escribir todo el segmento en ese ms?
        uint32_t bytes_a_leer;
        if (bytes_pendientes < espacio_ms) bytes_a_leer = bytes_pendientes;
        else bytes_a_leer = espacio_ms; //si no puede escribirlo entero, escribe hasta donde puede

        void* puntero_destino_actual = (char*)buffer + bytes_leidos; //por si itera, mueve el buffer para no sobreescribir el buffer
        lectura_memory_stick_individual(memory_stick_actual, pid, posicion_relativa, bytes_a_leer, puntero_destino_actual); //hace la operacion con ms

        bytes_pendientes -= bytes_a_leer;
        direccion_fisica_actual += bytes_a_leer;
        bytes_leidos += bytes_a_leer; //modifica valores previo a iterar
    }
    log_info(logger, "## PID: %d - <Lectura> - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica_inicial, tamanio);
}

/**
 * @brief realiza el envio del paquete de escritura a la ms del socket adjunto
 * 
 * @param socket_cliente 
 * @param pid 
 * @param length_escritura 
 * @param dir_base 
 * @param payload datos a escribir
 */
void enviar_escritura_datos(int socket_cliente, uint32_t pid, uint32_t length_escritura, uint32_t dir_base, void* payload){
    t_buffer *buffer = crear_buffer(length_escritura + (sizeof (uint32_t)*3));
    t_paquete *paquete = crear_paquete(ESCRIBIR_DATOS);

    agregar_uint32_a_buffer(buffer, pid);
    agregar_string_a_buffer(buffer, length_escritura, (char*) payload);
    agregar_uint32_a_buffer(buffer, dir_base);

    paquete->buffer = buffer;
    enviar_paquete(paquete, socket_cliente);
    eliminar_paquete(paquete);
}

/**
 * @brief BLOQUEA MUTEX MS, NO BLOQUEA EL DE MEM_SIST, escribe en un unico ms
 * 
 * @param ms 
 * @param pid 
 * @param dir_fisica_interna 
 * @param tamanio 
 * @param payload lo que se escribira en la ms
 */
void escritura_memory_stick_individual (memory_stick_t* ms, uint32_t pid, uint32_t dir_fisica_interna, uint32_t tamanio, void* payload){
    pthread_mutex_lock(&ms->mutex_ms);
    enviar_escritura_datos(ms->socket_ms, pid, tamanio, dir_fisica_interna, payload);

    op_code confirmacion = recibir_operacion(ms->socket_ms);
    if (confirmacion != DATOS_ESCRITOS) exit(EXIT_FAILURE); 
    t_buffer* buffer = crear_buffer (sizeof (uint32_t));
    uint32_t pid_recibido = leer_uint32_de_buffer(buffer); 
    if (pid_recibido != pid) {
        log_error(logger, "me mandaron confirmacion de un pid equivocado");
    }
    liberar_buffer(buffer);
    pthread_mutex_unlock(&ms->mutex_ms);
}

/**
 * @brief NO BLOQUEA MUTEX MEM_SIST, realiza la operacion de escritura en ms, sin importar si tiene que escribir en dos, PARA USARLA RECORDA LOCKEAR EL MUTEX GLOBAL
 * 
 * @param pid 
 * @param dir_fisica_inicial 
 * @param tamanio_total 
 * @param payload_escritura 
 */
//sigue exactamente la misma loguca que lectura, cambia la funcion a escritura
void escritura_memory_stick_general(uint32_t pid, uint32_t dir_fisica_inicial, uint32_t tamanio_total, void* payload_escritura){
    uint32_t bytes_pendientes = tamanio_total;
    uint32_t direccion_fisica_actual = dir_fisica_inicial;
    uint32_t bytes_procesados = 0;

    while (bytes_pendientes > 0) {
        memory_stick_t* memory_stick_actual = obtener_stick_de_direccion(direccion_fisica_actual);    
        if (memory_stick_actual == NULL) exit(EXIT_FAILURE); 

        uint32_t posicion_relativa = direccion_fisica_actual - memory_stick_actual->base;
        uint32_t espacio_ms = memory_stick_actual->tamanio - posicion_relativa;
        uint32_t bytes_a_escribir;
        if (bytes_pendientes < espacio_ms) bytes_a_escribir = bytes_pendientes;
        else bytes_a_escribir = espacio_ms;

        void* puntero_payload_actual = (char*)payload_escritura + bytes_procesados;

        escritura_memory_stick_individual(memory_stick_actual, pid, posicion_relativa, bytes_a_escribir, puntero_payload_actual);

        bytes_pendientes -= bytes_a_escribir;
        direccion_fisica_actual += bytes_a_escribir;
        bytes_procesados += bytes_a_escribir;
    }
    log_info(logger, "## PID: %d - <Escritura> - Dir. Física: %d - Tamaño: %d", pid, dir_fisica_inicial, tamanio_total);
}

/**
 * @brief BLOQUEA MUTEX MEM_SIST, realiza la operacion de escritura en ms, sin importar si tiene que escribir en dos
 * 
 * @param pid 
 * @param dir_fisica_inicial 
 * @param tamanio_total 
 * @param payload_escritura 
 */
//sigue exactamente la misma loguca que lectura, cambia la funcion a escritura
void escritura_memory_stick_general_mutex(uint32_t pid, uint32_t dir_fisica_inicial, uint32_t tamanio_total, void* payload_escritura){
    uint32_t bytes_pendientes = tamanio_total;
    uint32_t direccion_fisica_actual = dir_fisica_inicial;
    uint32_t bytes_procesados = 0;

    while (bytes_pendientes > 0) {
        pthread_mutex_lock(&memoria_sistema->mutex);
        memory_stick_t* memory_stick_actual = obtener_stick_de_direccion(direccion_fisica_actual);  
        pthread_mutex_unlock(&memoria_sistema->mutex);  

        if (memory_stick_actual == NULL) exit(EXIT_FAILURE); 
        uint32_t posicion_relativa = direccion_fisica_actual - memory_stick_actual->base;
        uint32_t espacio_ms = memory_stick_actual->tamanio - posicion_relativa;
        uint32_t bytes_a_escribir;
        if (bytes_pendientes < espacio_ms) bytes_a_escribir = bytes_pendientes;
        else bytes_a_escribir = espacio_ms;

        void* puntero_payload_actual = (char*)payload_escritura + bytes_procesados;

        escritura_memory_stick_individual(memory_stick_actual, pid, posicion_relativa, bytes_a_escribir, puntero_payload_actual);

        bytes_pendientes -= bytes_a_escribir;
        direccion_fisica_actual += bytes_a_escribir;
        bytes_procesados += bytes_a_escribir;
    }
    log_info(logger, "## PID: %d - <Escritura> - Dir. Física: %d - Tamaño: %d", pid, dir_fisica_inicial, tamanio_total);
}


void ejecutar_bsod()
{
    log_error(logger,"BLUE SCREEN OF DEATH - Se perdio un Memory Stick");

    pthread_mutex_lock(&mutex_envio_kernel_scheduler);

    enviar_op_code(socket_kernel_scheduler,BLUE_SCREEN_OF_DEATH);
    pthread_mutex_unlock(&mutex_envio_kernel_scheduler);
}