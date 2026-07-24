#include "../include/datos.h"

/**
 * @brief Lee los datos pedidos por el cliente y los devuelve
 * @param socket fd del cliente para enviar los datos
 */
void leer_datos(int socket)
{
    // Simulo delay de lectura de memory stick
    usleep(configuraciones->memory_delay * 1000);

    // Obtengo el PID, tamaño a leer y la direccion
    t_buffer *buffer = obtener_buffer(socket);
    uint32_t pid = leer_uint32_de_buffer(buffer);
    uint32_t direccion = leer_uint32_de_buffer(buffer);
    uint32_t len_lectura = leer_uint32_de_buffer(buffer);
    liberar_buffer(buffer);

    // Leo los datos de la memoria
    void *datos = malloc(len_lectura);
    pthread_mutex_lock(&mx_memoria);
    memcpy(datos, (char *)g_memory + direccion, len_lectura);
    pthread_mutex_unlock(&mx_memoria);

    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "## Lectura de %d bytes", len_lectura);
    pthread_mutex_unlock(&g_mx_logg);

    // Envio los datos leidos al cliente
    t_paquete *paquete = crear_paquete(DATOS_LEIDOS);
    paquete->buffer = crear_buffer(len_lectura + sizeof(uint32_t) * 2);
    agregar_uint32_a_buffer(paquete->buffer, pid);
    agregar_string_a_buffer(paquete->buffer, len_lectura, (char *)datos);
    enviar_paquete(paquete, socket);

    free(datos);
    eliminar_paquete(paquete);
}

/**
 * @brief Escribe los datos pedidos por el cliente y los devuelve
 * @param socket fd del cliente desde donde recibir los datos
 */
void escribir_datos(int socket)
{
    // Simulo delay de lectura de memory stick
    usleep(configuraciones->memory_delay * 1000);

    // Obtengo el PID, tamaño a escribir, datos y la direccion
    t_buffer *buffer = obtener_buffer(socket);
    uint32_t pid = leer_uint32_de_buffer(buffer);
    uint32_t direccion = leer_uint32_de_buffer(buffer);
    uint32_t len_escritura = leer_uint32_de_buffer(buffer);
    void *data = malloc(len_escritura);
    leer_buffer(buffer, data, len_escritura);
    liberar_buffer(buffer);

    // Escribo los datos de la memoria
    pthread_mutex_lock(&mx_memoria);
    memcpy((char *)g_memory + direccion, data, len_escritura);
    pthread_mutex_unlock(&mx_memoria);

    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "## Escritura de %d bytes", len_escritura);
    pthread_mutex_unlock(&g_mx_logg);

    // Aviso al cliente que los datos fueron guardados
    t_paquete *paquete = crear_paquete(DATOS_ESCRITOS);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    agregar_uint32_a_buffer(paquete->buffer, pid);
    enviar_paquete(paquete, socket);

    free(data);
    eliminar_paquete(paquete);
}