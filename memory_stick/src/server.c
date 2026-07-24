#include "../include/server.h"
#include "../include/configuraciones.h"
#include "../include/datos.h"

/**
 * @brief Inicia el servidor de Memory Stick para esperar conexiones de los CPUs
 */
void iniciar_servidor_memory_stick()
{
    socket_server_memory_stick = iniciar_servidor(configuraciones->puerto_memory_stick);
    pthread_mutex_lock(&g_mx_logg);
    log_info(logger, "Servidor Memory Stick iniciado en puerto %s", configuraciones->puerto_memory_stick);
    pthread_mutex_unlock(&g_mx_logg);
}

/**
 * @brief Atiende a un CPU conectado
 * @param[in] socket_cpu Puntero al socket del CPU
 */
void atender_cpu(int *socket_cpu)
{
    int socket = *(int *)socket_cpu;
    free(socket_cpu);

    op_code codigo_operacion;

    while (true)
    {
        codigo_operacion = recibir_operacion(socket);
        switch (codigo_operacion)
        {
        case CPU:
        {
            t_buffer *buffer = obtener_buffer(socket);
            uint32_t cpu_id = leer_uint32_de_buffer(buffer);
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "## CPU %d conectada", cpu_id);
            pthread_mutex_unlock(&g_mx_logg);
            liberar_buffer(buffer);
            break;
        }
        case KERNEL_MEMORY:
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "KERNEL_MEMORY conectado al Memory Stick");
            pthread_mutex_unlock(&g_mx_logg);
            break;
        case LEER_DATOS:
            leer_datos(socket);
            break;
        case ESCRIBIR_DATOS:
            escribir_datos(socket);
            break;
        case HANDSHAKE_OK:
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "Handshake exitoso con CPU");
            pthread_mutex_unlock(&g_mx_logg);
            break;
        case HANDSHAKE_ERROR:
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "CPU desconectada del socket %d", socket);
            pthread_mutex_unlock(&g_mx_logg);
            close(socket);
            return;
        default:
            pthread_mutex_lock(&g_mx_logg);
            log_warning(logger, "Código de operación desconocido recibido: %d", codigo_operacion);
            pthread_mutex_unlock(&g_mx_logg);
            break;
        }
    }
    close(socket);
}
