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
            pthread_t atender_ejecucion;
            pthread_create(&atender_ejecucion, NULL, (void *)ejecutar_proceso, NULL);
            pthread_detach(atender_ejecucion);
            break;
        case DESALOJAR_PROCESO:
            pthread_t atender_desalojo;
            pthread_create(&atender_desalojo, NULL, (void *)desalojar_proceso, NULL);
            pthread_detach(atender_desalojo);
            break;
        default:
            log_error(logger, "Operación no reconocida");
            close(socket_kernel_scheduler);
            return;
        }
    }
}