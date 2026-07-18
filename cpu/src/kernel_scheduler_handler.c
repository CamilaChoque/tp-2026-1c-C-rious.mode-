#include "../include/kernel_scheduler_handler.h"

void kernel_scheduler_handler()
{
    while (1)
    {
        op_code operacion = recibir_operacion(socket_kernel_scheduler);
        switch (operacion)
        {
        case EJECUTAR_PROCESO:
        {
            t_buffer *buffer = obtener_buffer(socket_kernel_scheduler);
            uint32_t pid_recibido = leer_uint32_de_buffer(buffer);
            liberar_buffer(buffer);
            pthread_mutex_lock(&g_mx_estado_cpu);
            if (g_cpu_ocupada)
            {
                pthread_mutex_unlock(&g_mx_estado_cpu);
                pthread_mutex_lock(&g_mx_logg);
                log_warning(logger, "CPU ocupada, no se puede ejecutar el proceso");
                pthread_mutex_unlock(&g_mx_logg);
                // TODO devolver HANDSHAKE_ERROR al Kernel Scheduler
            }
            else
            {
                g_cpu_ocupada = true;
                pthread_mutex_unlock(&g_mx_estado_cpu);
                pthread_mutex_lock(&g_mx_pid_en_ejecucion);
                g_pid_en_ejecucion = pid_recibido;
                pthread_mutex_unlock(&g_mx_pid_en_ejecucion);

                pthread_mutex_lock(&g_mx_interrupciones);
                g_interrupciones_pendientes = false;
                pthread_mutex_unlock(&g_mx_interrupciones);

                pthread_t atender_ejecucion;
                pthread_create(&atender_ejecucion, NULL, (void *)ejecutar_proceso, NULL);
                pthread_detach(atender_ejecucion);
            }
            break;
        }
        case DESALOJAR_FIN_QUANTUM:
        {
            pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
            g_respuesta_por_desalojo = PROCESO_DESALOJADO_FIN_QUANTUM;
            pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
            recibir_interrupcion(socket_kernel_scheduler);
            break;
        }
        case DESALOJAR_POR_COMPACTACION:
        {
            pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
            g_respuesta_por_desalojo = PROCESO_DESALOJADO_COMPACTACION;
            pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
            recibir_interrupcion(socket_kernel_scheduler);
            break;
        }
        case DESALOJAR_POR_PRIORIDAD:
        {
            pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
            g_respuesta_por_desalojo = PROCESO_DESALOJADO_PRIORIDAD;
            pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
            recibir_interrupcion(socket_kernel_scheduler);
            break;
        }
        case DESALOJAR_POR_CORRUPCION:
        {
            // No importa el pid que reciba debe desalojar el proceso
            t_buffer *buffer = obtener_buffer(socket_kernel_scheduler);
            uint32_t pid_recibido = leer_uint32_de_buffer(buffer);
            liberar_buffer(buffer);
            pthread_mutex_lock(&g_mx_logg);
            log_debug(logger, "Se recibio el PID %d para desalojar por corrupcion de memoria", pid_recibido);
            pthread_mutex_unlock(&g_mx_logg);
            pthread_mutex_lock(&g_mx_respuesta_por_desalojo);
            g_respuesta_por_desalojo = PROCESO_DESALOJADO_CORRUPCION;
            pthread_mutex_unlock(&g_mx_respuesta_por_desalojo);
            pthread_mutex_lock(&g_mx_interrupciones);
            g_interrupciones_pendientes = true;
            pthread_mutex_unlock(&g_mx_interrupciones);
            break;
        }
        case INTERRUPCION:
        {
            recibir_interrupcion(socket_kernel_scheduler);
            break;
        }
        case HANDSHAKE_OK:
            pthread_mutex_lock(&g_mx_logg);
            log_info(logger, "Recibido Handshake OK desde Kernel Scheduler: %d", operacion);
            pthread_mutex_unlock(&g_mx_logg);
            break;
        default:
            pthread_mutex_lock(&g_mx_logg);
            log_error(logger, "Operación no reconocida: %d", operacion);
            pthread_mutex_unlock(&g_mx_logg);
            close(socket_kernel_scheduler);
            return;
        }
    }
}

/**
 * @brief Actualizada el flag de interrupciones
 * @param pid_recibido pid recibido desde el kernel scheduler para interrumpir
 */
void ts_actualizar_flag_de_interrupciones(uint32_t pid_recibido)
{
    pthread_mutex_lock(&g_mx_pid_en_ejecucion);
    uint32_t pid_en_ejecucion = g_pid_en_ejecucion;
    pthread_mutex_unlock(&g_mx_pid_en_ejecucion);
    pthread_mutex_lock(&g_mx_interrupciones);
    g_interrupciones_pendientes = (pid_en_ejecucion == pid_recibido);
    pthread_mutex_unlock(&g_mx_interrupciones);
}

/**
 * @brief Recibe pid y actualiza el flag de interrupciones
 * @param socket socket desde donde se recibe la interupción
 */
void recibir_interrupcion(int socket)
{
    t_buffer *buffer = obtener_buffer(socket_kernel_scheduler);
    uint32_t pid_recibido = leer_uint32_de_buffer(buffer);
    liberar_buffer(buffer);
    ts_actualizar_flag_de_interrupciones(pid_recibido);
}