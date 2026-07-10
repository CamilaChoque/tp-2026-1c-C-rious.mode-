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

    // Solicito tam maximo de segmento.
    operacion = TAM_MAX_SEGMENTO;
    paquete = crear_paquete(operacion);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, cpu_id);
    enviar_paquete(paquete, fd_kernel_memory);
    eliminar_paquete(paquete);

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
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "Error al conectar a Memory Stick ID %d", memory_stick->memory_stick_id);
        pthread_mutex_unlock(&g_mx_logg);
        
        sem_post(&memory_stick->sem_respuesta); // Despierta a la MMU para que sepa que falló
        return NULL;
    }

    // --- PROCESO DE HANDSHAKE ---
    op_code codigo = CPU;
    t_paquete *paquete = crear_paquete(codigo);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, g_pid_en_ejecucion);
    enviar_paquete(paquete,memory_stick->socket);
    eliminar_paquete(paquete);
    
    // op_code respuesta;
    // ssize_t bytes = recv(memory_stick->socket, &respuesta, sizeof(op_code), MSG_WAITALL);
    // if (bytes <= 0 || respuesta != HANDSHAKE_OK)
    // {
    //     pthread_mutex_lock(&g_mx_logg);
    //     log_error(logger, "Handshake fallido o rechazado con Memory Stick ID %d", memory_stick->memory_stick_id);
    //     pthread_mutex_unlock(&g_mx_logg);
        
    //     close(memory_stick->socket);
    //     memory_stick->socket = -1; // Marcamos en -1 para que la MMU sepa que no va
    //     sem_post(&memory_stick->sem_respuesta); // Despierta a la MMU
    //     return NULL;
    // }

    // Despertamos a la MMU. Ahora ts_obtener_socket_memory_stick 
    // va a retornar el socket_valido y el hilo MMU va a poder hacer el enviar_paquete()
    sem_post(&memory_stick->sem_respuesta); 

    // --- BUCLE DE ESCUCHA CONTINUO DEL STICK ---
    while (1)
    {
        op_code operacion = recibir_operacion(memory_stick->socket);
        switch (operacion)
        {
        case HANDSHAKE_OK:
        {
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "## Handshake OK con Memory Stick ID %d", memory_stick->memory_stick_id);
            pthread_mutex_unlock(&g_mx_logg);
            break;
        }
        case DATOS_LEIDOS:
        {
            t_buffer *buffer = obtener_buffer(memory_stick->socket);
            uint32_t pid_lectura = leer_uint32_de_buffer(buffer);
            uint32_t len = leer_uint32_de_buffer(buffer);
            
            void *datos_leidos = malloc(len);
            leer_buffer(buffer, datos_leidos, len); 

            if (memory_stick->buffer_destino != NULL) {
                memcpy(memory_stick->buffer_destino, datos_leidos, len);
            }

            free(datos_leidos);
            liberar_buffer(buffer);

            sem_post(&memory_stick->sem_respuesta); // Despierta al hilo MMU que ejecutó la lectura
            break;
        }
        case DATOS_ESCRITOS:
            sem_post(&memory_stick->sem_respuesta); // Despierta al hilo MMU que ejecutó la escritura
            break;

        case HANDSHAKE_ERROR:
        default:
            pthread_mutex_lock(&g_mx_logg);
            log_error(logger, "Memory Stick ID %d desconectado o error de protocolo", memory_stick->memory_stick_id);
            pthread_mutex_unlock(&g_mx_logg);
            
            pthread_mutex_lock(&g_mx_lista_memory_sticks);
            // ts_eliminar_memory_stick limpia el elemento de la lista usando tu funcion segura
            ts_eliminar_memory_stick(memory_stick); 
            pthread_mutex_unlock(&g_mx_lista_memory_sticks);
            
            close(memory_stick->socket);
            liberar_memory_stick(memory_stick); // Libera ip, puerto y el struct
            return NULL;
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