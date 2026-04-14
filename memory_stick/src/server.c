#include "../include/server.h"

int socket_server_memory_stick;

/**
 * @brief Inicia el servidor de Memory Stick para esperar conexiones de los CPUs
 */
void iniciar_servidor_memory_stick()
{
    socket_server_memory_stick = iniciar_servidor(config->puerto_memory_stick);
    log_info(logger, "Servidor Memory Stick iniciado en puerto %d", config->puerto_memory_stick);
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
