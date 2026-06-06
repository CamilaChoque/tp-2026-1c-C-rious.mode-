#include "../include/server.h"

int socket_server_memory_stick;

/**
 * @brief Inicia el servidor de Memory Stick para esperar conexiones de los CPUs
 */
void iniciar_servidor_memory_stick()
{
    socket_server_memory_stick = iniciar_servidor(configuraciones->puerto_kernel_memory);                  // YSAAC: Aca cambie config->puerto_kernel_memory por este. Creo que por eso no encontraba el puerto.
    log_info(logger, "Servidor Memory Stick iniciado en puerto %s", configuraciones->puerto_memory_stick); // YSAAC: aca lo mismo, los dos estaban usando config en vez de configuraciones, fue la solucion que encontre.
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
        // En caso de handshake fallido, salgo del buvcle y cierro la conexión con el CPU
        if (codigo_operacion == HANDSHAKE_ERROR)
        {
            log_info(logger, "CPU desconectada del socket %d", socket);
            close(socket);
            return;
        }
        switch (codigo_operacion)
        {
        case MEMORY_STICK:
            log_info(logger, "CPU conectado al Memory Stick");
            break;
        case HANDSHAKE_OK:
            log_info(logger, "Handshake exitoso con CPU");
            break;
        default:
            log_warning(logger, "Código de operación desconocido recibido: %d", codigo_operacion);
            break;
        }
    }
    close(socket);
}
