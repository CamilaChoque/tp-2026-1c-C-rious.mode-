#include "../include/configuraciones.h"
#include "../include/server.h"

/**
 * @brief Lee el archivo e inicializa las configraciones.
 */
void obtener_config(char *config_path)
{
    config = config_create(config_path);
    if (config == NULL)
    {
        printf("No se pudo leer el archivo de configuracion\n");
        exit(1);
    }

    configuraciones = malloc(sizeof(t_configuraciones));
    configuraciones->ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    configuraciones->puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    configuraciones->log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    configuraciones->memory_delay = config_get_int_value(config, "MEMORY_DELAY");
    configuraciones->ip_memory_stick = config_get_string_value(config, "IP_MEMORY_STICK");
    configuraciones->puerto_memory_stick = config_get_string_value(config, "PUERTO_MEMORY_STICK");
}

/**
 * @brief Inicializa el log.
 */
void iniciar_log()
{
    logger = log_create("memory_stick.log", "MEMORY_STICK", true, configuraciones->log_level);
    if (logger == NULL)
    {
        printf("No se pudo crear el log\n");
        exit(1);
    }
    else
    {
        pthread_mutex_init(&g_mx_logg,NULL);
        pthread_mutex_lock(&g_mx_logg);
        log_info(logger, "Log inicializado correctamente");
        pthread_mutex_unlock(&g_mx_logg);
    }
}

/**
 * @brief Conecta con el kernel memory.
 */
void conectar_kernel_memory()
{
    socket_kernel_memory = crear_conexion(configuraciones->ip_kernel_memory, configuraciones->puerto_kernel_memory);
    if (socket_kernel_memory == -1)
    {
        pthread_mutex_lock(&g_mx_logg);
        log_error(logger, "No se pudo conectar con el kernel memory");
        pthread_mutex_unlock(&g_mx_logg);
        finalizar();
        exit(1);
    }
    // Hago el handshake enviando ip, puerto y tamaño al Kernel Scheduler
    op_code presentacion = PLUG; 
    t_paquete *paquete = crear_paquete(presentacion);
    uint32_t len_ip = string_length(configuraciones->ip_memory_stick);
    uint32_t len_port = string_length(configuraciones->puerto_memory_stick);
    paquete->buffer = crear_buffer(sizeof(uint32_t)*3 + len_ip + len_port);
    agregar_string_a_buffer(paquete->buffer, len_ip, configuraciones->ip_memory_stick);
    agregar_string_a_buffer(paquete->buffer, len_port, configuraciones->puerto_memory_stick);
    agregar_uint32_a_buffer(paquete->buffer, g_memory_size);
    pthread_mutex_lock(&g_mx_logg);
    log_debug(logger,"Memory Stick enviada - Ip: %s - Puerto: %s - tamanio ms: %d", configuraciones->ip_memory_stick, configuraciones->puerto_memory_stick, g_memory_size);
    pthread_mutex_unlock(&g_mx_logg);
    enviar_paquete(paquete, socket_kernel_memory);
    eliminar_paquete(paquete);

    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "## Conectado a kernel memory");
    pthread_mutex_unlock(&g_mx_logg);

    pthread_t hilo_km;
    int *socket_km_ptr = malloc(sizeof(int));
    *socket_km_ptr = socket_kernel_memory;
    t_modulo *modulo = malloc(sizeof(t_modulo));
    modulo->modulo_atencion = M_KERNEL_MEMORY;
    modulo->socket_atencion = socket_km_ptr;
    pthread_create(&hilo_km, NULL, (void *)atender_cliente, (void*)modulo);
    pthread_detach(hilo_km);
}

/**
 * @brief Libera los recursos utilizados.
 * @param[in] logger El logger a destruir.
 */
void finalizar()
{
    config_destroy(config);
    log_destroy(logger);
    free(configuraciones);
    free(g_memory);
    pthread_mutex_destroy(&mx_memoria);
    pthread_mutex_destroy(&g_mx_logg);
}

/**
 * @brief Maneja la señal SIGINT para finalizar el programa de forma ordenada.
 * @param[in] signum El número de la señal recibida.
 */
void sign_handler(int signum)
{
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "Finalizando memory stick...");
    pthread_mutex_unlock(&g_mx_logg);
    finalizar();
    exit(0);
}

/**
 * @brief Devuelve la descripción desde un código de módulo
 * @param[in] modulo El codigo de módulo.
 * @return Descripcion del módulo.
 */
char *cod_modulo_a_string(t_cod_modulo_atencion modulo)
{
    char *descripcion = string_new();
    
    if (modulo == M_KERNEL_MEMORY)
    {
        string_append(&descripcion,"Kernel Memory");

    } else 
    {
        string_append(&descripcion,"CPU");
    }
    return descripcion;
}