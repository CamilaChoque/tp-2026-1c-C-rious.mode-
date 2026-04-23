#include "../include/kernel_scheduler_handler.h"

void kernel_scheduler_handler(void *argumento)
{
    int socket_kernel_scheduler = *((int *)argumento);

    while (1)
    {
        op_code operacion = recibir_operacion(socket_kernel_scheduler);
        switch (operacion)
        {
        case EJECUTAR_PROCESO:
            uint32_t pid_recibido = 123; // TODO recibir el PID del proceso a ejecutar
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
            pthread_mutex_lock(&g_mx_interrupciones);
            g_interrupciones_pendientes = true;
            pthread_mutex_unlock(&g_mx_interrupciones);
            break;
        default:
            log_error(logger, "Operación no reconocida");
            close(socket_kernel_scheduler);
            return;
        }
    }
}