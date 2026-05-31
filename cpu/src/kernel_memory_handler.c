#include "../include/kernel_memory_handler.h"

/**
 * @brief Manejador de conexiones con el kernel memory.
 *
 * @param fd_kernel_memory Socket de conexión con el kernel memory.
 */
void kernel_memory_handler(void *fd_kernel_memory)
{
    int socket_kernel_memory = *((int *)fd_kernel_memory);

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
            *g_registros_cpu = *(contexto->registros);
            pthread_mutex_unlock(&g_mx_estado_cpu);
            sem_post(&sem_contexto);
            free(contexto->registros);
            free(contexto);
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
            free(buffer);
        }
        case HANDSHAKE_OK:
            log_info(logger, "Recibido Handshake OK: %d", operacion);
            break;
        default:
            log_error(logger, "Operacion no reconocida: %d", operacion);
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
    uint32_t size;
    recv(socket_kernel_memory, &size, sizeof(uint32_t), MSG_WAITALL);

    t_buffer *buffer = crear_buffer(size);
    recv(socket_kernel_memory, buffer->stream, size, MSG_WAITALL);

    t_memory_stick *nuevo_memory_stick = malloc(sizeof(t_memory_stick));
    nuevo_memory_stick->socket = -1;

    uint32_t memory_stick_id;
    memory_stick_id = leer_uint32_de_buffer(buffer);
    nuevo_memory_stick->memory_stick_id = memory_stick_id;
    uint32_t ip_len, puerto_len;
    ip_len = leer_uint8_de_buffer(buffer);
    nuevo_memory_stick->ip = leer_string_de_buffer(buffer, &ip_len);
    puerto_len = leer_uint8_de_buffer(buffer);
    nuevo_memory_stick->puerto = leer_string_de_buffer(buffer, &puerto_len);

    ts_agregar_memory_stick(nuevo_memory_stick);

    liberar_buffer(buffer);
}

/**
 * @brief Agrega un memory stick a la lista.
 *
 * @param memory_stick Puntero al memory stick a agregar.
 */
void ts_agregar_memory_stick(t_memory_stick *memory_stick)
{
    pthread_mutex_lock(&g_mx_lista_memory_sticks);
    list_add(lista_memory_sticks, memory_stick);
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
    list_remove_and_destroy_by_condition(lista_memory_sticks, (void *)memory_stick, (void *)_es_el_memory_stick);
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

    t_memory_stick *memory_stick = list_find(lista_memory_sticks, (void *)_es_el_memory_stick);
    if (memory_stick == NULL)
    {
        log_error(logger, "Memory Stick no encontrado");
        return EXIT_FAILURE;
    }

    if (memory_stick->socket == -1)
    {
        int socket = crear_conexion(memory_stick->ip, memory_stick->puerto);
        if (socket == -1)
        {
            log_error(logger, "Error al conectar a Memory Stick");
            return EXIT_FAILURE;
        }
        memory_stick->socket = socket;
        log_info(logger, "Conectado a Memory Stick");
    }
    return memory_stick->socket;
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
    free(memory_stick);
}