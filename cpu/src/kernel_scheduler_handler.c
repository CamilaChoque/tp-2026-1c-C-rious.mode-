#include "../include/kernel_scheduler_handler.h"

void kernel_scheduler_handler(void *argumento)
{
    int socket_kernel_scheduler = *((int *)argumento);
    uint32_t pid_recibido;
    uint32_t size;
    t_buffer *buffer;

    while (1)
    {
        op_code operacion = recibir_operacion(socket_kernel_scheduler);
        switch (operacion)
        {
        case EJECUTAR_PROCESO:
            recv(socket_kernel_scheduler, &size, sizeof(uint32_t), MSG_WAITALL);

            if (size <= 0)
            {
                log_error(logger, "EJECUTAR_PROCESO: No se pudo recibir el PID");
                // TODO devolver HANDSHAKE_ERROR al Kernel Scheduler
                break;
            }
            buffer = recibir_buffer(size, socket_kernel_scheduler);
            pid_recibido = leer_uint32_de_buffer(buffer);
            liberar_buffer(buffer);
            pthread_mutex_lock(&g_mx_estado_cpu);
            if (g_cpu_ocupada)
            {
                pthread_mutex_unlock(&g_mx_estado_cpu);
                log_warning(logger, "CPU ocupada, no se puede ejecutar el proceso");
                // TODO devolver HANDSHAKE_ERROR al Kernel Scheduler
                break;
            }
            else
            {
                g_cpu_ocupada = true;
                pthread_mutex_unlock(&g_mx_estado_cpu);
                g_pid_en_ejecucion = pid_recibido;

                pthread_mutex_lock(&g_mx_interrupciones);
                g_interrupciones_pendientes = false;
                pthread_mutex_unlock(&g_mx_interrupciones);

                pthread_t atender_ejecucion;
                pthread_create(&atender_ejecucion, NULL, (void *)ejecutar_proceso, (void *)(uintptr_t)pid_recibido);
                pthread_detach(atender_ejecucion);
            }
            break;
        case INTERRUPCION:
            recv(socket_kernel_scheduler, &size, sizeof(uint32_t), MSG_WAITALL);
            buffer = recibir_buffer(size, socket_kernel_scheduler);
            pid_recibido = leer_uint32_de_buffer(buffer);
            liberar_buffer(buffer);

            pthread_mutex_lock(&g_mx_interrupciones);
            g_interrupciones_pendientes = (g_pid_en_ejecucion == pid_recibido);
            pthread_mutex_unlock(&g_mx_interrupciones);
            break;
        case HANDSHAKE_OK:
            log_info(logger, "Recibido Handshake OK desde Kernel Scheduler: %d", operacion);
            break;
        default:
            log_error(logger, "Operación no reconocida: %d", operacion);
            close(socket_kernel_scheduler);
            return;
        }
    }
}