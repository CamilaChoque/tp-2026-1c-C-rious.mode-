#include "../include/handlers.h"


void* atender_memory_stick (void* arg){
    memory_stick_t* ms = (memory_stick_t*) arg;

    while(1){
        op_code codigo_operacion = recibir_operacion(ms->socket_ms);
    
        switch(codigo_operacion){
            case HANDSHAKE_ERROR:
            {
                log_debug(logger, "Desconexión detectada en Memory Stick ID: %d", ms->memory_stick_id);
                pthread_mutex_lock(&ms->mutex_ms);
                ms->estaActivo = false;
                pthread_mutex_unlock(&ms->mutex_ms);
                sem_post(&ms->sem_respuesta); 
                ejecutar_bsod();
            }
            case DATOS_LEIDOS:
            {
                t_buffer* buffer_respuesta = obtener_buffer(ms->socket_ms);
                (void) leer_uint32_de_buffer(buffer_respuesta); //consumo el pid, no se usa
                uint32_t length_lectura;
                char* datos_leidos = leer_string_de_buffer(buffer_respuesta, &length_lectura);
                log_debug(logger, "Datos leidos");
                pthread_mutex_lock(&ms->mutex_ms);
                ms->buffer = datos_leidos;
                ms->bytes_leidos = length_lectura;
                pthread_mutex_unlock(&ms->mutex_ms);

                liberar_buffer(buffer_respuesta);
                sem_post(&ms->sem_respuesta);
                break;
            }
            case DATOS_ESCRITOS:
            {
                t_buffer* buffer = obtener_buffer(ms->socket_ms);
                (void) leer_uint32_de_buffer(buffer);
                log_debug(logger, "Datos escritos");
                liberar_buffer(buffer);
                sem_post(&ms->sem_respuesta);
                break;
            }
            default:
                log_warning(logger, "Operacion no reconocida por el hilo de atencion de memory stick");
                break;
        }
        
    }
    return NULL;
}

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
            log_debug(logger, "Encontre la MS de ID:%d", ms->memory_stick_id);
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
    agregar_uint32_a_buffer(buffer, dir_base);
    agregar_uint32_a_buffer(buffer, tamanio_lectura);

    paquete->buffer = buffer;
    enviar_paquete(paquete, socket_cliente);
    log_debug(logger, "Envie el paquete de lectura al MS");
    eliminar_paquete(paquete);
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
    if (!ms->estaActivo) {
        pthread_mutex_unlock(&ms->mutex_ms);
        return;
    }
    enviar_lectura_datos(ms->socket_ms, pid, tamanio, dir_fisica_interna);
    log_debug(logger, "envio la lectura, esperando respuesta");
    pthread_mutex_unlock(&ms->mutex_ms);
    sem_wait(&ms->sem_respuesta);
    pthread_mutex_lock(&ms->mutex_ms);
    if (!ms->estaActivo) {
        pthread_mutex_unlock(&ms->mutex_ms);
        return;
    }
    
    //chequeo con los bytes recibidos y el tamaño
    uint32_t bytes_a_copiar;
    if (ms->bytes_leidos < tamanio) bytes_a_copiar = ms->bytes_leidos;
    else bytes_a_copiar = tamanio;

    memcpy(buffer, ms->buffer, bytes_a_copiar);
    free(ms->buffer);
    ms->buffer = NULL;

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
    log_debug(logger, "Estoy por entrar al ciclo de lectura de ms");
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
    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica_inicial, tamanio);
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
    log_debug(logger, "Estoy por entrar al ciclo de lectura de ms");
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
    log_info(logger, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, direccion_fisica_inicial, tamanio);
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
    agregar_uint32_a_buffer(buffer, dir_base);
    agregar_string_a_buffer(buffer, length_escritura, (char*) payload);

    paquete->buffer = buffer;
    enviar_paquete(paquete, socket_cliente);
    log_debug(logger, "Envie el paquete de Escritura al MS");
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
    if (!ms->estaActivo) {
        pthread_mutex_unlock(&ms->mutex_ms);
        return;
    }
    enviar_escritura_datos(ms->socket_ms, pid, tamanio, dir_fisica_interna, payload);
    log_debug(logger, "escritura enviada, esperando respuesta");
    pthread_mutex_unlock(&ms->mutex_ms);
    sem_wait(&ms->sem_respuesta);
    pthread_mutex_lock(&ms->mutex_ms);
    if (!ms->estaActivo) {
        pthread_mutex_unlock(&ms->mutex_ms);
        return;
    }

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
    log_debug(logger, "Estoy por entrar al ciclo de escritura de ms");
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
    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica_inicial, tamanio_total);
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
    log_debug(logger, "Estoy por entrar al ciclo de escritura de ms");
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
    log_info(logger, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica_inicial, tamanio_total);
}

void ejecutar_bsod()
{
    log_error(logger,"BLUE SCREEN OF DEATH - Se perdio un Memory Stick");
    enviar_op_code_mutex(socket_kernel_scheduler, PRAY, mutex_envio_ks);
    log_debug(logger, "Ya envie el cop PRAY, Kernel Memory finalizado por BSOD");
    exit(EXIT_FAILURE);
}