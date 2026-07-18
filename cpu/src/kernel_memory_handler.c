#include "../include/kernel_memory_handler.h"

/**
 * @brief Manejador de conexiones con el kernel memory.
 *
 * @param fd_kernel_memory Socket de conexión con el kernel memory.
 */
void kernel_memory_handler()
{
    while (1)
    {
        op_code operacion = recibir_operacion(socket_kernel_memory);
        switch (operacion)
        {
        case PLUG:
            recibir_memory_stick(socket_kernel_memory);
            break;
        case ENVIAR_CONTEXTO:
        {
            t_buffer *buffer_contexto = obtener_buffer(socket_kernel_memory);
            t_contexto *contexto = deserializar_contexto(buffer_contexto);
            liberar_buffer(buffer_contexto);
            pthread_mutex_lock(&g_mx_estado_cpu);
            if (g_contexto != NULL) {
               eliminar_contexto(g_contexto);
            }
            g_contexto = contexto;
            g_registros_cpu = contexto->registros;
            pthread_mutex_unlock(&g_mx_estado_cpu);
            sem_post(&sem_contexto);
            break;
        }
        case TAM_MAX_SEGMENTO:
        {
            t_buffer *buffer = obtener_buffer(socket_kernel_memory);
            uint32_t tam_max_segmento = leer_uint32_de_buffer(buffer);
            pthread_mutex_lock(&g_mx_tam_max_segmento);
            g_tam_max_segmento = tam_max_segmento;
            pthread_mutex_unlock(&g_mx_tam_max_segmento);
            liberar_buffer(buffer);
            break;
        }
        case ENVIAR_INSTRUCCION:
        {
            t_buffer *buffer = obtener_buffer(socket_kernel_memory);
            uint32_t len;
            pthread_mutex_lock(&g_mx_instruccion_a_ejecutar);
            g_instruccion_a_ejecutar = leer_string_de_buffer(buffer, &len);
            pthread_mutex_unlock(&g_mx_instruccion_a_ejecutar);
            sem_post(&sem_instruccion_obtenida);
            liberar_buffer(buffer);
            break;
        }
        case HANDSHAKE_OK:
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "Recibido Handshake OK: %d", operacion);
            pthread_mutex_unlock(&g_mx_logg);
            break;
        case INSTRUCCION_FUERA_DE_RANGO:
        {
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "No se pudo recibir el PC: %d", g_contexto->registros->pc);
            pthread_mutex_unlock(&g_mx_logg);
            break;
        }
        default:
            pthread_mutex_lock(&g_mx_logg);
            log_error(logger, "Operacion no reconocida: %d", operacion);
            pthread_mutex_unlock(&g_mx_logg);
            close(socket_kernel_memory);
            return;
        }
    }
}

/**
 * @brief Recibe la información de un memory stick.
 *
 * @param socket_kernel_memory Socket de conexión con el kernel memory.
 */
void recibir_memory_stick(int socket_kernel_memory)
{
    t_buffer *buffer = obtener_buffer(socket_kernel_memory);

    t_memory_stick *nuevo_memory_stick = malloc(sizeof(t_memory_stick));
    nuevo_memory_stick->socket = -1;

    uint32_t memory_stick_id = leer_uint32_de_buffer(buffer);
    nuevo_memory_stick->memory_stick_id = memory_stick_id;
    nuevo_memory_stick->tamaño = leer_uint32_de_buffer(buffer);
    uint32_t len;
    nuevo_memory_stick->ip = leer_string_de_buffer(buffer, &len);
    nuevo_memory_stick->puerto = leer_string_de_buffer(buffer, &len);
    nuevo_memory_stick->esta_activo = true;

    // --- CÁLCULO DE BASE GLOBAL (Bajo Mutex) ---
    pthread_mutex_lock(&g_mx_lista_memory_sticks); // Aseguramos consistencia de la lista

    uint32_t acumulador_base = 0;
    int cantidad_sticks = list_size(lista_memory_sticks);
    
    for (int i = 0; i < cantidad_sticks; i++) {
        t_memory_stick* stick_existente = list_get(lista_memory_sticks, i);
        acumulador_base += stick_existente->tamaño;
    }
    
    // El nuevo stick arranca donde termina el último de la memoria lineal acumulada
    nuevo_memory_stick->base_global = acumulador_base;
    pthread_mutex_unlock(&g_mx_lista_memory_sticks);

    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger, "Nuevo stick recibido - ip: %s - puerto: %s - tamaño: %d - base global: %d", nuevo_memory_stick->ip, nuevo_memory_stick->puerto, nuevo_memory_stick->tamaño, nuevo_memory_stick->base_global);
    pthread_mutex_unlock(&g_mx_logg);

    pthread_mutex_init(&nuevo_memory_stick->mx_stick, NULL);
    sem_init(&nuevo_memory_stick->sem_respuesta, 0, 0);

    ts_agregar_memory_stick(nuevo_memory_stick, nuevo_memory_stick->memory_stick_id);

    liberar_buffer(buffer);
}

/**
 * @brief Agrega un memory stick a la lista.
 *
 * @param memory_stick Puntero al memory stick a agregar.
 * @param index posición dentro de la memoria global.
 */
void ts_agregar_memory_stick(t_memory_stick *memory_stick, uint32_t index)
{
    pthread_mutex_lock(&g_mx_lista_memory_sticks);
    list_add_in_index(lista_memory_sticks, (int)index, memory_stick);
    pthread_mutex_unlock(&g_mx_lista_memory_sticks);
}

/**
 * @brief Elimina un memory stick de la lista.
 *
 * @param memory_stick Puntero al memory stick a eliminar.
 */
void ts_eliminar_memory_stick(t_memory_stick *memory_stick)
{
    bool _es_el_memory_stick(t_memory_stick * ms)
    {
        return ms->memory_stick_id == memory_stick->memory_stick_id;
    }
    pthread_mutex_lock(&g_mx_lista_memory_sticks);
    t_memory_stick *ms_remove = list_remove_by_condition(lista_memory_sticks, (void *)_es_el_memory_stick);
    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger, "Se elimina el stick de la lista para liberar - ip: %s - puerto: %s - tamaño: %d - base global: %d", ms_remove->ip, ms_remove->puerto, ms_remove->tamaño, ms_remove->base_global);
    pthread_mutex_unlock(&g_mx_logg);
    pthread_mutex_unlock(&g_mx_lista_memory_sticks);
} 

/**
 * @brief Obtiene el socket de un memory stick, si no existe lo conecta.
 *
 * @param memory_stick Puntero al memory stick.
 * @return int Socket del memory stick.
 */
int ts_obtener_socket_memory_stick(uint32_t memory_stick_id)
{
    bool _es_el_memory_stick(t_memory_stick * memory_stick)
    {
        return memory_stick->memory_stick_id == memory_stick_id;
    }

    pthread_mutex_lock(&g_mx_lista_memory_sticks);
    t_memory_stick *memory_stick = list_find(lista_memory_sticks, (void *)_es_el_memory_stick);
    if (memory_stick == NULL) {
        pthread_mutex_unlock(&g_mx_lista_memory_sticks);
        return -1;
    }

    // Si el socket está en -1, significa que es la primera vez que se lo usa
    if (memory_stick->socket == -1) 
    {
        pthread_t identificador_hilo_ms;
        
        // Creamos el hilo de escucha pasándole el puntero del stick
        pthread_create(&identificador_hilo_ms, NULL, hilo_de_conexiones_memory_stick, memory_stick);
        pthread_detach(identificador_hilo_ms);

        // Bloqueamos la MMU momentáneamente liberando la lista
        pthread_mutex_unlock(&g_mx_lista_memory_sticks);

        // Esperamos que el hilo_de_conexiones apruebe el Handshake con éxito
        sem_wait(&memory_stick->sem_respuesta); 

        // Una vez despierto, volvemos a bloquear para verificar si se conectó bien
        pthread_mutex_lock(&g_mx_lista_memory_sticks);
        if (memory_stick->socket == -1) { // Si falló el connect o handshake
            pthread_mutex_unlock(&g_mx_lista_memory_sticks);
            return -1;
        }
    }
    
    int socket_retorno = memory_stick->socket;
    pthread_mutex_unlock(&g_mx_lista_memory_sticks);
    
    return socket_retorno;
}

/**
 * @brief Libera la memoria de un memory stick.
 *
 * @param memory_stick Puntero al memory stick a liberar.
 */
void liberar_memory_stick(t_memory_stick *memory_stick)
{
    free(memory_stick->ip);
    free(memory_stick->puerto);
    pthread_mutex_destroy(&(memory_stick->mx_stick));
    sem_destroy(&(memory_stick->sem_respuesta));
    free(memory_stick);
}

/**
 * @brief Obtiene el puntero a la estructura de un memory stick de forma segura (Thread-Safe).
 *
 * @param memory_stick_id ID del memory stick a buscar.
 * @return t_memory_stick* Puntero a la estructura, o NULL si no se encuentra.
 */
t_memory_stick *ts_obtener_struct_memory_stick(uint32_t memory_stick_id)
{
    // Función anidada para el list_find (captura la variable memory_stick_id del scope padre)
    bool _es_el_memory_stick(void *ptr)
    {
        t_memory_stick *ms = (t_memory_stick *)ptr;
        return ms->memory_stick_id == memory_stick_id;
    }

    // Bloqueamos la lista global para evitar lecturas sucias si justo se está desconectando un stick
    pthread_mutex_lock(&g_mx_lista_memory_sticks);

    t_memory_stick *memory_stick = list_find(lista_memory_sticks, _es_el_memory_stick);

    // Desbloqueamos inmediatamente después de obtener la referencia
    pthread_mutex_unlock(&g_mx_lista_memory_sticks);

    if (memory_stick == NULL)
    {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "Error: No se encontró la estructura para el Memory Stick ID %d", memory_stick_id);
        pthread_mutex_unlock(&g_mx_logg);
    }

    return memory_stick;
}