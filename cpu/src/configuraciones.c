#include "../include/configuraciones.h"
#include "../include/kernel_memory_handler.h"

/**
 * @brief Conecta al Kernel Scheduler.
 * @param cpu_id ID de la CPU.
 * @return int Socket de conexión con el Kernel Scheduler.
 */
int conectar_kernel_scheduler(uint32_t cpu_id)
{
    int fd_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (fd_kernel_scheduler == -1)
    {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Conectado a Kernel Scheduler");

    // Enviar el handshake al Kernel Scheduler y enviar el ID de la CPU
    op_code operacion = CPU;
    t_paquete *paquete = crear_paquete(operacion);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, cpu_id);
    enviar_paquete(paquete, fd_kernel_scheduler);
    eliminar_paquete(paquete);

    /* op_code respuesta;
    respuesta = recibir_operacion(fd_kernel_scheduler);
    if (respuesta != HANDSHAKE_OK)
    {
        log_error(logger, "Error en handshake con Kernel Scheduler");
        close(fd_kernel_scheduler);
        exit(EXIT_FAILURE);
    }

    log_info(logger, "Handshake exitoso con Kernel Scheduler"); */
    return fd_kernel_scheduler;
}

/**
 * @brief Conecta al Kernel Memory y envía el ID de la CPU.
 * @param cpu_id ID de la CPU.
 * @return int Socket de conexión con el Kernel Memory.
 */
int conectar_kernel_memory(uint32_t cpu_id)
{
    int fd_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (fd_kernel_memory == -1)
    {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Conectado a Kernel Memory");

    // Enviar el handshake al Kernel Memory y enviar el ID de la CPU
    op_code operacion = CPU;
    t_paquete *paquete = crear_paquete(operacion);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, cpu_id);
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);

    /* op_code respuesta;
    respuesta = recibir_operacion(fd_kernel_memory);
    if (respuesta != HANDSHAKE_OK)
    {
        log_error(logger, "Error en handshake con Kernel Memory");
        close(fd_kernel_memory);
        exit(EXIT_FAILURE);
    }

    log_info(logger, "Handshake exitoso con Kernel Memory");*/
    return fd_kernel_memory;
}

void conectar_memory_stick(char *ip, char *puerto)
{
    pthread_t identificador_hilo_ms;
    t_memory_stick *memory_stick = malloc(sizeof(t_memory_stick));
    memory_stick->ip = ip;
    memory_stick->puerto = puerto;
    pthread_create(&identificador_hilo_ms, NULL, hilo_de_conexiones_memory_stick, memory_stick);
    pthread_detach(identificador_hilo_ms);
}

void *hilo_de_conexiones_memory_stick(void *argumento)
{
    t_memory_stick *memory_stick = (t_memory_stick *)argumento;
    memory_stick->socket = crear_conexion(memory_stick->ip, memory_stick->puerto);
    if (memory_stick->socket == -1)
    {
        log_error(logger, "Error al conectar a Memory Stick");
        free(memory_stick->ip);
        free(memory_stick);
        return NULL;
    }

    log_info(logger, "Conectado a Memory Stick");

    // ahora creo el handshake

    op_code codigo = CPU;
    send(memory_stick->socket, &codigo, sizeof(op_code), 0);
    op_code respuesta;
    ssize_t bytes = recv(memory_stick->socket, &respuesta, sizeof(op_code), MSG_WAITALL);
    if (bytes <= 0)
    {
        log_error(logger, "Error recibiendo handshake");
        close(memory_stick->socket);
        free(memory_stick);
        return NULL;
    }
    if (respuesta != HANDSHAKE_OK)
    {
        log_error(logger, "Handshake rechazado");
        close(memory_stick->socket);
        free(memory_stick);
        return NULL;
    }
    log_info(logger, "Handshake OK con Memory Stick");

    // elegi usar semaforo ya que me parecio mas facil de entender que el mutex, (igual ver de entender mutex ya que tambien es una opcion)

    pthread_mutex_lock(&g_mx_lista_memory_sticks);   // aqui bloqueo para que otro hilo no use la lista (asi evito problemas ya que los hilos comparten recursos),
    list_add(lista_memory_sticks, memory_stick);     // aqui agrego mi puntero memory_stick a la lista (no va a copiar mi estructura, solo guarda la direccion)
    pthread_mutex_unlock(&g_mx_lista_memory_sticks); // aqui quito el bloqueo para que lo puedan utilizar (visto en la parte de hilos de SO)

    while (1)
    {
        op_code operacion = recibir_operacion(memory_stick->socket);
        switch (operacion)
        {
        case DATOS_LEIDOS:
        {
            t_buffer *buffer = obtener_buffer(memory_stick->socket);
            uint32_t len;
            void *datos_leidos = leer_string_de_buffer(buffer, &len);

            // Copiamos al puntero que nos dejó preparado la MMU
            if (memory_stick->buffer_destino != NULL)
            {
                memcpy(memory_stick->buffer_destino, datos_leidos, len);
            }

            free(datos_leidos);
            liberar_buffer(buffer);

            // Despertamos al hilo de la MMU que está esperando esta respuesta
            sem_post(&memory_stick->sem_respuesta);
            break;
        }
        case DATOS_ESCRITOS:
        {
            // Solo confirmación
            sem_post(&memory_stick->sem_respuesta);
            break;
        }
        case HANDSHAKE_ERROR:
        {
            log_info(logger, "Memory Stick desconectado");
            pthread_mutex_lock(&g_mx_lista_memory_sticks);
            list_remove_element(lista_memory_sticks, memory_stick);
            pthread_mutex_unlock(&g_mx_lista_memory_sticks);
            close(memory_stick->socket);
            free(memory_stick);
            return NULL;
        }
        default:
        {
            log_info(logger, "Operacion no permitida");
            pthread_mutex_lock(&g_mx_lista_memory_sticks);
            list_remove_element(lista_memory_sticks, memory_stick);
            pthread_mutex_unlock(&g_mx_lista_memory_sticks);
            close(memory_stick->socket);
            free(memory_stick);
            return NULL;
        }
        }
    }
}

void obtener_config(char *ruta_config)
{
    config = config_create(ruta_config);
    if (config == NULL)
    {
        error_show("No se pudo leer el archivo de configuración\n");
        exit(1);
    }

    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
}