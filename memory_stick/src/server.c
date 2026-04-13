#include "../include/server.h"

int socket_server_memory_stick;

/**
 * @brief Inicia el servidor de Memory Stick para esperar conexiones de los CPUs
 */
void iniciar_servidor_memory_stick()
{
    socket_server_memory_stick = iniciar_servidor(config->puerto_kernel_memory);
    log_info(logger, "Servidor Memory Stick iniciado en puerto %s", config->puerto_kernel_memory);
}

/**
 * @brief Atiende a un CPU conectado
 * @param[in] socket_cpu Puntero al socket del CPU
 */
void atender_cpu(int *socket_cpu)
{
    // TODO implementar

    free(socket_cpu);
}
